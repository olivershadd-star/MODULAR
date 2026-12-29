#pragma once
void ModularProcessor::updateMixer() {
    bool anyLoopSolo = false;
    bool sequenceSolo = false;
    if (kinetaktEnabled)
        for (bool solo : kinetaktAudio->solo)
            sequenceSolo |= solo;
    for (int i = 0; i < audioTrackCount; ++i)
        anyLoopSolo |= loopFiles[size_t(i)].sample && loopSolo[size_t(i)]->load() > .5f;
    const bool soloSynth = mixSynthSolo->load() > .5f;
    const bool sequenceSynth = bounceEditing.load() >= 0 || !kinetaktEnabled
        || (!kinetaktAudio->mute[15] && (!sequenceSolo || kinetaktAudio->solo[15]));
    synthBus.target(mixSynthDb->load(), mixSynthPan->load(),
                    (!anyLoopSolo || soloSynth || bounceEditing.load() >= 0) && sequenceSynth);
    masterBus.target(mixMasterDb->load(), 0);
    masterEffects.beginBlock(readMasterSettings());
    synthBusPeak = 0;
    synthStereoPeak = {};
    updateConsoleTone();
    for (size_t i = 0; i < size_t(loopCount); ++i)
        loopPlayer.set(int(i), loopFiles[i].sample.get(),
                       i >= size_t(audioTrackCount) || (int(i) == bounceEditing.load() && i != 0)
                           || loopMute[i]->load() > .5f || (soloSynth && !anyLoopSolo)
                           || (kinetaktEnabled && (kinetaktAudio->mute[i]
                               || (sequenceSolo && !kinetaktAudio->solo[i]))),
                       i < size_t(audioTrackCount) && loopSolo[i]->load() > .5f, loopFiles[i].beats, loopFiles[i].offset,
                       loopPlay[i]->load() > .5f, dbLevel(loopVolume[i]->load()), loopPan[i]->load());
    updatePostRack();
}
void ModularProcessor::publishPeak(std::atomic<float>& meter, double value) {
    float old = meter.load(std::memory_order_relaxed);
    while (old < value && !meter.compare_exchange_weak(old, float(value), std::memory_order_relaxed)) {
    }
}
void ModularProcessor::finishMixer(juce::AudioBuffer<float>& out) {
    double peak = 0;
    anks::Stereo stereoPeak;
    for (int i = 0; i < out.getNumSamples(); ++i) {
        const auto bus = masterBus.next(masterTone.next({out.getSample(0, i), out.getSample(1, i)}));
        const auto y = masterEffects.next(bus);
        peak = std::max({peak, std::abs(y.left), std::abs(y.right)});
        stereoPeak.left = std::max(stereoPeak.left, std::abs(y.left));
        stereoPeak.right = std::max(stereoPeak.right, std::abs(y.right));
        out.setSample(0, i, float(std::clamp(y.left, -1., 1.)));
        out.setSample(1, i, float(std::clamp(y.right, -1., 1.)));
    }
    publishMasterMeters();
    publishPeak(mixerPeaks[0], synthBusPeak);
    for (int i = 0; i < audioTrackCount; ++i)
        publishPeak(mixerPeaks[size_t(i + 1)], loopPlayer.peak(i) * loopGain);
    publishPeak(mixerLeftPeaks[0], synthStereoPeak.left);
    publishPeak(mixerRightPeaks[0], synthStereoPeak.right);
    for (int i = 0; i < audioTrackCount; ++i) {
        const auto channels = loopPlayer.peaks(i);
        publishPeak(mixerLeftPeaks[size_t(i + 1)], channels.left * loopGain);
        publishPeak(mixerRightPeaks[size_t(i + 1)], channels.right * loopGain);
    }
    publishPeak(mixerLeftPeaks[17], stereoPeak.left);
    publishPeak(mixerRightPeaks[17], stereoPeak.right);
    publishPeak(mixerPeaks[17], peak);
    publishPeak(meterPeak, peak);
    if (peak > 1)
        clipLatch.store(true);
}
