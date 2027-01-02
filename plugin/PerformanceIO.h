#pragma once
#include "DrawingIO.h"
#include "MacroBankIO.h"
ModularProcessor::MacroInfo ModularProcessor::macroInfo(int i) const {
    if (i < 0 || i >= macroCount)
        return {};
    const juce::SpinLock::ScopedLockType guard(performanceLock);
    const auto& m = macros[size_t(i)];
    const bool orphan = m.module >= 0 && m.module < slotCount
                        && macroTargetEpoch[size_t(i)].load() != instanceEpochs[size_t(m.module)].load();
    return {m, macroPointers[size_t(i)]->load(), macroOutputs[size_t(i)].load(),
            orphan, !orphan && m.module >= 0 && effectiveMacroModule(i) < 0};
}
void ModularProcessor::setMacro(int i, const anks::performance::Macro& m) {
    if (i < 0 || i >= macroCount)
        return;
    const juce::ScopedLock lock(controlSuiteLock);
    refreshControlInstances();
    const juce::SpinLock::ScopedLockType guard(performanceLock);
    const bool changed = macros[size_t(i)].module != m.module || macros[size_t(i)].field != m.field;
    macros[size_t(i)] = m;
    if ((changed || macroTargetUids[size_t(i)].isEmpty()) && m.module >= 0 && m.module < slotCount) {
        macroTargetUids[size_t(i)] = juce::String(controlSuites.instances[size_t(m.module)].uid);
        macroTargetEpoch[size_t(i)].store(instanceEpochs[size_t(m.module)].load());
    }
}
void ModularProcessor::recordMacro(int i) {
    if (i < 0 || i >= macroCount)
        return;
    const juce::SpinLock::ScopedLockType guard(performanceLock);
    if (macros[size_t(i)].record || macros[size_t(i)].recording) {
        macros[size_t(i)].record = macros[size_t(i)].recording = false;
        return;
    }
    macros[size_t(i)].mode = 0;
    macros[size_t(i)].record = true;
    macros[size_t(i)].recording = false;
}
void ModularProcessor::clearMacro(int i) {
    if (i < 0 || i >= macroCount)
        return;
    const juce::SpinLock::ScopedLockType guard(performanceLock);
    macros[size_t(i)].clear();
}
void ModularProcessor::learnMacro(int i) {
    if (i < 0 || i >= macroCount)
        return;
    midiLearn.store(midiLearn.load() == i ? -1 : i);
}
void ModularProcessor::prepareFxBanks() {
    for (int i = 0; i < slotCount; ++i)
        if (moduleType(i) == Module::FxRack && !fxPrepared[size_t(i)]) {
            const juce::ScopedLock lock(getCallbackLock());
            engine.prepareFx(size_t(i));
            fxPrepared[size_t(i)] = true;
        }
}
void ModularProcessor::selectFx(int id, int side, int kind) {
    if (id < 0 || id >= slotCount || side < 0 || side > 1 || kind < 0 || kind > 8)
        return;
    auto pre = "m" + juce::String(id + 1) + "_aw_" + (side == 0 ? "a" : "b");
    auto put = [&](juce::String key, float v) {
        auto* p = state.getParameter(key);
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(v));
        p->endChangeGesture();
    };
    for (int n = 0; n < 5; ++n)
        put(pre + juce::String(n + 1), float(anks::fxDefaults[size_t(kind)][size_t(n)]));
    put(pre + "_kind", float(kind));
}
std::vector<std::pair<int, juce::String>> ModularProcessor::macroTargets(int id) const {
    if (id == anks::performance::engineTarget) {
        std::vector<std::pair<int, juce::String>> engineList;
        for (int n = 0; n < int(anks::chassisFieldCount); ++n)
            if (anks::performance::engineField(n))
                engineList.emplace_back(n, anks::chassisFields[size_t(n)].label);
        return engineList;
    }
    anks::RackParameters p;
    p.type = moduleType(id);
    auto pre = "m" + juce::String(id + 1) + "_";
    p.filterMode = int(state.getRawParameterValue(pre + "filter_mode")->load());
    p.grainMode = int(state.getRawParameterValue(pre + "grain_mode")->load());
    p.modernDsp = state.getRawParameterValue(pre + "dsp_v2")->load() > .5f;
    p.inputConnected = moduleHasInput(id);
    std::vector<std::pair<int, juce::String>> out;
    auto add = [&](int index, juce::String name) {
        if (std::none_of(out.begin(), out.end(), [&](auto& x) { return x.first == index; }))
            out.emplace_back(index, name);
    };
    for (auto& t : anks::mainTargets(p))
        if (t.field)
            add(anks::performance::index(t.field), t.field->label);
    add(1, "Mix / Dose");
    add(2, "Sortie dB");
    if (anks::isLight(p.type))
        for (size_t n = 0; n < anks::lightFields.size(); ++n)
            if (anks::lightFields[n].group == p.type)
                add(int(anks::rackFields.size() + n), anks::lightFields[n].label);
    if (p.type == Module::FxRack)
        for (int side = 0; side < 2; ++side) {
            int kind = int(fxPointers[size_t(id)][size_t(1 + side)]->load());
            for (int n = 0; n < anks::fxCounts[size_t(kind)]; ++n)
                add(int(anks::rackFields.size() + anks::lightFields.size() + side * 5 + n),
                    juce::String(side == 0 ? "A / " : "B / ") + anks::fxLabels[size_t(kind)][size_t(n)]);
        }
    if (anks::isLife(p.type))
        for (const auto& f : anks::lifeFields)
            if (f.group == p.type)
                add(anks::performance::index(&f), f.label);
    for (const auto& detail : moduleDetailFields(id))
        for (size_t i = 0; i < anks::rackFields.size(); ++i)
            if (detail.first == anks::rackFields[i].id && anks::performance::target(p, int(i)).field)
                add(int(i), detail.second);
    return out;
}
void ModularProcessor::processMacros(const juce::MidiBuffer& midi, bool play, double beat, int frames,
                                     int midiFilter) {
    const juce::SpinLock::ScopedTryLockType guard(performanceLock);
    if (!guard.isLocked()) {
        for (const auto& c : macroCache)
            if (c.module == slotCount || (c.module >= 0
                && c.epoch == instanceEpochs[size_t(c.module)].load()))
                applyMacro(c.module, c.field, c.output);
        applyWheel();
        controlSeconds += frames / audioRate;
        return;
    }
    for (auto meta : midi) {
        const auto& m = meta.getMessage();
        if (!m.isController() || (midiFilter > 0 && m.getChannel() != midiFilter)
            || (midiFilter < 0 && m.getChannel() == -midiFilter))
            continue;
        int learn = midiLearn.exchange(-1);
        if (learn >= 0) {
            macros[size_t(learn)].cc = m.getControllerNumber();
            macros[size_t(learn)].channel = m.getChannel();
            macroPickup[size_t(learn)].caught = true;
        }
        readWheel(m);
        for (int i = 0; i < macroCount; ++i)
            if (i / 8 == activeMacroBank.load() && macros[size_t(i)].cc == m.getControllerNumber() &&
                (macros[size_t(i)].channel == 0 || macros[size_t(i)].channel == m.getChannel())) {
                const float value = m.getControllerValue() / 127.f;
                if (!macroPickup[size_t(i)].accept(value, macroPointers[size_t(i)]->load()))
                    continue;
                midiValues[size_t(i)].store(value);
                midiVersion[size_t(i)].fetch_add(1);
            }
    }
    for (int i = 0; i < macroCount; ++i) {
        auto& m = macros[size_t(i)];
        double value = (midiVersion[size_t(i)].load() != midiApplied[size_t(i)].load())
                           ? midiValues[size_t(i)].load()
                           : macroPointers[size_t(i)]->load();
        if (i >= 8 && m.module < 0 && !m.record && !m.recording) {
            macroOutputs[size_t(i)].store(float(value));
            macroCache[size_t(i)] = {};
            continue;
        }
        if (i < 8 && std::isfinite(kinetaktMacros[size_t(i)]))
            value = kinetaktMacros[size_t(i)];
        double output = m.evaluate(value, beat, controlSeconds, play);
        macroOutputs[size_t(i)].store(float(output));
        const int destination = effectiveMacroModule(i);
        macroCache[size_t(i)] = {destination, m.field, output, m.low, m.high,
                               m.mode == 0 && !m.hasCurve && !m.record && !m.recording,
                               destination >= 0 && destination < slotCount
                                   ? instanceEpochs[size_t(destination)].load() : 0};
        applyMacro(destination, m.field, output);
    }
    applyWheel();
    controlSeconds += frames / audioRate;
}
void ModularProcessor::applyMacro(int module, int field, double output) {
    if (module >= 0 && module < slotCount)
        anks::performance::apply(engine.parameters.rack.modules[size_t(module)], field, output);
    else if (module == anks::performance::engineTarget)
        anks::performance::applyChassis(engine.parameters.chassis, field, output);
}
// 1.15.0 : la molette (CC 1) va ou la page Hauteur l'envoie, sauf si une macro a appris le CC 1.
void ModularProcessor::readWheel(const juce::MidiMessage& m) {
    if (m.getControllerNumber() != 1)
        return;
    for (int index = activeMacroBank.load() * 8; index < activeMacroBank.load() * 8 + 8; ++index) {
        const auto& macro = macros[size_t(index)];
        if (macro.cc == 1 && (macro.channel == 0 || macro.channel == m.getChannel()))
            return;
    }
    modWheel = m.getControllerValue() / 127.;
    const int dest = int(std::lround(chassisPointers[anks::mod_wheel]->load()));
    if (dest >= anks::wheelFirstMacro && dest < anks::wheelFirstMacro + 8) {
        midiValues[size_t(dest - anks::wheelFirstMacro)].store(float(modWheel));
        midiVersion[size_t(dest - anks::wheelFirstMacro)].fetch_add(1);
    }
}
void ModularProcessor::applyWheel() {
    const int dest = int(std::lround(chassisPointers[anks::mod_wheel]->load()));
    if (dest <= 0 || dest >= int(anks::wheelFields.size()))
        return;
    auto& c = engine.parameters.chassis;
    // 1.18.0 : « Vie » ouvre la vie du moteur ; un ancien projet garde sa vie d'avant sous la molette.
    const int field = anks::wheelFields[size_t(dest)];
    const bool engineLife = field == int(anks::lr_amount) && !anks::lifeSwitch(c);
    anks::performance::pushChassis(c, engineLife ? int(anks::life_engine) : field, modWheel);
}
double ModularProcessor::liveModulation(const juce::String& id) const {
    const juce::SpinLock::ScopedTryLockType guard(performanceLock);
    if (!guard.isLocked())
        return std::numeric_limits<double>::quiet_NaN();
    for (int i = macroCount - 1; i >= 0; --i) {
        const auto& m = macros[size_t(i)];
        if (effectiveMacroModule(i) < 0)
            continue;
        if (m.module == anks::performance::engineTarget && anks::performance::engineField(m.field) &&
            id == anks::chassisFields[size_t(m.field)].id)
            return anks::performance::chassisValue(anks::chassisFields[size_t(m.field)],
                                                   macroOutputs[size_t(i)].load());
        if (m.module < 0 || m.module >= slotCount)
            continue;
        const anks::RackField* f = nullptr;
        int n = m.field;
        if (n >= 0 && n < int(anks::rackFields.size()))
            f = &anks::rackFields[size_t(n)];
        else if ((n -= int(anks::rackFields.size())) >= 0 && n < int(anks::lightFields.size()))
            f = &anks::lightFields[size_t(n)];
        else if ((n -= int(anks::lightFields.size())) >= 0 && n < 10)
            f = &anks::fxFields[size_t(n)];
        else if ((n -= 10) >= 0 && n < int(anks::lifeFields.size()))
            f = &anks::lifeFields[size_t(n)];
        if (f && id == "m" + juce::String(m.module + 1) + "_" + f->id) {
            double value =
                f->min + (f->max - f->min) * std::pow(macroOutputs[size_t(i)].load(), 1. / f->skew);
            return value;
        }
    }
    return std::numeric_limits<double>::quiet_NaN();
}
juce::String ModularProcessor::loadLoop(int id, const juce::File& file) {
    if (!file.existsAsFile() || file.getSize() > 32 * 1024 * 1024)
        return "Boucle absente ou superieure a 32 Mo.";
    juce::MemoryBlock bytes;
    if (!file.loadFileAsData(bytes))
        return "Lecture impossible.";
    return loadLoopBytes(id, std::move(bytes), file.getFileName());
}
juce::String ModularProcessor::loadLoopBytes(int id, juce::MemoryBlock bytes, const juce::String& name) {
    if (id < 0 || id >= audioTrackCount)
        return "Position invalide.";
    std::unique_ptr<anks::Sample> s;
    auto error = anks::decodeSample(bytes, s, 60, 32 * 1024 * 1024);
    if (error.isNotEmpty())
        return error;
    const juce::ScopedLock lock(getCallbackLock());
    const juce::ScopedLock fileLock(loopFileLock);
    if (bounceReserved.load() == id)
        return "Cette piste est reservee au bounce. Annuler le bounce avant de la charger.";
    double beats = anks::performance::inferLoopBeats(*s, lineParams[1]->load());
    if (bounceEditing.load() == id)
        finishBounceEdit();
    loopFiles[size_t(id)] = {std::move(s), std::move(bytes), name, beats};
    if (id == 0)
        audioPostRack.reset();
    kinetaktWaveformSources[size_t(id)] = nullptr;
    return {};
}
void ModularProcessor::removeLoop(int id) {
    if (id < 0 || id >= audioTrackCount)
        return;
    const juce::ScopedLock lock(getCallbackLock());
    const juce::ScopedLock fileLock(loopFileLock);
    if (bounceReserved.load() == id)
        return;
    if (bounceEditing.load() == id)
        finishBounceEdit();
    loopFiles[size_t(id)] = {};
    if (id == 0)
        audioPostRack.reset();
    loopPlayer.set(id, nullptr, false, false);
}
juce::String ModularProcessor::loopLabel(int id) const {
    const juce::ScopedLock lock(loopFileLock);
    return loopFiles[size_t(id)].name;
}
// 1.15.2 : dessin d'une macro : 64 hauteurs, 64 points (0/1), nombre de mesures, forme.
void ModularProcessor::saveDrawing(juce::ValueTree& a, const anks::performance::Drawing& d) {
    juce::String values, points;
    for (size_t i = 0; i < d.value.size(); ++i) {
        values += juce::String(d.value[i], 4) + ",";
        points += d.point[i] ? "1" : "0";
    }
    a.setProperty("draw", values, nullptr);
    a.setProperty("drawPoints", points, nullptr);
    a.setProperty("drawBars", d.bars, nullptr);
    a.setProperty("drawShape", d.shape, nullptr);
    modular_drawing::save(a, d);
}
bool ModularProcessor::restoreDrawing(const juce::ValueTree& a, anks::performance::Drawing& d) {
    d = {};
    d.bars = juce::jlimit(1, anks::performance::drawMaxBars, int(a.getProperty("drawBars", 1)));
    d.shape = juce::jlimit(0, 2, int(a.getProperty("drawShape", 0)));
    auto values = juce::StringArray::fromTokens(a.getProperty("draw").toString(), ",", "");
    values.removeEmptyStrings();
    const auto points = a.getProperty("drawPoints").toString();
    for (int i = 0; i < juce::jmin(values.size(), anks::performance::drawSteps); ++i) {
        const double v = values[i].getDoubleValue();
        if (!std::isfinite(v) || v < 0 || v > 1)
            return false;
        d.value[size_t(i)] = float(v);
    }
    for (int i = 0; i < juce::jmin(points.length(), anks::performance::drawSteps); ++i)
        d.point[size_t(i)] = points[i] == '1';
    return modular_drawing::load(a, d);
}
juce::ValueTree ModularProcessor::savePerformance(bool includeLoops) const {
    juce::ValueTree t("PERFORMANCE");
    {
        const juce::SpinLock::ScopedLockType guard(performanceLock);
        for (int i = 0; i < 8; ++i) {
            auto a = saveMacroSettings(i);
            t.addChild(a, -1, nullptr);
        }
    }
    t.addChild(saveMacroBanks(), -1, nullptr);
    if (includeLoops) {
        const juce::ScopedLock lock(loopFileLock);
        t.setProperty("editingBounce", bounceEditing.load(), nullptr);
        t.setProperty("editingLiveRack", editingLiveRack.load(), nullptr);
        for (const auto& l : loopFiles) {
            juce::ValueTree a("LOOP");
            a.setProperty("name", l.name, nullptr);
            a.setProperty("beats", l.beats, nullptr);
            a.setProperty("offset", l.offset, nullptr);
            a.setProperty("audio", l.bytes.getSize() > 0 ? l.bytes.toBase64Encoding() : juce::String{},
                          nullptr);
            if (l.construction.isValid())
                a.addChild(l.construction.createCopy(), -1, nullptr);
            t.addChild(a, -1, nullptr);
        }
    }
    return t;
}
bool ModularProcessor::restorePerformance(const juce::ValueTree& t, double tempo, bool keepLoops,
                                         bool keepMidi) {
    const int liveRack = int(t.getProperty("editingLiveRack", 0));
    if (liveRack < 0 || liveRack > 1)
        return false;
    const bool keepOtherCapture = keepLoops && !liveOwner && bounceLiveRack.load() == 1 && bounceBusy();
    std::array<LoopFile, loopCount> loaded;
    auto prepared = std::make_unique<std::array<anks::performance::Macro, macroCount>>();
    auto& settings = *prepared;
    std::array<juce::String, macroCount> incomingUids{};
    juce::StringArray names;
    int selectedBank = 0;
    if (!readMacroBanks(t.getChildWithName("MACRO_BANKS"), settings, names, selectedBank))
        return false;
    int mi = 0, li = 0;
    for (int n = 0; n < t.getNumChildren(); ++n) {
        auto a = t.getChild(n);
        if (a.hasType("MACRO")) {
            if (mi >= 8)
                return false;
            auto& m = settings[size_t(mi++)];
            if (!readMacroSettings(a, m))
                return false;
            incomingUids[size_t(mi - 1)] = a.getProperty("targetUid").toString();
        } else if (a.hasType("LOOP") && !keepLoops) {
            if (li >= loopCount)
                return false;
            auto& l = loaded[size_t(li++)];
            l.name = a.getProperty("name", "Vide").toString();
            auto encoded = a.getProperty("audio").toString();
            if (encoded.isNotEmpty() &&
                (!l.bytes.fromBase64Encoding(encoded) ||
                 (l.bytes.getSize() > 0 &&
                  anks::decodeSample(l.bytes, l.sample, 60, 32 * 1024 * 1024).isNotEmpty())))
                return false;
            double beats = double(
                a.getProperty("beats", l.sample ? anks::performance::inferLoopBeats(*l.sample, tempo) : 4));
            if (!std::isfinite(beats) || beats < .25 || beats > 256)
                return false;
            l.beats = beats;
            double offset = double(a.getProperty("offset", 0));
            if (!std::isfinite(offset) || offset < 0 || offset >= 256)
                return false;
            l.offset = offset;
            const auto construction = a.getChildWithName("BOUNCE_STATE");
            if (construction.isValid() && (!l.sample || !validBounceConstruction(construction)))
                return false;
            l.construction = construction.createCopy();
        }
    }
    for (const auto& node : t.getChildWithName("MACRO_BANKS"))
        incomingUids[size_t(int(node.getProperty("index")))] = node.getProperty("targetUid").toString();
    const juce::ScopedLock lock(getCallbackLock());
    {
        const juce::SpinLock::ScopedLockType guard(performanceLock);
        if (keepMidi)
            for (size_t i = 0; i < settings.size(); ++i) {
                settings[i].cc = macros[i].cc;
                settings[i].channel = macros[i].channel;
            }
        macros = settings;
        macroTargetUids = incomingUids;
        activeMacroBank.store(selectedBank);
        for (int bank = 0; bank < 4; ++bank)
            macroBankNames[size_t(bank)] = names[bank];
        if (!keepOtherCapture) {
            ++bounceGeneration;
            bounceReserved.store(-1);
            bounce.abort(anks::performance::BounceCapture::Interrupted);
        }
    }
    if (!keepLoops) {
        const juce::ScopedLock fileLock(loopFileLock);
        loopFiles = std::move(loaded);
        loopPlayer.reset();
        const int editing = int(t.getProperty("editingBounce", -1));
        editingLiveRack.store(liveRack);
        bounceEditing.store(editing >= 0 && editing < audioTrackCount
                                && loopFiles[size_t(editing)].construction.isValid() ? editing : -1);
    } else {
        if (liveOwner || editingLiveRack.load() == 0)
            bounceEditing.store(-1);
        clearBounceSequence();
    }
    if (!keepOtherCapture)
        bounceConstruction = {};
    for (auto& c : macroCache)
        c = {};
    midiLearn = -1;
    for (int i = 0; i < macroCount; ++i) {
        midiApplied[i].store(midiVersion[i].load());
        macroPickup[size_t(i)] = {};
        if (selectedBank != 0 && i / 8 == selectedBank)
            macroPickup[size_t(i)].reset();
    }
    return true;
}

double ModularProcessor::loopBeats(int id) const {
    const juce::ScopedLock lock(loopFileLock);
    return loopFiles[size_t(id)].beats;
}
double ModularProcessor::loopSourceBpm(int id) const {
    const juce::ScopedLock lock(loopFileLock);
    const auto& l = loopFiles[size_t(id)];
    return l.sample ? l.beats * 60 * l.sample->rate / l.sample->mono.size() : 0;
}
void ModularProcessor::setLoopBeats(int id, double beats) {
    if (id < 0 || id >= audioTrackCount || !std::isfinite(beats) || beats < .25 || beats > 256)
        return;
    const juce::ScopedLock lock(getCallbackLock());
    const juce::ScopedLock fileLock(loopFileLock);
    loopFiles[size_t(id)].beats = beats;
}

#include "BounceIO.h"
