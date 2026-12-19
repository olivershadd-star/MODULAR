#pragma once
bool hasScreenParameter(const modular_screens::ScreenDisplay& screen, const juce::String& id) {
    for (const auto& row : screen.visibleRows())
        if (row.paramId == id)
            return true;
    return false;
}
void checkSharedMenus(ModularProcessor& p, modular_screens::FilesCase& files,
                      modular_screens::ScreenCase& right) {
    check(files.screen.pageCount() == 6 && right.screen.pageCount() == 6, "twelve menus missing");
    for (int page = 0; page < 6; ++page) {
        files.screen.showPage(page);
        check(files.screen.pageCount() == 6 && right.screen.pageCount() == 6,
              "a shared page hid a menu bar");
    }
    check(files.screen.visibleRows()[0].paramId == "oa_type"
              && right.screen.visibleRows()[0].paramId == "ob_type", "A/B oscillators reversed");
    right.screen.showPage(1);
    check(hasScreenParameter(files.screen, "attack") && right.screen.visibleRows().empty(),
          "Envelope from menu B must occupy A and leave B empty");
    right.screen.showPage(0);
    check(!files.screen.visibleRows().empty() && !right.screen.visibleRows().empty(),
          "Mixage did not continue from A to B");
    files.screen.showPage(2);
    check(right.screen.visibleRows().empty(), "Bounce leaked an old page on screen B");
    files.screen.showPage(4);
    check(right.screen.visibleRows().empty(), "Atelier leaked an old page on screen B");
    files.screen.showPage(5);
    files.screen.showPage(1);
    check(get(p, "source_mode") == 1, "empty Wave page stopped oscillators");
}
void checkSharedLibrary(ModularProcessor& p, modular_screens::FilesCase& files,
                        modular_screens::ScreenCase& right, const juce::File& root) {
    files.library.add(root);
    files.library.folder = juce::File{};
    files.refreshLibrary();
    files.screen.showPage(0);
    int index = -1;
    for (int i = 0; i < int(files.screen.visibleRows().size()); ++i)
        if (files.screen.visibleRows()[size_t(i)].name == root.getFileName())
            index = i;
    check(index >= 0, "library root missing from A");
    files.screen.selectRow(index);
    files.screen.ok();
    check(right.screen.visibleRows().size() == 3 && right.screen.visibleRows()[1].name == "Kicks/",
          "library contents missing from B");
    right.screen.selectRow(1);
    right.screen.ok();
    check(right.screen.visibleRows()[1].name == "sine.wav", "folder selection failed");
    right.screen.selectRow(1);
    right.screen.ok();
    check(p.hasWave() && p.sampleLabel() == "sine.wav" && get(p, "source_mode") == 0,
          "library WAV did not become the source");
    right.screen.ok();
    check(!p.hasWave(), "second activation did not deselect WAV");
    files.library.removeCurrent();
}
void checkSharedControls(ModularProcessor& p, juce::Component& editor,
                         modular_screens::FilesCase& files, modular_screens::ScreenCase& right) {
    auto* play = dynamic_cast<juce::Button*>(findAny(editor, "osc_play"));
    auto* clear = findAny(editor, "clear_wav");
    check(play && clear && play->getParentComponent() == &files
              && play->getRight() <= clear->getX(), "oscillator transport not beside Clear in A");
    p.chooseWaveSource(true);
    play->onClick();
    check(get(p, "source_mode") == 1 && files.screen.currentPage() == 5, "Play did not select oscillators");
    play->onClick();
    check(get(p, "source_mode") == 0, "explicit Stop did not silence an empty source");
    p.setModuleType(0, Module::Control1);
    auto* slot = dynamic_cast<RackSlot*>(findAny(editor, "module_slot_0"));
    right.screen.showPage(2);
    slot->followScreen();
    check(findControl(*slot, "input") && findControl(*slot, "polyphony"),
          "Control1 did not follow menu B's content on screen A");
    right.screen.showPage(1);
    slot->followScreen();
    check(findControl(*slot, "env_decay") && findControl(*slot, "env_sustain"),
          "Control1 did not follow the envelope page");
}
void checkExclusiveSource() {
    auto p = std::make_unique<ModularProcessor>();
    auto q = std::make_unique<ModularProcessor>();
    check(loadTestSample(*p).isEmpty(), "exclusive source WAV fixture");
    p->chooseOscillatorSource();
    juce::MemoryBlock state;
    p->getStateInformation(state);
    q->setStateInformation(state.getData(), int(state.getSize()));
    q->clearSample();
    q->chooseWaveSource();
    check(get(*q, "source_mode") == 1, "empty Wave did not preserve running oscillators");
    for (auto* processor : {p.get(), q.get()}) {
        set(*processor, "rack_on", 0);
        processor->prepareToPlay(48000, 128);
    }
    juce::AudioBuffer<float> a(2, 128), b(2, 128);
    juce::MidiBuffer ma, mb;
    ma.addEvent(juce::MidiMessage::noteOn(1, 60, .2f), 0);
    mb.addEvent(juce::MidiMessage::noteOn(1, 60, .2f), 0);
    double difference = 0;
    for (int block = 0; block < 100; ++block) {
        p->processBlock(a, ma);
        q->processBlock(b, mb);
        for (int frame = 0; frame < 128; ++frame)
            difference += std::abs(a.getSample(0, frame) - b.getSample(0, frame));
    }
    check(difference < 1e-5, "Oscillators menu layered the loaded WAV");
    p->chooseWaveSource();
    check(p->hasWave() && get(*p, "source_mode") == 0 && get(*p, "source_exclusive") == 1,
          "Wave switch lost its file or its exclusive source choice");
}
