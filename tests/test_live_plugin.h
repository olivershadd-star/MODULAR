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
void checkLiveFreezeA();
void checkLiveEditor();
void checkLiveDisabledAudio();
void checkLiveBadProject();
void checkLiveOtherCapture();
void checkLivePolyphony();
void checkLiveRacks() {
    checkLiveIsolation();
    checkLiveProject();
    checkLiveFreeze();
    checkLiveFreezeA();
    checkLiveEditor();
    checkLiveDisabledAudio();
    checkLiveBadProject();
    checkLiveOtherCapture();
    checkLivePolyphony();
}
void checkLivePreviewProject(ModularProcessor&);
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
    check(p->liveEditorFocus.load() == 1, "B recall did not request its editor view");
    check(get(*p, "output") == 0 && get(*p, "live_b_output") == -8,
          "B bounce recalled into A or lost original control");
    liveBlock(*p);
    check(p->activeVoiceCount.load() > 0, "resume B panicked A");
    checkLivePreviewProject(*p);
    p->finishBounceEdit();
    liveBlock(*p);
    check(p->activeVoiceCount.load() > 0 && get(*p, "synth_mute") == 0,
          "returning B to audio muted A");
}

void checkLiveEditor() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    auto* selectB = dynamic_cast<juce::Button*>(findAny(*editor, "live_select_b"));
    check(selectB, "Live B view missing");
    selectB->onClick();
    auto* output = findAny(*editor, "output");
    check(output && editor->getControlParameterIndex(*output)
              == p->state.getParameter("live_b_output")->getParameterIndex(),
          "Live B editor exposed A's Configure index");
    auto* enabled = dynamic_cast<juce::Button*>(findAny(*editor, "live_b_enabled"));
    check(enabled, "Live B enable missing");
    enabled->setToggleState(true, juce::sendNotificationSync);
    check(p->liveBEnabled(), "Live B enable does not enable audio");
    auto* selectA = dynamic_cast<juce::Button*>(findAny(*editor, "live_select_a"));
    selectA->onClick();
    output = findAny(*editor, "output");
    check(output && editor->getControlParameterIndex(*output)
              == p->state.getParameter("output")->getParameterIndex(),
          "Live A editor retained B's Configure index");
    editor.reset();
    editor.reset(p->createEditor());
    enabled = dynamic_cast<juce::Button*>(findAny(*editor, "live_b_enabled"));
    check(enabled && enabled->getToggleState(), "reopened editor initially shows active B as disabled");
}
void checkLiveFreezeA() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    set(*p, "line_bpm", 240);
    set(*p, "live_b_sequence", 0);
    p->enableLiveB(true);
    auto& b = p->liveRackB();
    b.chooseOscillatorSource();
    liveBlock(*p, 2);
    const auto before = b.liveRenderedSamples.load();
    check(p->freezeLiveRack(0, 1).isEmpty(), "freeze A could not arm");
    runEditableBounce(*p);
    check(p->hasBounceState(0) && get(*p, "synth_mute") == 1 && get(b, "synth_mute") == 0,
          "freeze A did not mute only A");
    check(b.activeVoiceCount.load() > 0 && b.liveRenderedSamples.load() > before + 48000,
          "freezing A interrupted B");
}

