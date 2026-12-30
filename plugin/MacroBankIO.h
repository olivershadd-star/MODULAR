#pragma once
juce::ValueTree ModularProcessor::saveMacroSettings(int index) const {
    const auto& m = macros[size_t(index)];
    juce::ValueTree a("MACRO");
    a.setProperty("module", m.module, nullptr);
    a.setProperty("field", m.field, nullptr);
    a.setProperty("mode", m.mode, nullptr);
    a.setProperty("shape", m.shape, nullptr);
    a.setProperty("cc", m.cc, nullptr);
    a.setProperty("channel", m.channel, nullptr);
    a.setProperty("low", m.low, nullptr);
    a.setProperty("high", m.high, nullptr);
    a.setProperty("cycles", m.cycles, nullptr);
    a.setProperty("hz", m.hz, nullptr);
    a.setProperty("depth", m.depth, nullptr);
    a.setProperty("sync", m.sync, nullptr);
    a.setProperty("hasCurve", m.hasCurve, nullptr);
    juce::String text;
    for (float v : m.curve)
        text += juce::String(v, 6) + ",";
    a.setProperty("curve", text, nullptr);
    saveDrawing(a, m.drawing);
    a.setProperty("targetUid", macroTargetUids[size_t(index)], nullptr);
    return a;
}
bool ModularProcessor::readMacroSettings(const juce::ValueTree& a, anks::performance::Macro& m) {
    if (a.getProperty("targetUid").toString().length() > 80)
        return false;
    m.module = juce::jlimit(-1, slotCount, int(a.getProperty("module", -1)));
    m.field = juce::jlimit(
        0, int(anks::rackFields.size() + anks::lightFields.size() + 9 + anks::lifeFields.size()),
        int(a.getProperty("field", 1)));
    m.mode = juce::jlimit(0, 2, int(a.getProperty("mode", 0)));
    m.shape = juce::jlimit(0, 3, int(a.getProperty("shape", 0)));
    m.cc = juce::jlimit(-1, 127, int(a.getProperty("cc", -1)));
    m.channel = juce::jlimit(0, 16, int(a.getProperty("channel", 0)));
    auto read = [&](const char* key, double def, double min, double max) {
        double v = double(a.getProperty(key, def));
        return std::isfinite(v) ? juce::jlimit(min, max, v) : def;
    };
    m.low = read("low", 0, 0, 1);
    m.high = read("high", 1, 0, 1);
    m.cycles = read("cycles", 1, .0625, 16);
    m.hz = read("hz", 1, .01, 20);
    m.depth = read("depth", 1, 0, 1);
    m.sync = bool(a.getProperty("sync", true));
    m.hasCurve = bool(a.getProperty("hasCurve", false));
    return readMacroCurve(a, m);
}
bool ModularProcessor::readMacroCurve(const juce::ValueTree& a, anks::performance::Macro& m) {
    auto points = juce::StringArray::fromTokens(a.getProperty("curve").toString(), ",", "");
    if (m.hasCurve && points.size() < anks::performance::points)
        return false;
    for (int i = 0; i < juce::jmin(points.size(), anks::performance::points); ++i) {
        auto v = points[i].getDoubleValue();
        if (!std::isfinite(v) || v < 0 || v > 1)
            return false;
        m.curve[size_t(i)] = float(v);
    }
    if (!restoreDrawing(a, m.drawing))
        return false;
    return true;
}
void ModularProcessor::setMacroBank(int bank) {
    if (bank < 0 || bank >= 4 || activeMacroBank.load() == bank)
        return;
    const juce::SpinLock::ScopedLockType lock(performanceLock);
    activeMacroBank.store(bank);
    midiLearn.store(-1);
    for (int i = bank * 8; i < bank * 8 + 8; ++i)
        macroPickup[size_t(i)].reset();
}
juce::String ModularProcessor::macroBankName(int bank) const {
    const juce::SpinLock::ScopedLockType lock(performanceLock);
    return bank >= 0 && bank < 4 ? macroBankNames[size_t(bank)] : juce::String{};
}
void ModularProcessor::setMacroBankName(int bank, const juce::String& name) {
    if (bank < 0 || bank >= 4)
        return;
    const juce::SpinLock::ScopedLockType lock(performanceLock);
    macroBankNames[size_t(bank)] = name.trim().substring(0, 40);
}
juce::ValueTree ModularProcessor::saveMacroBanks() const {
    const juce::SpinLock::ScopedLockType lock(performanceLock);
    juce::ValueTree tree("MACRO_BANKS");
    tree.setProperty("version", 1, nullptr);
    tree.setProperty("selected", activeMacroBank.load(), nullptr);
    for (int bank = 0; bank < 4; ++bank)
        tree.setProperty("name" + juce::String(bank), macroBankNames[size_t(bank)], nullptr);
    for (int i = 8; i < macroCount; ++i) {
        auto node = saveMacroSettings(i);
        node.setProperty("index", i, nullptr);
        tree.addChild(node, -1, nullptr);
    }
    return tree;
}
bool ModularProcessor::readMacroBanks(const juce::ValueTree& tree,
    std::array<anks::performance::Macro, macroCount>& settings,
    juce::StringArray& names, int& selected) const {
    names = {"LIFE", "MOTION", "LIVE", "ARRANGE"};
    selected = 0;
    if (!tree.isValid())
        return true;
    selected = int(tree.getProperty("selected", 0));
    if (int(tree.getProperty("version", 0)) != 1 || selected < 0 || selected > 3
        || tree.getNumChildren() != 24)
        return false;
    std::array<bool, macroCount> seen{};
    for (const auto& node : tree) {
        const int index = int(node.getProperty("index", -1));
        if (!node.hasType("MACRO") || index < 8 || index >= macroCount || seen[size_t(index)]
            || !readMacroSettings(node, settings[size_t(index)]))
            return false;
        seen[size_t(index)] = true;
    }
    for (int bank = 0; bank < 4; ++bank) {
        const auto name = tree.getProperty("name" + juce::String(bank), names[bank]).toString();
        if (name.length() > 40)
            return false;
        names.set(bank, name);
    }
    return true;
}
int ModularProcessor::effectiveMacroModule(int index) const {
    const auto& m = macros[size_t(index)];
    if (m.module < 0 || m.module > slotCount)
        return -1;
    if (m.module < slotCount && macroTargetEpoch[size_t(index)].load()
        != instanceEpochs[size_t(m.module)].load())
        return -1;
    if (index >= 8)
        for (int previous = 0; previous < index; ++previous) {
            const auto& other = macros[size_t(previous)];
            if (other.module == m.module && other.field == m.field
                && (other.module == slotCount || macroTargetEpoch[size_t(previous)].load()
                    == instanceEpochs[size_t(other.module)].load()))
                return -1;
        }
    return m.module;
}
void ModularProcessor::bindRestoredMacros() {
    const juce::SpinLock::ScopedLockType lock(performanceLock);
    for (int i = 0; i < macroCount; ++i) {
        const int slot = macros[size_t(i)].module;
        if (slot < 0 || slot >= slotCount)
            continue;
        auto& uid = macroTargetUids[size_t(i)];
        const auto actual = juce::String(controlSuites.instances[size_t(slot)].uid);
        if (uid.isEmpty())
            uid = actual; // Older files used the stable numeric slot, preserved on first migration.
        macroTargetEpoch[size_t(i)].store(uid == actual ? instanceEpochs[size_t(slot)].load() : UINT64_MAX);
    }
}
void ModularProcessor::relinkMacro(int index) {
    if (index < 0 || index >= macroCount)
        return;
    const juce::ScopedLock lock(controlSuiteLock);
    refreshControlInstances();
    const juce::SpinLock::ScopedLockType guard(performanceLock);
    const int slot = macros[size_t(index)].module;
    if (slot < 0 || slot >= slotCount)
        return;
    macroTargetUids[size_t(index)] = juce::String(controlSuites.instances[size_t(slot)].uid);
    macroTargetEpoch[size_t(index)].store(instanceEpochs[size_t(slot)].load());
}
