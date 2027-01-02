import array
import hashlib
import json
import math
import pathlib
import statistics
import sys
import xml.etree.ElementTree as ET

ROOT = pathlib.Path(sys.argv[1])
REPORT = pathlib.Path(sys.argv[2])
REPORT.mkdir(parents=True, exist_ok=True)


def load(folder, file):
    return json.loads((ROOT / folder / file).read_text(encoding="utf-8-sig"))


def parameter_delta(first, second, contract=False):
    after = {p["id"]: p for p in second}
    fields = ("index", "min", "max", "step", "skew", "default") if contract else ("value",)
    changes = []
    for old in first:
        new = after.get(old["id"])
        if new is None:
            changes.append({"id": old["id"], "missing": True})
            continue
        for field in fields:
            a, b = old[field], new[field]
            if not math.isclose(a, b, rel_tol=1e-7, abs_tol=1e-6):
                changes.append({"id": old["id"], "field": field, "before": a, "after": b})
    return changes


def audio_delta(a, b):
    first, second = a.read_bytes(), b.read_bytes()
    result = {"sha256_before": hashlib.sha256(first).hexdigest(),
              "sha256_after": hashlib.sha256(second).hexdigest(), "bytes_before": len(first),
              "bytes_after": len(second), "exact": first == second}
    if len(first) != len(second):
        result["error"] = "Different duration"
        return result
    result.update(max_abs=0, rms_error=0, differing_samples=0)
    if first == second:
        return result
    x, y = array.array("f"), array.array("f")
    x.frombytes(first)
    y.frombytes(second)
    energy = 0
    for left, right in zip(x, y):
        difference = abs(left - right)
        energy += difference * difference
        result["max_abs"] = max(result["max_abs"], difference)
        result["differing_samples"] += left != right
    result["rms_error"] = math.sqrt(energy / len(x))
    return result


def project(file):
    data = file.read_bytes()
    size = int.from_bytes(data[4:8], "little")
    return ET.fromstring(data[8:8 + size].rstrip(b"\0").decode("utf-8"))


def bounce_audio(folder, key):
    tree = project(ROOT / folder / (key + "-bounced.anksres"))
    loops = tree.find("PERFORMANCE").findall("LOOP")
    data = memory_block(loops[0].get("audio", ""))
    return {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}


def memory_block(text):
    if not text:
        return b""
    length, separator, payload = text.partition(".")
    if not separator or not length.isdecimal():
        raise ValueError("Invalid JUCE MemoryBlock length")
    alphabet = ".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+"
    table = {character: index for index, character in enumerate(alphabet)}
    result = bytearray()
    accumulator = bits = 0
    for character in payload:
        accumulator |= table[character] << bits
        bits += 6
        if bits >= 8:
            result.append(accumulator & 255)
            accumulator >>= 8
            bits -= 8
    if len(result) != int(length):
        raise ValueError("Incomplete JUCE MemoryBlock payload")
    return bytes(result)


def compare(first, second):
    rows = []
    right_rows = {r["key"]: r for r in load(second, "results.json")}
    for before in load(first, "results.json"):
        key = before["key"]
        after = right_rows[key]
        row = {"key": key, "before": before, "after": after}
        row["audio"] = audio_delta(ROOT / first / (key + ".f32"),
                                   ROOT / second / (key + ".f32"))
        row["parameter_changes"] = parameter_delta(load(first, key + "-params.json"),
                                                    load(second, key + "-params.json"))
        a = project(ROOT / first / (key + ".anksres"))
        b = project(ROOT / second / (key + ".anksres"))
        row["source_audio_equal"] = a.get("audioBase64", "") == b.get("audioBase64", "")
        row["more_allocations"] = after["allocations"] > before["allocations"]
        if before["scenario"] == "bounce":
            row["bounce_before"] = bounce_audio(first, key)
            row["bounce_after"] = bounce_audio(second, key)
        rows.append(row)
    result = {"first": first, "second": second, "cases": len(rows),
              "audio_exact": sum(r["audio"]["exact"] for r in rows),
              "parameter_changes": sum(bool(r["parameter_changes"]) for r in rows),
              "source_audio_changed": sum(not r["source_audio_equal"] for r in rows),
              "increased_cpp_allocations": sum(r["more_allocations"] for r in rows), "rows": rows}
    return result


contract = parameter_delta(load("before", "parameters.json"), load("after", "parameters.json"), True)
comparisons = [compare(a, b) for a, b in [("before", "after"), ("before", "compat"),
                                        ("before", "before_self"), ("after", "after_self")]]
payload = {"base": "a493bd7ccf11079cdfd471def50e4e2abea48c29",
           "head": "6bc9bc153c9b684087b47b31668664df3e8894d1",
           "old_parameters": len(load("before", "parameters.json")),
           "new_parameters": len(load("after", "parameters.json")),
           "existing_parameter_contract_changes": contract, "comparisons": comparisons}
(REPORT / "plugin-regression.json").write_text(json.dumps(payload, indent=2), encoding="utf-8")
for result in comparisons:
    print(json.dumps({key: value for key, value in result.items() if key != "rows"}))
print("Existing parameter contract changes:", len(contract))
summary = ["# MODULAR — Régression 1.16.6 / 1.17.7", "",
           "Comparaison des deux plug-ins complets, JUCE 8.0.6 et même compilateur Windows.", "",
           f"Paramètres : {payload['old_parameters']} avant, {payload['new_parameters']} après ; "
           f"{len(contract)} changement(s) du contrat existant.", "",
           "| Comparaison | Cas | Audio identique au bit | Valeurs différentes | Allocations accrues |",
           "|---|---:|---:|---:|---:|"]
for result in comparisons:
    summary.append(f"| {result['first']} → {result['second']} | {result['cases']} | "
                   f"{result['audio_exact']} | {result['parameter_changes']} | "
                   f"{result['increased_cpp_allocations']} |")
summary += ["", "before / after : mêmes réglages reconstruits dans chaque version.",
            "compat : projets 1.16.6 rechargés et joués dans la 1.17.7.",
            "before_self / after_self : sauvegarde et relecture dans la même version.", "",
            "Les écarts audio sont détaillés dans plugin-regression.json ; ils doivent être "
            "analysés avant d'être qualifiés de régressions. Les mesures CPU d'un runner partagé "
            "sont indicatives. Les allocations comptent les opérateurs C++ ordinaires du thread audio."]
(REPORT / "RESUME.md").write_text("\n".join(summary), encoding="utf-8")
if contract or any(r["source_audio_changed"] for r in comparisons):
    raise SystemExit(1)
