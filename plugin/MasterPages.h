#pragma once
// Included within modular_screens, after VoiceCase.
inline Row VoiceCase::masterParameter(modular_master::Field field, juce::String label,
                                     std::function<juce::String(float)> format) {
    const auto& info = modular_master::fields[size_t(field)];
    return info.toggle ? toggleRow(processor.state, info.id, std::move(label))
                       : parameterRow(processor.state, info.id, std::move(label), std::move(format));
}
inline Row VoiceCase::masterMeter(juce::String label, modular_master::Meter field, bool reduction) {
    return {std::move(label), [this, field, reduction] {
        const float value = levels[size_t(field)];
        if (reduction)
            return juce::String(value, 1) + " dB";
        return value > 1e-5f ? juce::String(20 * std::log10(value), 1) + " dBFS" : "silence";
    }, nullptr, nullptr};
}
inline Page VoiceCase::voicePage() {
    using namespace modular_master;
    Row voices{"Voix actives", [this] {
        return juce::String(processor.activeVoiceCount.load()) + " / "
            + juce::String(int(processor.state.getRawParameterValue("polyphony")->load()));
    }, nullptr, nullptr};
    return {"Voix", {parameterRow(processor.state, "polyphony", "Polyphonie"), voices,
        masterParameter(Bypass, "Bypass mastering"),
        masterParameter(Input, "Entree mastering", dbText),
        parameterRow(processor.state, "mix_master_db", "Volume master", dbText),
        masterMeter("Entree", InputPeak), masterMeter("Sortie", OutputPeak)}};
}
inline Page VoiceCase::compressorPage() {
    using namespace modular_master;
    auto ms = [](float v) { return juce::String(v, 1) + " ms"; };
    auto ratio = [](float v) { return juce::String(v, 1) + " : 1"; };
    auto hz = [](float v) { return v < 1 ? juce::String("Off") : juce::String(int(v)) + " Hz"; };
    return {"Comp", {masterParameter(Bypass, "Bypass mastering"),
        masterParameter(Compressor, "Compression active"),
        masterMeter("Reduction", CompressorReduction, true),
        masterParameter(Threshold, "Seuil", dbText), masterParameter(Ratio, "Ratio", ratio),
        masterParameter(Attack, "Attaque", ms), masterParameter(Release, "Relachement", ms),
        masterParameter(Knee, "Coude doux", dbText), masterParameter(Makeup, "Compensation", dbText),
        masterParameter(Mix, "Dose compression", percentText),
        masterParameter(Sidechain, "Coupe-bas detecteur", hz)}};
}
inline Page VoiceCase::limiterPage() {
    using namespace modular_master;
    auto ms = [](float v) { return juce::String(int(v)) + " ms"; };
    auto ceiling = [](float v) { return juce::String(v, 1) + " dBFS"; };
    return {"Lim", {masterParameter(Bypass, "Bypass mastering"),
        masterParameter(Limiter, "Limiteur actif"), masterMeter("Reduction", LimiterReduction, true),
        masterParameter(Ceiling, "Plafond", ceiling),
        masterParameter(LimitInput, "Entree limiteur", dbText),
        masterParameter(LimitRelease, "Relachement", ms),
        masterMeter("Avant limiteur", BeforeLimiterPeak),
        masterMeter("Sortie", OutputPeak),
        textRow("Type", "Stereo / sans latence")}};
}
