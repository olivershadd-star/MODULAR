#pragma once
#include "FactoryBank.h"
namespace modular_factory {
inline bool accompanimentParameter(const juce::String& id) {
    return id.startsWith("live_b_") || id.startsWith("loop") || id.startsWith("mix_") || id.startsWith("line_") ||
           id.startsWith("seq_") || id.startsWith("master_") || id == "synth_mute";
}
inline void setValue(juce::ValueTree& tree, const juce::String& id, float value) {
    auto node = tree.getChildWithProperty("id", id);
    if (node.isValid())
        node.setProperty("value", value, nullptr);
}
inline juce::ValueTree defaultState(ModularProcessor& p) {
    juce::ValueTree tree("ANKS3");
    for (auto* parameter : p.getParameters()) {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter);
        if (!ranged)
            continue;
        juce::ValueTree value("PARAM");
        value.setProperty("id", ranged->paramID, nullptr);
        value.setProperty("value", ranged->convertFrom0to1(ranged->getDefaultValue()), nullptr);
        tree.addChild(value, -1, nullptr);
    }
    tree.setProperty("rackChain", "0,1,2,3,4,5,6,7,8,9", nullptr);
    tree.setProperty("sourceName", "Oscillateurs / Atelier ANKS", nullptr);
    return tree;
}
inline int gestureField(const std::string& id) {
    for (size_t i = 0; i < anks::rackFields.size(); ++i)
        if (id == anks::rackFields[i].id)
            return int(i);
    for (size_t i = 0; i < anks::lightFields.size(); ++i)
        if (id == anks::lightFields[i].id)
            return int(anks::rackFields.size() + i);
    for (size_t i = 0; i < anks::lifeFields.size(); ++i)
        if (id == anks::lifeFields[i].id)
            return int(anks::rackFields.size() + anks::lightFields.size() + 10 + i);
    return -1;
}
inline juce::ValueTree gestureState(ModularProcessor& p, juce::ValueTree& tree,
                                   const anks::factory::Patch& patch) {
    juce::ValueTree performance("PERFORMANCE");
    for (size_t i = 0; i < patch.gestures.size(); ++i) {
        const auto& route = patch.gestures[i];
        auto id = "m" + juce::String(route.module + 1) + "_" + juce::String(route.field);
        auto* parameter = p.state.getParameter(id);
        const auto base = parameter->convertTo0to1(
            float(tree.getChildWithProperty("id", id).getProperty("value")));
        const auto low = std::min(base, parameter->convertTo0to1(float(route.low)));
        const auto high = std::max(base, parameter->convertTo0to1(float(route.high)));
        juce::ValueTree macro("MACRO");
        macro.setProperty("module", route.module, nullptr);
        macro.setProperty("field", gestureField(route.field), nullptr);
        macro.setProperty("low", low, nullptr);
        macro.setProperty("high", high, nullptr);
        performance.addChild(macro, -1, nullptr);
        const auto position = juce::jlimit(0.f, 1.f, (base - low) / (high - low));
        setValue(tree, "macro" + juce::String(int(i + 1)), position);
    }
    return performance;
}
inline juce::ValueTree patchState(ModularProcessor& p, const anks::factory::Patch& patch) {
    auto tree = defaultState(p);
    for (const auto& value : patch.values)
        setValue(tree, value.id, float(value.value));
    tree.addChild(gestureState(p, tree, patch), -1, nullptr);
    tree.setProperty("presetName", juce::String(patch.name), nullptr);
    tree.setProperty("presetFamily", juce::String(patch.family), nullptr);
    tree.setProperty("presetRevision", 1, nullptr);
    tree.setProperty("presetDescription", juce::String::fromUTF8(patch.description.c_str()), nullptr);
    return tree;
}
}
void ModularProcessor::preserveAccompaniment(juce::ValueTree& tree) {
    auto current = state.copyState();
    for (int i = 0; i < current.getNumChildren(); ++i) {
        auto value = current.getChild(i);
        const auto id = value.getProperty("id").toString();
        if (value.hasType("PARAM") && modular_factory::accompanimentParameter(id))
            modular_factory::setValue(tree, id, float(value.getProperty("value")));
    }
}
bool ModularProcessor::loadFactoryPreset(int index) {
    const auto& bank = anks::factory::bank();
    if (index < 0 || index >= int(bank.size()))
        return false;
    auto tree = modular_factory::patchState(*this, bank[size_t(index)]);
    juce::MemoryBlock data;
    copyXmlToBinary(*tree.createXml(), data);
    return restoreState(data.getData(), int(data.getSize()), true);
}
bool ModularProcessor::loadInstrumentPreset(const juce::File& file) {
    if (file.getSize() > 320 * 1024 * 1024)
        return false;
    juce::MemoryBlock data;
    return file.loadFileAsData(data) && restoreState(data.getData(), int(data.getSize()), true);
}
bool ModularProcessor::saveInstrumentPreset(const juce::File& file) {
    juce::MemoryBlock data;
    getStateInformation(data);
    auto xml = getXmlFromBinary(data.getData(), int(data.getSize()));
    auto tree = juce::ValueTree::fromXml(*xml);
    tree.removeChild(tree.getChildWithName("LIVE_RACK_B"), nullptr);
    tree.removeChild(tree.getChildWithName("VARIANTS"), nullptr);
    tree.removeChild(tree.getChildWithName("ARRANGER"), nullptr);
    for (int i = tree.getNumChildren() - 1; i >= 0; --i)
        if (tree.getChild(i).getProperty("id").toString().startsWith("live_b_"))
            tree.removeChild(i, nullptr);
    auto performance = tree.getChildWithName("PERFORMANCE");
    for (int i = performance.getNumChildren() - 1; i >= 0; --i)
        if (performance.getChild(i).hasType("LOOP"))
            performance.removeChild(i, nullptr);
    tree.removeChild(tree.getChildWithName("SIMPLE_SEQUENCE"), nullptr);
    copyXmlToBinary(*tree.createXml(), data);
    return file.replaceWithData(data.getData(), data.getSize());
}
juce::String ModularProcessor::currentPresetName() const {
    return state.state.getProperty("presetName", "Son personnel").toString();
}
bool ModularProcessor::exportFactoryBank(const juce::File& directory) {
    if (directory.createDirectory().failed())
        return false;
    const auto& bank = anks::factory::bank();
    for (size_t i = 0; i < bank.size(); ++i) {
        auto tree = modular_factory::patchState(*this, bank[i]);
        juce::MemoryBlock data;
        copyXmlToBinary(*tree.createXml(), data);
        auto name = juce::String(int(i + 1)).paddedLeft('0', 2) + " - " + juce::String(bank[i].name);
        if (!directory.getChildFile(name + ".anksres").replaceWithData(data.getData(), data.getSize()))
            return false;
    }
    return true;
}
