#pragma once
void liveBlock(ModularProcessor& p, int channel = 0, int note = 60) {
    juce::AudioBuffer<float> audio(2, 128);
    juce::MidiBuffer midi;
    if (channel)
        midi.addEvent(juce::MidiMessage::noteOn(channel, note, .5f), 0);
    p.processBlock(audio, midi);
}
void checkLiveIsolation() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    set(*p, "rack_on", 0);
    set(*p, "live_b_sequence", 0);
    p->enableLiveB(true);
    auto& b = p->liveRackB();
    b.chooseOscillatorSource();
    set(b, "rack_on", 0);
    liveBlock(*p, 1);
    check(p->activeVoiceCount.load() == 1 && b.activeVoiceCount.load() == 0,
          "Live A note leaked into B");
    liveBlock(*p, 2, 67);
    check(p->activeVoiceCount.load() == 1 && b.activeVoiceCount.load() == 1,
          "Live B note leaked into A or was lost");
    const auto before = p->liveRenderedSamples.load();
    check(loadTestSample(b).isEmpty(), "Live B sample import");
    liveBlock(*p);
    check(p->activeVoiceCount.load() == 1 && p->liveRenderedSamples.load() > before,
          "B source import interrupted A");
    set(b, "output", -9);
    check(get(*p, "output") == 0 && get(*p, "live_b_output") == -9,
          "Live B control changed A or was not exposed to host");
}
void checkLiveProject() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->enableLiveB(true);
    auto& b = p->liveRackB();
    check(loadTestSample(*p, 1).isEmpty() && loadTestSample(b, 2).isEmpty(), "Live WAV fixtures");
    set(b, "output", -7);
    b.setModuleType(2, Module::Granular);
    auto pattern = b.sequencePattern();
    pattern.steps[4] = {true, 7, 81};
    b.setSequencePattern(pattern);
    juce::MemoryBlock data;
    p->getStateInformation(data);
    auto q = std::make_unique<ModularProcessor>();
    q->prepareToPlay(48000, 128);
    q->setStateInformation(data.getData(), int(data.getSize()));
    auto& restored = q->liveRackB();
    check(q->liveBEnabled() && restored.moduleType(2) == Module::Granular
              && get(restored, "output") == -7 && restored.sequencePattern().steps[4].transpose == 7,
          "Live B construction did not round trip");
    check(q->loadFactoryPreset(0), "A factory recall with B");
    check(q->liveBEnabled() && get(*q, "live_b_output") == -7,
          "A factory recall overwrote Live B");
    check(restored.loadFactoryPreset(1), "B factory recall");
    check(get(*q, "line_play") == 0, "B factory recall changed shared transport");
}
void checkLiveFreeze();
void checkLiveRacks() {
    checkLiveIsolation();
    checkLiveProject();
    checkLiveFreeze();
}
void checkLiveFreeze() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    set(*p, "rack_on", 0);
    set(*p, "line_bpm", 240);
    auto empty = p->sequencePattern();
    for (auto& step : empty.steps)
        step.on = false;
    p->setSequencePattern(empty);
    p->enableLiveB(true);
    auto& b = p->liveRackB();
    b.chooseOscillatorSource();
    set(b, "rack_on", 0);
    set(b, "output", -8);
    liveBlock(*p, 1);
    const auto before = p->liveRenderedSamples.load();
    check(p->freezeLiveRack(1, 1).isEmpty(), "freeze B could not arm");
    runEditableBounce(*p);
    check(p->hasBounceState(0) && get(*p, "live_b_synth_mute") == 1 && get(*p, "synth_mute") == 0,
          "freeze B did not mute only B");
    check(p->activeVoiceCount.load() > 0 && p->liveRenderedSamples.load() > before + 48000,
          "freezing B interrupted the held A note");
    const auto saved = bounceLane(*p, 0).getChildWithName("BOUNCE_STATE");
    check(int(saved.getProperty("liveRack", -1)) == 1, "bounce lost originating rack");
    set(b, "output", -16);
    check(p->resumeBounce(0).isEmpty(), "B bounce could not resume");
    check(get(*p, "output") == 0 && get(*p, "live_b_output") == -8,
          "B bounce recalled into A or lost original control");
    liveBlock(*p);
    check(p->activeVoiceCount.load() > 0, "resume B panicked A");
    p->finishBounceEdit();
    liveBlock(*p);
    check(p->activeVoiceCount.load() > 0 && get(*p, "synth_mute") == 0,
          "returning B to audio muted A");
}
