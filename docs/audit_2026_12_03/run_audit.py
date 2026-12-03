#!/usr/bin/env python3
"""Reproduit l'audit hors hôte sur les sources 1.7.0, sans éditer le DSP.

Linux x64 / Python 3 / g++ avec C++20. Les RSS sont spécifiques à Linux.
Usage : python docs/audit_2026_12_03/run_audit.py --out /tmp/modular-audit
Option --skip-bench : exécute seulement les diagnostics de comportement.
"""
from pathlib import Path
import argparse
import csv
import hashlib
import json
import shutil
import statistics
import subprocess

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
AUDITED_COMMIT = '977f95cee8a35ecb1385bad06e997913f80d027e'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--skip-bench', action='store_true')
    args = parser.parse_args()
    if not shutil.which('g++'):
        raise SystemExit('g++ avec C++20 est nécessaire.')
    for name, expected in json.loads((HERE / 'source_shas.json').read_text()).items():
        path = ROOT / name
        if not path.is_file():
            raise SystemExit(f'Source manquante : {name}. Révision auditée : {AUDITED_COMMIT}')
        data = path.read_bytes()
        actual = hashlib.sha1(b'blob ' + str(len(data)).encode() + b'\0' + data).hexdigest()
        if actual != expected:
            raise SystemExit(f'Source différente : {name}. Révision auditée : {AUDITED_COMMIT}')
    out = args.out.resolve()
    if out == ROOT or ROOT in out.parents:
        raise SystemExit('Choisir un dossier de sortie hors du dépôt.')
    out.mkdir(parents=True, exist_ok=True)
    instrumented = out / 'instrumented-src'
    shutil.copytree(ROOT / 'src', instrumented, dirs_exist_ok=True)
    path = instrumented / 'RackDsp.h'
    content = path.read_text().replace('class RackModule {\n', 'class RackModule {\npublic:\n')
    path.write_text(content.replace('\nprivate:', '\npublic:'))
    common = ['g++', '-std=c++20', '-O2', '-pthread',
              '-I' + str(ROOT / 'third_party/surge/include')]

    def run(name, source_dir):
        binary = out / name
        subprocess.run(common + ['-I' + str(source_dir), str(HERE / (name + '.cpp')),
                                  '-o', str(binary)], check=True)
        return subprocess.run([str(binary)], capture_output=True, text=True, check=True).stdout

    outputs = {'granular_probe': ('granular_diagnostics.csv', instrumented),
               'module_probe': ('module_probe.txt', ROOT / 'src'),
               'latency_probe': ('latency.csv', ROOT / 'src'),
               'gain_probe': ('gain.csv', ROOT / 'src'),
               'fm_latency_probe': ('fm_latency_probe.txt', ROOT / 'src')}
    for name, (destination, source_dir) in outputs.items():
        (out / destination).write_text(run(name, source_dir))
        print(destination, flush=True)
    if not args.skip_bench:
        binary = out / 'bench_modules_8'
        subprocess.run(common + ['-I' + str(ROOT / 'src'), str(HERE / 'bench_modules_8.cpp'),
                                  '-o', str(binary)], check=True)
        groups = {}
        for number in range(1, 4):
            result = subprocess.run([str(binary)], capture_output=True, text=True, check=True)
            (out / f'bench_run_{number}.csv').write_text(result.stdout)
            for row in csv.DictReader(result.stdout.splitlines()):
                key = (int(row['type']), int(row['voices']), int(row['sweep']))
                groups.setdefault(key, []).append(float(row['cpu_mean_us']))
        with (out / 'cpu_medians.csv').open('w', newline='') as stream:
            writer = csv.writer(stream)
            writer.writerow(['type', 'states', 'sweep', 'median_cpu_us_per_128_samples'])
            for key, values in sorted(groups.items()):
                writer.writerow([*key, round(statistics.median(values), 3)])
        print('cpu_medians.csv', flush=True)
    print('Terminé. Les temps et RSS varient selon le système ; ne pas comparer au pourcentage Live.')


if __name__ == '__main__':
    main()
