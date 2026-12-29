#pragma once
void checkPostRackAudioLane() {
    auto p = std::make_unique<ModularProcessor>();
    set(*p, "synth_mute", 1);
    set(*p, "loop_level", 0);
    set(*p, "line_play", 1);
    check(p->loadLoopBytes(0, samplerConsoleFixture(), "WAV.wav").isEmpty(), "post fixture load");
    check(p->loadLoopBytes(1, samplerConsoleFixture(), "Reference.wav").isEmpty(), "other lane load");
    p->prepareToPlay(48000, 128);
    const auto before = samplerConsoleEnergy(*p, 300);
    set(*p, "loop1_post_enabled", 1);
    set(*p, "loop1_post_fx_on", 0);
    set(*p, "loop1_post_filter_mode", 1);
    set(*p, "loop1_post_cutoff", 2000);
    const auto after = samplerConsoleEnergy(*p, 400);
    check(before > .35f && after > .18f && after < .22f,
          "audio post rack missing, processing another track, or applied twice");
    set(*p, "loop1_post_enabled", 0);
    check(std::abs(samplerConsoleEnergy(*p, 300) - before) < .001,
          "post rack did not return to exact neutral bypass");
}
void postBounceFixture(ModularProcessor& p) {
    p.chooseOscillatorSource();
    set(p, "mix_synth_mid_db", 6);
    set(p, "loop_level", 0);
    set(p, "line_bpm", 240);
    auto pattern = p.sequencePattern();
    for (auto& step : pattern.steps)
        step = {};
    pattern.steps[0] = {true, 0, 100};
    p.setSequencePattern(pattern);
    p.prepareToPlay(48000, 128);
    check(p.startBounce(1).isEmpty(), "post bounce arm");
    runEditableBounce(p);
    check(p.hasBounceState(0), "post bounce construction missing");
}
void checkPostRebounce(ModularProcessor& p, const juce::ValueTree& old) {
    check(p.rebounce(0).isEmpty(), "post rebounce arm");
    p.cancelBounce();
    p.serviceBounce();
    check(bounceLane(p, 0).isEquivalentTo(old), "failed rebounce destroyed prior generation");
    check(p.rebounce(0).isEmpty(), "post rebounce retry");
    runEditableBounce(p);
    check(get(p, "loop1_post_enabled") == 1 && get(p, "loop1_post_cutoff") == 4000
              && std::abs(get(p, "loop1_post_fx_mix") - .35f) < .001,
          "rebounce lost downstream rack");
    const auto construction = bounceLane(p, 0).getChildWithName("BOUNCE_STATE").getChildWithName("ANKS3");
    check(!construction.getChildWithProperty("id", "loop1_post_enabled").isValid(),
          "downstream rack was embedded in source construction");
    p.mixerPeaks[0].store(0);
    samplerConsoleEnergy(p, 100);
    check(p.editingBounceTrack() == -1 && get(p, "synth_mute") == 1
              && p.mixerPeaks[0].load() == 0, "rebounce layered the live source with its audio");
}
void checkPostRackBounce() {
    auto p = std::make_unique<ModularProcessor>();
    postBounceFixture(*p);
    set(*p, "loop1_post_enabled", 1);
    set(*p, "loop1_post_cutoff", 4000);
    set(*p, "loop1_post_fx_mix", .35f);
    set(*p, "mix_synth_db", -60);
    check(p->resumeBounce(0).isEmpty(), "cannot preview source through post rack");
    check(get(*p, "loop1_post_enabled") == 1 && get(*p, "loop1_post_cutoff") == 4000,
          "source recall overwrote downstream controls");
    // The bounce fixture deliberately stops transport when capture completes.
    set(*p, "line_play", 1);
    p->mixerPeaks[0].store(0);
    p->mixerPeaks[1].store(0);
    samplerConsoleEnergy(*p, 400);
    check(p->mixerPeaks[0].load() == 0, "source preview leaked to synth bus");
    check(p->mixerPeaks[1].load() > .001, "playing source did not enter its audio-track rack");
    const auto old = bounceLane(*p, 0).createCopy();
    p->finishBounceEdit();
    p->mixerPeaks[0].store(0);
    samplerConsoleEnergy(*p, 64);
    check(p->editingBounceTrack() == -1 && p->mixerPeaks[0].load() == 0
              && bounceLane(*p, 0).isEquivalentTo(old), "return Audio leaked source or changed its file");
    check(p->resumeBounce(0).isEmpty(), "cannot reopen post source after return Audio");
    checkPostRebounce(*p, old);
}
void checkPostRackState() {
    auto p = std::make_unique<ModularProcessor>();
    postBounceFixture(*p);
    set(*p, "loop1_post_enabled", 1);
    set(*p, "loop1_post_reverse", 1);
    set(*p, "loop1_post_cutoff", 3456);
    set(*p, "loop1_post_fx_a2", .78f);
    check(p->resumeBounce(0).isEmpty(), "state fixture recall");
    juce::MemoryBlock data;
    p->getStateInformation(data);
    auto q = std::make_unique<ModularProcessor>();
    PostRackPanel panel(*q);
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(q->editingBounceTrack() == 0 && get(*q, "loop1_post_cutoff") == 3456
              && get(*q, "loop1_post_reverse") == 1
              && std::abs(get(*q, "loop1_post_fx_a2") - .78f) < .001,
          "project lost downstream rack or preview state");
    const auto preset = ModularProcessor::ankSFolder("Tests").getChildFile("PostRack.anksres");
    check(p->saveInstrumentPreset(preset), "post instrument save failed");
    set(*q, "loop1_post_fx_a2", .45f);
    check(q->loadInstrumentPreset(preset) && std::abs(get(*q, "loop1_post_fx_a2") - .45f) < .001,
          "instrument recall changed the audio-track rack");
    auto legacy = bounceProject(*p);
    for (int i = 0; i < anks::post::Count; ++i)
        legacy.removeChild(legacy.getChildWithProperty("id",
                ModularProcessor::postRackParameterId(i)), nullptr);
    juce::AudioProcessor::copyXmlToBinary(*legacy.createXml(), data);
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(get(*q, "loop1_post_enabled") == 0, "legacy project acquired active downstream effects");
}
void checkPostRackWidgets() {
    auto p = std::make_unique<ModularProcessor>();
    PostRackPanel panel(*p);
    check(findControl(panel, "loop1_post_cutoff") && findControl(panel, "loop1_post_fx_a5"),
          "post rack knobs missing");
    auto* choice = dynamic_cast<juce::ComboBox*>(findAny(panel, "loop1_post_tone_kind"));
    check(choice != nullptr, "post module selector missing");
    choice->setSelectedId(3, juce::sendNotificationSync);
    check(get(*p, "loop1_post_tone_kind") == 2 && findControl(panel, "loop1_post_drive"),
          "post module selector does not expose saturation controls");
    auto* enabled = dynamic_cast<juce::ToggleButton*>(findAny(panel, "loop1_post_enabled"));
    check(enabled != nullptr, "post global bypass missing");
    enabled->setToggleState(true, juce::sendNotificationSync);
    check(get(*p, "loop1_post_enabled") == 1, "post bypass does not address its host parameter");
    LoopLane lane(*p, 0), other(*p, 1);
    check(findAny(lane, "loop_post_rack_0")->isVisible()
              && !findAny(other, "loop_post_rack_1")->isVisible(), "prototype rack button scope changed");
}
int previewPostRack(const juce::File& destination) {
    juce::ScopedJuceInitialiser_GUI gui;
    auto p = std::make_unique<ModularProcessor>();
    KnobLook look;
    PostRackPanel panel(*p);
    panel.setLookAndFeel(&look);
    juce::Image image(juce::Image::ARGB, panel.getWidth(), panel.getHeight(), true,
                      juce::SoftwareImageType{});
    {
        juce::Graphics graphics(image);
        panel.paintEntireComponent(graphics, true);
    }
    destination.deleteFile();
    auto stream = destination.createOutputStream();
    const bool saved = stream && juce::PNGImageFormat{}.writeImageToStream(image, *stream);
    panel.setLookAndFeel(nullptr);
    return saved ? 0 : 1;
}
void checkPostRacks() {
    checkPostRackAudioLane();
    checkPostRackBounce();
    checkPostRackState();
    checkPostRackWidgets();
}
