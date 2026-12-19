#pragma once
void ModularProcessor::updateMixer() {
    bool anyLoopSolo = false;
    for (int i = 0; i < loopCount; ++i)
        anyLoopSolo |= loopFiles[size_t(i)].sample && loopSolo[size_t(i)]->load() > .5f;
    const bool soloSynth = mixSynthSolo->load() > .5f;
    synthBus.target(mixSynthDb->load(), mixSynthPan->load(), !anyLoopSolo || soloSynth);
    masterBus.target(mixMasterDb->load(), 0);
    synthBusPeak = 0;
    for (size_t i = 0; i < size_t(loopCount); ++i)
        loopPlayer.set(int(i), loopFiles[i].sample.get(),
                       loopMute[i]->load() > .5f || (soloSynth && !anyLoopSolo),
                       loopSolo[i]->load() > .5f, loopFiles[i].beats, loopFiles[i].offset,
                       loopPlay[i]->load() > .5f, dbLevel(loopVolume[i]->load()), loopPan[i]->load());
}
void ModularProcessor::publishPeak(std::atomic<float>& meter, double value) {
    float old = meter.load(std::memory_order_relaxed);
    while (old < value && !meter.compare_exchange_weak(old, float(value), std::memory_order_relaxed)) {
    }
}
void ModularProcessor::finishMixer(juce::AudioBuffer<float>& out) {
    double peak = 0;
    for (int i = 0; i < out.getNumSamples(); ++i) {
        const auto y = masterBus.next({out.getSample(0, i), out.getSample(1, i)});
        peak = std::max({peak, std::abs(y.left), std::abs(y.right)});
        out.setSample(0, i, float(std::clamp(y.left, -1., 1.)));
        out.setSample(1, i, float(std::clamp(y.right, -1., 1.)));
    }
    publishPeak(mixerPeaks[0], synthBusPeak);
    for (int i = 0; i < loopCount; ++i)
        publishPeak(mixerPeaks[size_t(i + 1)], loopPlayer.peak(i) * loopGain);
    publishPeak(mixerPeaks[17], peak);
    publishPeak(meterPeak, peak);
    if (peak > 1)
        clipLatch.store(true);
}
