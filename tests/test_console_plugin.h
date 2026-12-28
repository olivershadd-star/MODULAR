#pragma once
void checkConsoleParameters() {
    auto p = std::make_unique<ModularProcessor>();
    const int previousLast = p->state.getParameter("zcr_preset")->getParameterIndex();
    for (int lane = 0; lane < 18; ++lane)
        for (int field = 0; field < 4; ++field) {
            auto* parameter = p->state.getParameter(ModularProcessor::consoleParameterId(lane, field));
            check(parameter && parameter->getParameterIndex() > previousLast,
                  "console parameters replaced historical indices");
            check(parameter->convertFrom0to1(parameter->getDefaultValue()) == 0,
                  "console default is not neutral");
        }
    set(*p, "loop1_bass_db", 5);
    set(*p, "mix_synth_mid_db", -4);
    set(*p, "mix_master_trim_db", -3);
    set(*p, "loop1_sequence_mode", 2);
    juce::MemoryBlock data;
    p->getStateInformation(data);
    auto q = std::make_unique<ModularProcessor>();
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(get(*q, "loop1_bass_db") == 5 && get(*q, "mix_synth_mid_db") == -4
              && get(*q, "mix_master_trim_db") == -3 && q->samplePlaybackMode(0) == 2,
          "console EQ or loop mode lost on restore");
    q->requestSampleEditor(3);
    check(q->samplerTrackRequested.load() == 3 && q->sequencerViewRequested.load(),
          "loop editor does not target its sequencer track");
    MixerPanel console(*q);
    console.setBounds(0, 0, 1860, 760);
    auto* fader = dynamic_cast<juce::Slider*>(findAny(console, "loop1_level"));
    check(fader && fader->getSliderStyle() == juce::Slider::LinearVertical,
          "console fader is not vertical");
    check(findAny(console, "loop1_bass_db") && findAny(console, "mix_master_high_db"),
          "channel equalizer missing from console");
}
void checkLegacyConsoleDefaults() {
    auto p = std::make_unique<ModularProcessor>();
    juce::MemoryBlock data;
    p->getStateInformation(data);
    auto xml = juce::AudioProcessor::getXmlFromBinary(data.getData(), int(data.getSize()));
    auto tree = juce::ValueTree::fromXml(*xml);
    for (int lane = 0; lane < 18; ++lane)
        for (int field = 0; field < 4; ++field)
            tree.removeChild(tree.getChildWithProperty("id",
                                 ModularProcessor::consoleParameterId(lane, field)), nullptr);
    for (int lane = 1; lane <= ModularProcessor::loopCount; ++lane)
        tree.removeChild(tree.getChildWithProperty("id", "loop" + juce::String(lane) + "_sequence_mode"),
                         nullptr);
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), data);
    set(*p, "loop1_bass_db", 12);
    set(*p, "mix_master_trim_db", 24);
    set(*p, "loop1_sequence_mode", 3);
    p->setStateInformation(data.getData(), int(data.getSize()));
    check(get(*p, "loop1_bass_db") == 0 && get(*p, "mix_master_trim_db") == 0
              && p->samplePlaybackMode(0) == 0, "old project gained EQ, trim or a new playback mode");
}
juce::MemoryBlock samplerConsoleFixture() {
    juce::MemoryOutputStream wav;
    wav.write("RIFF", 4);
    wav.writeInt(36 + 48000 * 8);
    wav.write("WAVEfmt ", 8);
    wav.writeInt(16);
    wav.writeShort(3);
    wav.writeShort(2);
    wav.writeInt(48000);
    wav.writeInt(48000 * 8);
    wav.writeShort(8);
    wav.writeShort(32);
    wav.write("data", 4);
    wav.writeInt(48000 * 8);
    for (int i = 0; i < 48000; ++i) {
        wav.writeFloat(.2f);
        wav.writeFloat(.1f);
    }
    return {wav.getData(), wav.getDataSize()};
}
float samplerConsoleEnergy(ModularProcessor& p, int blocks) {
    juce::AudioBuffer<float> audio(2, 128);
    juce::MidiBuffer midi;
    for (int i = 0; i < blocks; ++i)
        p.processBlock(audio, midi);
    return audio.getMagnitude(0, 128);
}
void checkSamplerPlaybackModes() {
    auto p = std::make_unique<ModularProcessor>();
    p->clearSample();
    set(*p, "synth_mute", 1);
    check(p->loadLoopBytes(0, samplerConsoleFixture(), "Sampler test.wav").isEmpty(), "sampler fixture");
    p->enableKinetakt();
    auto& project = p->sequenceEditor().modularProject();
    set(*p, "loop_level", 0);
    set(*p, "line_play", 1);
    set(*p, "loop1_sequence_mode", 2);
    p->prepareToPlay(48000, 128);
    check(samplerConsoleEnergy(*p, 40) < 1e-7, "retrigger mode played without notes");
    set(*p, "loop1_sequence_mode", 1);
    check(samplerConsoleEnergy(*p, 40) > .05, "continuous mode did not play its loop");
    check(p->mixerLeftPeaks[1].load() > p->mixerRightPeaks[1].load() * 1.9f,
          "console meters lost stereo channel identity");
    project.patterns[0].tracks[0].steps[0].trig = true;
    project.patterns[0].tracks[0].steps[0].length = 1;
    p->sequenceEditor().modularPublish();
    for (int mode : {2, 3}) {
        set(*p, "loop1_sequence_mode", float(mode));
        p->prepareToPlay(48000, 128);
        const auto energy = samplerConsoleEnergy(*p, 300);
        check(mode == 2 ? energy > .05 : energy < 1e-5,
              "retrigger ignored or gate did not follow note length");
    }
}
