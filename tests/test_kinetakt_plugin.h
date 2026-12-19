#pragma once
void checkKinetaktPlayback() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 512);
    check(loadTestSample(*p).isEmpty(), "Kinetakt WAV fixture");
    set(*p, "rack_on", 0);
    set(*p, "root", 60);
    set(*p, "line_choke", 1);
    p->enableKinetakt();
    auto& edit = p->sequenceEditor();
    edit.trigClearTrack(15);
    auto config = edit.modularProject().patterns[0].tracks[15];
    config.extra[size_t(lab::TrigNote2 - lab::TrigExtraFirst)] = int16_t(std::lround(32 * 1000. / 49));
    edit.trigSetTrackConfig(15, config);
    lab::TrigStep hit;
    hit.trig = true;
    hit.note = 60;
    edit.trigSetStep(15, 0, hit);
    set(*p, "line_play", 1);
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    p->processBlock(audio, midi);
    check(p->activeVoiceCount.load() == 2, "Kinetakt chord collapsed by Coupe or duplicate player");
    check(audio.getMagnitude(0, 512) > .00001f, "Kinetakt synth silent");
    set(*p, "line_play", 0);
    for (int i = 0; i < 32; ++i)
        p->processBlock(audio, midi);
    check(p->activeVoiceCount.load() == 0, "Kinetakt stop left a stuck note");
}
void checkKinetaktState() {
    auto p = std::make_unique<ModularProcessor>();
    p->enableKinetakt();
    auto& editor = p->sequenceEditor();
    editor.selectSequence(3);
    lab::TrigStep hit;
    hit.trig = true;
    hit.micro = -8;
    hit.retrig = 3;
    editor.trigSetStep(15, 7, hit);
    editor.trigSetLock(15, 7, lab::TrigCcFirst + 2, .735);
    juce::MemoryBlock state;
    p->getStateInformation(state);
    auto q = std::make_unique<ModularProcessor>();
    q->setStateInformation(state.getData(), int(state.getSize()));
    const auto& back = q->sequenceEditor().modularProject();
    check(back.enabled && back.sequence == 3 && back.patterns[3].tracks[15].steps[7].micro == -8
          && back.patterns[3].tracks[15].steps[7].locks[0].value == 735, "Kinetakt state lost");
    check(q->loadFactoryPreset(0), "factory load with Kinetakt");
    check(q->sequenceEditor().modularProject().enabled
          && q->sequenceEditor().modularProject().patterns[3].tracks[15].steps[7].retrig == 3,
          "instrument preset replaced the sequencer");
    auto summary = q->sequencePattern();
    summary.steps[7].velocity = 91;
    q->setSequencePattern(summary);
    check(q->sequenceEditor().modularProject().patterns[3].tracks[15].steps[7].velocity == 91
          && q->sequenceEditor().modularProject().patterns[3].tracks[15].steps[7].micro == -8,
          "summary overwrote detailed trig properties");
    check(q->state.getParameter("loop16_pan") && !q->loadLoopBytes(15, {}, "reserved.wav").isEmpty(),
          "reserved lane changed parameter compatibility");
}
void checkKinetaktPage() {
    auto p = std::make_unique<ModularProcessor>();
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    editor->setSize(1880, 960);
    auto* button = dynamic_cast<juce::Button*>(findAny(*editor, "open_kinetakt"));
    auto* panel = findAny(*editor, "kinetakt_view");
    auto* rack = findAny(*editor, "rack_page");
    check(button && panel && rack && !panel->isVisible(), "Kinetakt page missing");
    button->onClick();
    juce::MessageManager::getInstance()->runDispatchLoopUntil(100);
    check(panel->isVisible() && !rack->isVisible() && p->sequenceEditor().modularProject().enabled,
          "Kinetakt button did not replace central rack");
    check(panel->getBounds() == juce::Rectangle<int>(400, 318, 1080, 632), "Kinetakt page bounds");
    auto* back = dynamic_cast<juce::Button*>(findAny(*panel, "kinetakt_back"));
    check(back, "Kinetakt Rack return missing");
    back->onClick();
    check(!panel->isVisible() && rack->isVisible(), "Kinetakt Rack return failed");
}
void checkKinetaktLegacyLane() {
    auto p = std::make_unique<ModularProcessor>();
    check(loadTestSample(*p).isEmpty(), "legacy archive WAV");
    juce::MemoryBlock state;
    p->getStateInformation(state);
    auto xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
    auto tree = juce::ValueTree::fromXml(*xml);
    auto performance = tree.getChildWithName("PERFORMANCE");
    int index = 0;
    for (int i = 0; i < performance.getNumChildren(); ++i) {
        auto loop = performance.getChild(i);
        if (loop.hasType("LOOP") && index++ == 15) {
            loop.setProperty("audio", xml->getStringAttribute("audioBase64"), nullptr);
            loop.setProperty("name", "Archive 16.wav", nullptr);
        }
    }
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), state);
    p->setStateInformation(state.getData(), int(state.getSize()));
    p->getStateInformation(state);
    xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
    performance = juce::ValueTree::fromXml(*xml).getChildWithName("PERFORMANCE");
    bool found = false;
    for (int i = 0; i < performance.getNumChildren(); ++i) {
        auto loop = performance.getChild(i);
        if (loop.getProperty("name").toString() == "Archive 16.wav")
            found = loop.getProperty("audio").toString().isNotEmpty();
    }
    check(found, "old lane 16 sample was discarded during state migration");
}
void checkKinetaktTransition() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 512);
    set(*p, "rack_on", 0);
    set(*p, "source_mode", 1);
    set(*p, "line_play", 1);
    set(*p, "line_choke", 0);
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    for (int i = 0; i < 190; ++i)
        p->processBlock(audio, midi);
    p->enableKinetakt();
    p->sequenceEditor().trigClearTrack(15);
    p->processBlock(audio, midi);
    for (int i = 0; i < 190; ++i)
        p->processBlock(audio, midi);
    check(p->activeVoiceCount.load() == 0, "legacy player left a held voice when enabling Kinetakt");
}
void checkKinetaktIntegration() {
    checkKinetaktPlayback();
    checkKinetaktState();
    checkKinetaktPage();
    checkKinetaktLegacyLane();
    checkKinetaktTransition();
}
