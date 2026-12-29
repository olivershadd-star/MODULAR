#pragma once
void suiteFixture(ModularProcessor& p) {
    p.setModuleType(0, anks::Module::Granular);
    p.setModuleType(1, anks::Module::Control1);
    set(p, "m1_grain_mode", 1);
    check(p.linkControlSuite(1), "Suite did not suggest its preceding granulator");
}
void checkSuiteSurface() {
    auto p = std::make_unique<ModularProcessor>();
    suiteFixture(*p);
    auto fields = p->controlSuiteFields(1);
    check(fields.size() == 3, "granular Suite lost existing advanced parameters");
    for (const auto& visible : p->granularSurfaceFields(0))
        for (const auto& f : fields)
            check(f.first != "m1_" + visible.first, "Suite duplicates a visible primary knob");
    check(fields[0].first == "m1_grain_softness" && fields[1].first == "m1_grain_scan"
              && fields[2].first == "m1_grain_window", "wrong granular complement");
    p->setModuleType(2, anks::Module::Filter);
    p->swapRackSlots(1, 2);
    p->clearControlSuite(1);
    check(p->suggestControlSuiteTarget(1) == 0 && p->linkControlSuite(1),
          "Suite suggestion stopped at an incompatible intermediate module");
    p->setModuleType(2, anks::Module::Control2);
    check(p->linkControlSuite(2, 0) && p->controlSuitePage(2) == 1
              && p->controlSuiteFields(2).empty(), "second Suite repeats first page");
    p->swapRackSlots(0, 5);
    check(p->controlSuiteTarget(1) == 0, "Suite followed visual neighbour after reordering");
    set(*p, "m1_grain_mode", 0);
    check(p->controlSuiteFields(1).empty() && p->controlSuiteTarget(1) == 0,
          "legacy mode exposed dormant modern commands or lost target");
    set(*p, "m1_grain_mode", 1);
    check(p->controlSuiteFields(1) == fields, "modern commands did not reactivate");
}
void checkSuiteWidget() {
    auto p = std::make_unique<ModularProcessor>();
    suiteFixture(*p);
    const int parameterCount = p->getParameters().size();
    RackSlot suite(*p, 1);
    suite.setBounds(0, 0, 540, 154);
    check(findControl(suite, "m1_grain_scan") && !findControl(suite, "m2_grain_scan"),
          "Suite controls do not address original parameters");
    check(findAny(suite, "control_suite_mode"), "Suite selector absent");
    auto* slider = dynamic_cast<juce::Slider*>(findControl(suite, "m1_grain_scan"));
    slider->setValue(.375, juce::sendNotificationSync);
    check(std::abs(get(*p, "m1_grain_scan") - .375f) < .002f,
          "Suite knob wrote a duplicate value instead of the original");
    check(p->getParameters().size() == parameterCount, "Suite added host parameters");
    p->setModuleType(0, anks::Module::Empty);
    p->setModuleType(0, anks::Module::Granular);
    suite.followScreen();
    check(p->controlSuiteActive(1) && p->controlSuiteTarget(1) < 0
              && p->controlSuiteFields(1).empty(), "deleted instance silently relinked");
}
void checkSuiteProjectAndInstrument() {
    auto p = std::make_unique<ModularProcessor>();
    suiteFixture(*p);
    set(*p, "m1_grain_scan", -.4f);
    juce::MemoryBlock data;
    p->getStateInformation(data);
    auto q = std::make_unique<ModularProcessor>();
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(q->controlSuiteTarget(1) == 0 && get(*q, "m1_grain_scan") == get(*p, "m1_grain_scan"),
          "Suite target or value lost on project restore");
    auto file = ModularProcessor::ankSFolder("Tests").getChildFile("Suite.anksres");
    check(p->saveInstrumentPreset(file), "cannot save Suite instrument");
    set(*q, "loop1_level", -9);
    check(q->loadInstrumentPreset(file) && q->controlSuiteTarget(1) == 0
              && get(*q, "loop1_level") == -9, "instrument Suite lost target or changed accompaniment");
    auto tree = bounceProject(*p);
    tree.removeChild(tree.getChildWithName("CONTROL_SUITES"), nullptr);
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), data);
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(!q->controlSuiteActive(1), "legacy project acquired Suite behaviour");
    auto bad = bounceProject(*p);
    bad.getChildWithName("CONTROL_SUITES").getChild(1).setProperty("slot", 0, nullptr);
    juce::AudioProcessor::copyXmlToBinary(*bad.createXml(), data);
    set(*q, "m1_grain_scan", .9f);
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(get(*q, "m1_grain_scan") > .89f, "malformed Suite partially replaced live project");
}
void checkSuiteRecipesAndBounce() {
    auto p = std::make_unique<ModularProcessor>();
    suiteFixture(*p);
    const auto folder = ModularProcessor::ankSFolder("Tests");
    const auto chain = folder.getChildFile("Suite-chain.anksrecipe");
    const auto module = folder.getChildFile("Suite-module.anksrecipe");
    check(p->saveRecipe(chain, false) && p->saveRecipe(module, true, 1), "Suite recipe save");
    p->clearControlSuite(1);
    check(p->loadRecipe(chain, false) && p->controlSuiteTarget(1) == 0, "chain lost Suite");
    check(p->loadRecipe(module, true, 2) && p->controlSuiteTarget(2) == 0
              && p->controlSuitePage(2) == 1, "copied Suite did not remap to next page");
    p->prepareToPlay(48000, 128);
    set(*p, "line_bpm", 240);
    check(p->startBounce(1).isEmpty(), "Suite bounce arm");
    runEditableBounce(*p);
    check(p->hasBounceState(0), "Suite bounce did not complete");
    p->setModuleType(0, anks::Module::Empty);
    p->clearControlSuite(1);
    check(p->resumeBounce(0).isEmpty() && p->controlSuiteTarget(1) == 0,
          "bounce recall lost Suite instance binding");
}
void checkSuiteAudioNeutrality() {
    auto p = std::make_unique<ModularProcessor>();
    suiteFixture(*p);
    p->chooseOscillatorSource();
    juce::MemoryBlock state;
    p->getStateInformation(state);
    auto q = std::make_unique<ModularProcessor>();
    q->setStateInformation(state.getData(), int(state.getSize()));
    q->setModuleType(1, anks::Module::Empty);
    p->prepareToPlay(48000, 128);
    q->prepareToPlay(48000, 128);
    juce::AudioBuffer<float> a(2, 128), b(2, 128);
    juce::MidiBuffer ma, mb;
    double energy = 0;
    for (int block = 0; block < 16; ++block) {
        ma.clear();
        mb.clear();
        if (block == 0) {
            ma.addEvent(juce::MidiMessage::noteOn(1, 60, .7f), 0);
            mb.addEvent(juce::MidiMessage::noteOn(1, 60, .7f), 0);
        }
        p->processBlock(a, ma);
        q->processBlock(b, mb);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 128; ++i) {
                check(a.getSample(ch, i) == b.getSample(ch, i), "Suite changed audio samples");
                energy += double(a.getSample(ch, i)) * a.getSample(ch, i);
            }
    }
    check(energy > 1e-6, "Suite neutrality fixture was silent");
}
void checkSuiteAndLegacyPages() {
    auto p = std::make_unique<ModularProcessor>();
    suiteFixture(*p);
    p->setModuleType(1, anks::Module::Control2);
    check(p->linkControlSuite(1), "mixed Suite binding");
    p->setModuleType(2, anks::Module::Control2);
    p->setModuleType(3, anks::Module::Control2);
    set(*p, "ob_type", float(int(anks::OscType::TableOnde)));
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    auto* engine = dynamic_cast<modular_screens::EngineCase*>(findAny(*editor, "engine_case"));
    auto* files = dynamic_cast<modular_screens::FilesCase*>(findAny(*editor, "files_case"));
    check(engine && files, "mixed control screens missing");
    engine->followTypes();
    files->screen.showPage(5);
    auto* first = dynamic_cast<RackSlot*>(findAny(*editor, "module_slot_2"));
    auto* second = dynamic_cast<RackSlot*>(findAny(*editor, "module_slot_3"));
    check(first && second, "mixed control panels missing");
    first->followScreen();
    second->followScreen();
    check(findControl(*first, "ob_wt_01") && findControl(*second, "ob_wt_09"),
          "Suite consumed a historical screen page");
    p->clearControlSuite(1);
    first->followScreen();
    check(findControl(*first, "ob_wt_09"), "screen page did not refresh after Suite mode change");
}
void checkControlSuites() {
    checkSuiteSurface();
    checkSuiteWidget();
    checkSuiteProjectAndInstrument();
    checkSuiteRecipesAndBounce();
    checkSuiteAudioNeutrality();
    checkSuiteAndLegacyPages();
}
