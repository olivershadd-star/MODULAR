#pragma once
// Reuse the validated project restore path. No graph changes or loading in processBlock.
namespace modular_variants {
inline bool mixerParameter(const juce::String& id) {
    if (id.startsWith("mix_") || id.startsWith("master_") || id == "loop_level"
        || id == "live_b_level_db" || id == "live_b_pan")
        return true;
    if (!id.startsWith("loop"))
        return false;
    for (const auto* suffix : {"_level", "_pan", "_mute", "_solo", "_trim_db",
                               "_bass_db", "_mid_db", "_high_db"})
        if (id.endsWith(suffix))
            return true;
    return false;
}
}
int ModularProcessor::currentVariant() const {
    const juce::ScopedLock lock(controlSuiteLock);
    return variants.active;
}
bool ModularProcessor::hasVariant(int index) const {
    const juce::ScopedLock lock(controlSuiteLock);
    return index == 0 || variants.occupied(index);
}
juce::String ModularProcessor::variantName(int index) const {
    const juce::ScopedLock lock(controlSuiteLock);
    return variants.name(index);
}
void ModularProcessor::renameVariant(const juce::String& text) {
    const juce::ScopedLock lock(controlSuiteLock);
    variants.names[size_t(variants.active)] = text.trim().substring(0, 40);
}
juce::ValueTree ModularProcessor::variantSnapshot() {
    const juce::ScopedValueSetter<bool> capture(capturingVariant, true);
    juce::MemoryBlock data;
    getStateInformation(data);
    auto xml = getXmlFromBinary(data.getData(), int(data.getSize()));
    return xml ? juce::ValueTree::fromXml(*xml) : juce::ValueTree{};
}
juce::ValueTree ModularProcessor::saveVariants(const juce::ValueTree& snapshot) {
    variants.capture(snapshot);
    return variants.encode();
}
juce::String ModularProcessor::variantChangeError() const {
    if (liveOwner)
        return "Changer les variantes depuis le chassis principal.";
    if (bounceBusy())
        return "Terminer ou annuler le bounce avant de changer de variante.";
    if (value("line_play") > .5f)
        return "Arreter le sequenceur avant de changer de variante.";
    if (auto* head = getPlayHead())
        if (auto position = head->getPosition(); position && position->getIsPlaying())
            return "Arreter la lecture de l'hote avant de changer de variante.";
    return {};
}
juce::String ModularProcessor::duplicateVariant() {
    const juce::ScopedLock lock(controlSuiteLock);
    if (const auto error = variantChangeError(); error.isNotEmpty())
        return error;
    bool available = false;
    for (int i = 0; i < modular_variants::count; ++i)
        available |= !variants.occupied(i) && i != variants.active;
    if (!available)
        return "Les seize variantes sont deja utilisees.";
    variants.capture(variantSnapshot());
    variants.duplicate({});
    return {};
}
void ModularProcessor::preserveVariantMixer(juce::ValueTree& tree) {
    for (const auto& child : state.copyState()) {
        const auto id = child.getProperty("id").toString();
        if (child.hasType("PARAM") && modular_variants::mixerParameter(id)) {
            auto target = tree.getChildWithProperty("id", id);
            target.setProperty("value", child.getProperty("value"), nullptr);
        }
    }
    auto play = tree.getChildWithProperty("id", "line_play");
    play.setProperty("value", 0.f, nullptr);
}
juce::String ModularProcessor::selectVariant(int index) {
    const juce::ScopedLock lock(controlSuiteLock);
    if (const auto error = variantChangeError(); error.isNotEmpty())
        return error;
    if (index == variants.active)
        return {};
    if (!variants.occupied(index))
        return "Cette variante n'existe pas.";
    auto incoming = variants.snapshot(index);
    preserveVariantMixer(incoming);
    juce::MemoryBlock data;
    copyXmlToBinary(*incoming.createXml(), data);
    const auto outgoing = variantSnapshot();
    const juce::ScopedValueSetter<bool> recalling(recallingVariant, true);
    if (!restoreState(data.getData(), int(data.getSize())))
        return "Impossible de reprendre cette variante ; variante courante conservee.";
    variants.capture(outgoing);
    variants.active = index;
    return {};
}
