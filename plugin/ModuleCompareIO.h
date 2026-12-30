#pragma once
namespace modular_control {
inline bool comparisonField(const juce::String& field) {
    return field != "type" && field != "kind" && field != "surge_kind" && field != "light_kind"
           && field != "fx_kind" && field != "life_kind";
}
}
juce::ValueTree ModularProcessor::captureModuleValues(int slot) const {
    juce::ValueTree tree("SIDE");
    const auto prefix = "m" + juce::String(slot + 1) + "_";
    for (auto* parameter : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter)) {
            const auto field = ranged->paramID.substring(prefix.length());
            if (!ranged->paramID.startsWith(prefix) || !modular_control::comparisonField(field))
                continue;
            juce::ValueTree node("VALUE");
            node.setProperty("field", field, nullptr);
            node.setProperty("value", rawParameter(ranged->paramID)->load(), nullptr);
            tree.addChild(node, -1, nullptr);
        }
    return tree;
}
void ModularProcessor::applyModuleValues(int slot, const juce::ValueTree& side) {
    const auto prefix = "m" + juce::String(slot + 1) + "_";
    for (const auto& value : side)
        putParameter(prefix + value.getProperty("field").toString(), float(value.getProperty("value")));
    prepareFxBanks();
    updateLatency();
}
ModularProcessor::ModuleCompare& ModularProcessor::ensureModuleCompare(int slot) {
    refreshControlInstances();
    auto& compare = moduleComparisons[size_t(slot)];
    const auto uid = juce::String(controlSuites.instances[size_t(slot)].uid);
    if (compare.uid != uid || compare.type != moduleType(slot)) {
        compare = {};
        compare.uid = uid;
        compare.type = moduleType(slot);
        compare.sides[0] = captureModuleValues(slot);
        compare.sides[1] = compare.sides[0].createCopy();
    }
    return compare;
}
int ModularProcessor::moduleVersion(int slot) {
    const juce::ScopedLock lock(controlSuiteLock);
    if (slot < 0 || slot >= slotCount)
        return 0;
    refreshControlInstances();
    const auto& compare = moduleComparisons[size_t(slot)];
    return compare.uid == juce::String(controlSuites.instances[size_t(slot)].uid) ? compare.selected : 0;
}
bool ModularProcessor::selectModuleVersion(int slot, int side) {
    if (slot < 0 || slot >= slotCount || side < 0 || side > 1
        || moduleType(slot) == Module::Empty || anks::isControl(moduleType(slot)))
        return false;
    const juce::ScopedLock lock(controlSuiteLock);
    auto& compare = ensureModuleCompare(slot);
    if (compare.selected == side)
        return true;
    compare.sides[size_t(compare.selected)] = captureModuleValues(slot);
    applyModuleValues(slot, compare.sides[size_t(side)]);
    compare.selected = side;
    return true;
}
bool ModularProcessor::copyModuleVersion(int slot, int from, int to) {
    if (slot < 0 || slot >= slotCount || from < 0 || from > 1 || to < 0 || to > 1
        || moduleType(slot) == Module::Empty || anks::isControl(moduleType(slot)))
        return false;
    const juce::ScopedLock lock(controlSuiteLock);
    auto& compare = ensureModuleCompare(slot);
    compare.sides[size_t(compare.selected)] = captureModuleValues(slot);
    compare.sides[size_t(to)] = compare.sides[size_t(from)].createCopy();
    if (compare.selected == to)
        applyModuleValues(slot, compare.sides[size_t(to)]);
    return true;
}
juce::ValueTree ModularProcessor::saveModuleComparisons(int only) {
    const juce::ScopedLock lock(controlSuiteLock);
    refreshControlInstances();
    juce::ValueTree tree("MODULE_AB");
    tree.setProperty("version", 1, nullptr);
    for (int slot = 0; slot < slotCount; ++slot) {
        auto& compare = moduleComparisons[size_t(slot)];
        if ((only >= 0 && only != slot) || compare.uid.isEmpty()
            || compare.uid != juce::String(controlSuites.instances[size_t(slot)].uid))
            continue;
        compare.sides[size_t(compare.selected)] = captureModuleValues(slot);
        juce::ValueTree node("MODULE");
        node.setProperty("slot", slot, nullptr);
        node.setProperty("uid", compare.uid, nullptr);
        node.setProperty("type", compare.type, nullptr);
        node.setProperty("selected", compare.selected, nullptr);
        for (int side = 0; side < 2; ++side) {
            auto copy = compare.sides[size_t(side)].createCopy();
            copy.setProperty("index", side, nullptr);
            node.addChild(copy, -1, nullptr);
        }
        tree.addChild(node, -1, nullptr);
    }
    return tree;
}
bool ModularProcessor::readModuleComparisons(const juce::ValueTree& tree,
    std::array<ModuleCompare, slotCount>& output) const {
    if (!tree.isValid())
        return true;
    if (!tree.hasType("MODULE_AB") || int(tree.getProperty("version", 0)) != 1
        || tree.getNumChildren() > slotCount)
        return false;
    std::array<bool, slotCount> seen{};
    for (const auto& node : tree) {
        const int slot = int(node.getProperty("slot", -1));
        if (!node.hasType("MODULE") || slot < 0 || slot >= slotCount || seen[size_t(slot)])
            return false;
        seen[size_t(slot)] = true;
        auto& compare = output[size_t(slot)];
        compare.uid = node.getProperty("uid").toString();
        compare.type = int(node.getProperty("type", -1));
        compare.selected = int(node.getProperty("selected", -1));
        if (compare.uid.isEmpty() || compare.uid.length() > 80 || compare.type <= Module::Empty
            || compare.type > Module::Last || anks::isControl(compare.type)
            || compare.selected < 0 || compare.selected > 1 || node.getNumChildren() != 2)
            return false;
        std::array<bool, 2> sides{};
        for (const auto& side : node) {
            const int index = int(side.getProperty("index", -1));
            if (index < 0 || index > 1 || sides[size_t(index)] || !validModuleSide(side))
                return false;
            sides[size_t(index)] = true;
            compare.sides[size_t(index)] = side.createCopy();
        }
    }
    return true;
}
bool ModularProcessor::validModuleSide(const juce::ValueTree& side) const {
    if (!side.hasType("SIDE") || side.getNumChildren() == 0 || side.getNumChildren() > 512)
        return false;
    juce::StringArray seen;
    for (const auto& node : side) {
        const auto field = node.getProperty("field").toString();
        auto* parameter = state.getParameter("m1_" + field);
        const double value = double(node.getProperty("value", std::numeric_limits<double>::quiet_NaN()));
        if (!node.hasType("VALUE") || !parameter || !modular_control::comparisonField(field)
            || seen.contains(field) || !std::isfinite(value)
            || value < parameter->getNormalisableRange().start
            || value > parameter->getNormalisableRange().end)
            return false;
        seen.add(field);
    }
    return true;
}
void ModularProcessor::importModuleComparisons(const std::array<ModuleCompare, slotCount>& incoming,
                                              bool module, int destination, int origin) {
    if (!module) {
        moduleComparisons = incoming;
        return;
    }
    moduleComparisons[size_t(destination)] = {};
    if (origin < 0 || origin >= slotCount || incoming[size_t(origin)].uid.isEmpty()
        || incoming[size_t(origin)].type != moduleType(destination))
        return;
    auto copy = incoming[size_t(origin)];
    copy.uid = juce::String(controlSuites.instances[size_t(destination)].uid);
    moduleComparisons[size_t(destination)] = std::move(copy);
}
