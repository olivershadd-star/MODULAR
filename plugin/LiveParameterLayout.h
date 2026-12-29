#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
namespace modular_live {
inline bool instrumentParameter(const juce::String& id) {
    if (id == "synth_mute" || id == "line_choke" || id == "loop")
        return true;
    return !id.startsWith("loop") && !id.startsWith("mix_") && !id.startsWith("line_")
           && !id.startsWith("seq_") && !id.startsWith("master_") && !id.startsWith("preview_");
}
inline juce::String hostId(const juce::String& id) {
    return instrumentParameter(id) ? "live_b_" + id : id;
}
inline std::unique_ptr<juce::RangedAudioParameter> cloneParameter(juce::RangedAudioParameter& p) {
    const juce::ParameterID id{hostId(p.paramID), 1};
    const auto name = "Live B / " + p.getName(100);
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(&p))
        return std::make_unique<juce::AudioParameterChoice>(id, name, choice->choices,
            juce::roundToInt(p.convertFrom0to1(p.getDefaultValue())));
    if (dynamic_cast<juce::AudioParameterBool*>(&p))
        return std::make_unique<juce::AudioParameterBool>(id, name, p.getDefaultValue() > .5f);
    return std::make_unique<juce::AudioParameterFloat>(id, name, p.getNormalisableRange(),
        p.convertFrom0to1(p.getDefaultValue()));
}
class ParameterLayout {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> secondary;
    bool root, completed = false;
public:
    explicit ParameterLayout(bool isRoot) : root(isRoot) {}
    template <class P> void add(std::unique_ptr<P> parameter) {
        std::unique_ptr<juce::RangedAudioParameter> copy;
        if (root && instrumentParameter(parameter->paramID))
            copy = cloneParameter(*parameter);
        layout.add(std::move(parameter));
        if (copy && completed)
            layout.add(std::move(copy));
        else if (copy)
            secondary.push_back(std::move(copy));
    }
    void finishLiveParameters() {
        if (!root || completed)
            return;
        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{"live_b_enabled", 1}, "Live B actif", false));
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"live_b_level_db", 1}, "Live B volume dB", -60, 6, 0));
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"live_b_pan", 1}, "Live B panoramique", -1, 1, 0));
        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{"live_b_sequence", 1}, "Live B sequence 16 pas", true));
        for (auto& parameter : secondary)
            layout.add(std::move(parameter));
        secondary.clear();
        completed = true;
    }
    juce::AudioProcessorValueTreeState::ParameterLayout release() {
        finishLiveParameters();
        return std::move(layout);
    }
};
} // namespace modular_live