int previewLiveRack(const juce::File& destination, bool showB) {
    juce::ScopedJuceInitialiser_GUI gui;
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    p->setModuleType(0, Module::Granular);
    p->setModuleType(1, Module::Resonator);
    p->enableLiveB(true);
    auto& b = p->liveRackB();
    b.chooseOscillatorSource();
    b.setModuleType(0, Module::SemiModular);
    b.setModuleType(1, Module::SlewTexture);
    p->liveEditorFocus.store(showB ? 1 : 0);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    editor->setSize(1536, 850);
    juce::Image image(juce::Image::ARGB, editor->getWidth(), editor->getHeight(), true,
                      juce::SoftwareImageType{});
    {
        juce::Graphics graphics(image);
        editor->paintEntireComponent(graphics, true);
    }
    destination.deleteFile();
    auto stream = destination.createOutputStream();
    return stream && juce::PNGImageFormat{}.writeImageToStream(image, *stream) ? 0 : 1;
}
void checkLiveDisabledAudio() {
    auto p = std::make_unique<ModularProcessor>();
    auto reference = std::make_unique<ModularProcessor>();
    for (auto* processor : {p.get(), reference.get()}) {
        check(loadTestSample(*processor).isEmpty(), "A compatibility fixture");
        set(*processor, "rack_on", 0);
        processor->prepareToPlay(48000, 128);
    }
    p->liveRackB();
    juce::AudioBuffer<float> a(2, 128), b(2, 128);
    for (int n = 0; n < 100; ++n) {
        juce::MidiBuffer midiA, midiB;
        if (n == 0) {
            midiA.addEvent(juce::MidiMessage::noteOn(2, 60, .5f), 3);
            midiB.addEvents(midiA, 0, -1, 0);
        }
        p->processBlock(a, midiA);
        reference->processBlock(b, midiB);
        for (int ch = 0; ch < 2; ++ch)
            for (int sample = 0; sample < 128; ++sample)
                check(a.getSample(ch, sample) == b.getSample(ch, sample),
                      "a disabled B changed historical A audio or channel 2");
    }
}
void checkLiveBadProject() {
    auto p = std::make_unique<ModularProcessor>();
    p->enableLiveB(true);
    set(p->liveRackB(), "output", -5);
    auto tree = bounceProject(*p);
    tree.getChildWithName("LIVE_RACK_B").setProperty("version", 999, nullptr);
    juce::MemoryBlock data;
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), data);
    p->setStateInformation(data.getData(), int(data.getSize()));
    check(p->liveBEnabled() && get(*p, "live_b_output") == -5,
          "malformed B project replaced the running constructions");
}
void checkLivePreviewProject(ModularProcessor& p) {
    auto tree = bounceProject(p);
    check(int(tree.getChildWithName("PERFORMANCE").getProperty("editingLiveRack", -1)) == 1,
          "B preview project did not retain its rack selector");
    auto q = std::make_unique<ModularProcessor>();
    q->prepareToPlay(48000, 128);
    juce::MemoryBlock data;
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), data);
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(q->editingBounceTrack() == 0 && q->liveBEnabled(), "B preview project not restored");
    check(q->loadFactoryPreset(0), "A preset during B preview");
    check(q->editingBounceTrack() == 0, "A preset closed B preview and layered its audio");
    const auto saved = bounceProject(*q).getChildWithName("PERFORMANCE");
    check(int(saved.getProperty("editingLiveRack", -1)) == 1, "B preview moved to A after preset");
}

void checkLiveOtherCapture() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    set(*p, "line_bpm", 240);
    check(p->startBounce(1).isEmpty(), "A construction fixture could not arm");
    runEditableBounce(*p);
    check(p->resumeBounce(0).isEmpty(), "A preview fixture could not resume");
    p->enableLiveB(true);
    p->liveRackB().chooseOscillatorSource();
    check(p->freezeLiveRack(1, 1).isEmpty(), "B capture beside A preview could not arm");
    p->finishBounceEdit();
    p->serviceBounce();
    check(p->bounceBusy(), "closing A preview cancelled B capture");
    p->cancelBounce();
    p->serviceBounce();
}
void checkLivePolyphony() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    set(*p, "rack_on", 0);
    p->enableLiveB(true);
    auto& b = p->liveRackB();
    b.chooseOscillatorSource();
    set(b, "rack_on", 0);
    set(*p, "polyphony", 8);
    set(b, "polyphony", 8);
    juce::AudioBuffer<float> audio(2, 128);
    juce::MidiBuffer midi;
    for (int i = 0; i < 8; ++i) {
        midi.addEvent(juce::MidiMessage::noteOn(1, 48 + i, .02f), 0);
        midi.addEvent(juce::MidiMessage::noteOn(2, 60 + i, .02f), 0);
    }
    p->processBlock(audio, midi);
    check(p->activeVoiceCount.load() == 8 && b.activeVoiceCount.load() == 8,
          "the two racks share a voice budget or one rack became monophonic");
}
