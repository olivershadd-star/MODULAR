#pragma once
juce::String ModularProcessor::consoleParameterId(int lane, int field) {
    const char* suffix[] = {"trim_db", "bass_db", "mid_db", "high_db"};
    const auto prefix = lane == 0 ? juce::String("mix_synth_")
                       : lane == 17 ? juce::String("mix_master_") : "loop" + juce::String(lane) + "_";
    return prefix + suffix[std::clamp(field, 0, 3)];
}
void ModularProcessor::initConsoleTone() {
    for (int lane = 0; lane < 18; ++lane)
        for (int field = 0; field < 4; ++field)
            consoleTonePointers[size_t(lane)][size_t(field)] =
                state.getRawParameterValue(consoleParameterId(lane, field));
    for (int i = 0; i < loopCount; ++i)
        samplePlaybackPointers[size_t(i)] = state.getRawParameterValue(
            "loop" + juce::String(i + 1) + "_sequence_mode");
}
void ModularProcessor::prepareConsoleTone(double sr) {
    synthTone.prepare(sr);
    masterTone.prepare(sr);
    for (auto& p : mixerLeftPeaks)
        p.store(0);
    for (auto& p : mixerRightPeaks)
        p.store(0);
}
void ModularProcessor::updateConsoleTone() {
    auto apply = [&](int id, auto&& callback) {
        const auto& p = consoleTonePointers[size_t(id)];
        callback(p[0]->load(), p[1]->load(), p[2]->load(), p[3]->load());
    };
    apply(0, [&](auto... values) { synthTone.beginBlock(values...); });
    apply(17, [&](auto... values) { masterTone.beginBlock(values...); });
    for (int i = 0; i < loopCount; ++i)
        apply(i + 1, [&](auto... values) { loopPlayer.tone(i, values...); });
}
int ModularProcessor::samplePlaybackMode(int track) const {
    return track >= 0 && track < audioTrackCount
               ? std::clamp(int(samplePlaybackPointers[size_t(track)]->load()), 0, 3) : 0;
}
void ModularProcessor::requestSampleEditor(int track) {
    if (track < 0 || track >= audioTrackCount)
        return;
    samplerTrackRequested.store(track);
    sequencerViewRequested.store(true);
}
