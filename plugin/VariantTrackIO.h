#pragma once
#include "VariantTrackSequence.h"
namespace modular_variants {
inline juce::ValueTree trackAudio(const juce::ValueTree& root, int lane) {
    if (lane < 0 || lane >= anks::kinetakt::audioTracks)
        return {};
    int index = 0;
    for (auto node : root.getChildWithName("PERFORMANCE"))
        if (node.hasType("LOOP") && index++ == lane)
            return node;
    return {};
}
inline std::vector<juce::String> trackParameterIds(int lane) {
    const auto prefix = "loop" + juce::String(lane + 1) + "_";
    std::vector<juce::String> ids{prefix + "play", prefix + "sequence_mode"};
    if (lane == 0)
        for (const auto& field : anks::post::fields)
            ids.push_back(juce::String(anks::post::prefix) + field.id);
    return ids;
}
}
bool ModularProcessor::loopHasAudio(int lane) const {
    const juce::ScopedLock lock(loopFileLock);
    return lane >= 0 && lane < audioTrackCount && loopFiles[size_t(lane)].sample != nullptr;
}
std::vector<std::pair<int, juce::String>> ModularProcessor::variantTracks(int index) const {
    const juce::ScopedLock lock(controlSuiteLock);
    std::vector<std::pair<int, juce::String>> result;
    if (index == variants.active || !variants.occupied(index))
        return result;
    for (int lane = 0; lane < audioTrackCount; ++lane) {
        const auto audio = modular_variants::trackAudio(variants.states[size_t(index)], lane);
        if (audio.getProperty("audio").toString().isNotEmpty())
            result.emplace_back(lane, audio.getProperty("name", "Audio").toString());
    }
    return result;
}
juce::String ModularProcessor::prepareVariantTrack(const juce::ValueTree& tree, LoopFile& result) {
    if (!tree.isValid() || !result.bytes.fromBase64Encoding(tree.getProperty("audio").toString())
        || result.bytes.getSize() == 0)
        return "La piste source ne contient pas d'audio valide.";
    if (const auto error = anks::decodeSample(result.bytes, result.sample, 60, 32 * 1024 * 1024);
        error.isNotEmpty())
        return error;
    result.name = tree.getProperty("name", "Audio").toString();
    result.beats = double(tree.getProperty("beats", 4));
    result.offset = double(tree.getProperty("offset", 0));
    if (!std::isfinite(result.beats) || result.beats < .25 || result.beats > 256
        || !std::isfinite(result.offset) || result.offset < 0 || result.offset >= 256)
        return "Longueur ou decalage de la piste source invalide.";
    result.construction = tree.getChildWithName("BOUNCE_STATE").createCopy();
    if (result.construction.isValid() && !validBounceConstruction(result.construction))
        return "Construction de la piste source invalide.";
    return {};
}
bool ModularProcessor::readVariantTrackParameters(const juce::ValueTree& root, int lane,
                         std::vector<std::pair<juce::String, float>>& values) const {
    for (const auto& id : modular_variants::trackParameterIds(lane)) {
        const auto saved = root.getChildWithProperty("id", id);
        auto* parameter = state.getParameter(id);
        if (!saved.isValid() || parameter == nullptr)
            return false;
        const float value = float(saved.getProperty("value"));
        const auto& range = parameter->getNormalisableRange();
        if (!std::isfinite(value) || value < range.start || value > range.end)
            return false;
        values.emplace_back(id, value);
    }
    return true;
}
void ModularProcessor::installVariantTrack(int lane, LoopFile& incoming,
                   const anks::kinetakt::Project& sequence,
                   const std::vector<std::pair<juce::String, float>>& values) {
    loopPlayer.set(lane, nullptr, false, false);
    std::swap(loopFiles[size_t(lane)], incoming);
    kinetaktWaveformSources[size_t(lane)] = nullptr;
    kinetakt.modularRestore(sequence);
    for (const auto& [id, value] : values)
        putParameter(id, value);
    if (lane == 0)
        audioPostRack.reset();
}
juce::String ModularProcessor::copyVariantTrack(int index, int lane) {
    const juce::ScopedLock controlLock(controlSuiteLock);
    if (const auto error = variantChangeError(); error.isNotEmpty())
        return error;
    if (!variants.occupied(index) || index == variants.active || lane < 0 || lane >= audioTrackCount)
        return "Choisir une piste audio d'une autre variante.";
    if (bounceEditing.load() == lane)
        return "Terminer la reprise de cette piste avant de la remplacer.";
    const auto& source = variants.states[size_t(index)];
    auto from = std::make_unique<anks::kinetakt::Project>();
    if (!readKinetakt(source.getChildWithName("KINETAKT"), *from))
        return "Sequence source invalide.";
    auto sequence = std::make_unique<anks::kinetakt::Project>(kinetakt.modularProject());
    if (from->enabled && !sequence->enabled)
        return "Activer Kinetakt dans la variante courante pour recevoir cette sequence.";
    if (!modular_variants::copyTrackSequence(*from, *sequence, lane))
        return "La copie depasserait la capacite des scenes ; destination conservee.";
    std::vector<std::pair<juce::String, float>> values;
    if (!readVariantTrackParameters(source, lane, values))
        return "Reglages de lecture ou du rack aval invalides.";
    if (!from->enabled)
        values[1].second = 1.f; // Continue: a free loop must not inherit dormant trigger playback.
    LoopFile incoming;
    if (const auto error = prepareVariantTrack(modular_variants::trackAudio(source, lane), incoming);
        error.isNotEmpty())
        return error;
    const juce::ScopedLock audioLock(getCallbackLock());
    const juce::ScopedLock fileLock(loopFileLock);
    if (const auto error = variantChangeError(); error.isNotEmpty())
        return error;
    if (bounceEditing.load() == lane)
        return "Cette piste est maintenant en cours de reprise.";
    installVariantTrack(lane, incoming, *sequence, values);
    return {};
}
