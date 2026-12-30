#pragma once
int advancedField(const char* id) {
    for (size_t i = 0; i < anks::rackFields.size(); ++i)
        if (juce::String(id) == anks::rackFields[i].id)
            return int(i);
    throw std::runtime_error("unknown control test field");
}
void bindControlMacro(ModularProcessor& p, int macro, int slot, const char* field, float value) {
    auto settings = p.macroInfo(macro).settings;
    settings.module = slot;
    settings.field = advancedField(field);
    p.setMacro(macro, settings);
    set(p, ModularProcessor::macroParameterId(macro).toRawUTF8(), value);
}
void checkFourBankAudio() {
    auto p = std::make_unique<ModularProcessor>();
    check(p->state.getParameter("macro32") != nullptr, "fourth bank not exposed to host");
    p->setModuleType(0, Module::Granular);
    p->setModuleType(1, Module::Resonator);
    p->setModuleType(2, Module::Filter);
    bindControlMacro(*p, 8, 0, "grain_scan", .75f);
    bindControlMacro(*p, 16, 1, "b2_brightness", .4f);
    bindControlMacro(*p, 24, 2, "eq1_freq", .6f);
    p->prepareToPlay(48000, 128);
    liveBlock(*p);
    const double before = p->liveModulation("m1_grain_scan");
    check(std::isfinite(before) && before > .99 && before < 1.01,
          "hidden granular scan is not controlled by bank B");
    check(std::isfinite(p->liveModulation("m2_b2_brightness"))
              && std::isfinite(p->liveModulation("m3_eq1_freq")), "hidden banks not active together");
    p->setMacroBank(3);
    liveBlock(*p);
    check(p->liveModulation("m1_grain_scan") == before, "bank selection changed the audio controls");
    bindControlMacro(*p, 9, 0, "grain_scan", .1f);
    liveBlock(*p);
    check(p->macroInfo(9).conflict && p->liveModulation("m1_grain_scan") == before,
          "new duplicate absolute macro silently overrode the earlier bank");
}
void checkMacroIdentityEpoch() {
    auto p = std::make_unique<ModularProcessor>();
    p->setModuleType(0, Module::Filter);
    p->setModuleType(1, Module::Control1);
    check(p->linkControlSuite(1, 0), "Suite cannot link to a filter");
    bindControlMacro(*p, 8, 0, "cutoff", .6f);
    p->prepareToPlay(48000, 128);
    p->swapRackSlots(0, 4);
    liveBlock(*p);
    check(!p->macroInfo(8).orphaned && p->controlSuiteTarget(1) == 0,
          "visual move detached stable controls");
    set(*p, "m1_type", float(Module::Saturation));
    set(*p, "m1_type", float(Module::Filter));
    liveBlock(*p);
    check(p->macroInfo(8).orphaned && !std::isfinite(p->liveModulation("m1_cutoff")),
          "automated away-and-back silently retargeted a macro");
    check(p->controlSuiteTarget(1) < 0, "automated same-type replacement retained old Suite identity");
    p->relinkMacro(8);
    check(!p->macroInfo(8).orphaned, "explicit macro relink failed");
}
void checkModuleComparisons() {
    auto p = std::make_unique<ModularProcessor>();
    p->setModuleType(0, Module::Filter);
    set(*p, "m1_cutoff", 700);
    check(p->selectModuleVersion(0, 1), "module B selection failed");
    set(*p, "m1_cutoff", 3500);
    check(p->selectModuleVersion(0, 0) && get(*p, "m1_cutoff") == 700, "A values were overwritten by B");
    p->swapRackSlots(0, 5);
    check(p->selectModuleVersion(0, 1) && get(*p, "m1_cutoff") == 3500,
          "comparison followed visual slot instead of instance");
    auto tree = bounceProject(*p);
    auto q = std::make_unique<ModularProcessor>();
    juce::MemoryBlock data;
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), data);
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(q->moduleVersion(0) == 1 && q->selectModuleVersion(0, 0)
              && get(*q, "m1_cutoff") == 700, "A/B memories not restored");
    check(q->copyModuleVersion(0, 0, 1) && q->selectModuleVersion(0, 1)
              && get(*q, "m1_cutoff") == 700, "copy A to B failed");
    q->setModuleType(0, Module::Empty);
    q->setModuleType(0, Module::Filter);
    set(*q, "m1_cutoff", 2200);
    check(q->selectModuleVersion(0, 1) && get(*q, "m1_cutoff") == 2200,
          "comparison was reused for a replacement instance");
}
void checkBanksStateAndLegacy() {
    auto p = std::make_unique<ModularProcessor>();
    p->setModuleType(0, Module::Granular);
    bindControlMacro(*p, 31, 0, "grain_scan", .2f);
    p->setMacroBank(3);
    p->setMacroBankName(3, "Longue evolution");
    auto macro = p->macroInfo(31).settings;
    macro.drawing.value[4] = .81f;
    macro.mode = 2;
    macro.cc = 74;
    p->setMacro(31, macro);
    auto tree = bounceProject(*p);
    auto q = std::make_unique<ModularProcessor>();
    juce::MemoryBlock data;
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), data);
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(q->macroBank() == 3 && q->macroBankName(3) == "Longue evolution"
              && q->macroInfo(31).settings.cc == 74 && q->macroInfo(31).settings.drawing.value[4] > .8f,
          "fourth bank lost its configuration, curve or MIDI mapping");
    tree.getChildWithName("PERFORMANCE").removeChild(
        tree.getChildWithName("PERFORMANCE").getChildWithName("MACRO_BANKS"), nullptr);
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), data);
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(q->macroBank() == 0 && q->macroInfo(31).settings.module == -1,
          "legacy state acquired a new active bank");
}
void checkBankWidgetsAndPickup() {
    auto p = std::make_unique<ModularProcessor>();
    p->setModuleType(0, Module::Granular);
    bindControlMacro(*p, 8, 0, "grain_scan", .7f);
    auto macro = p->macroInfo(8).settings;
    macro.cc = 74;
    p->setMacro(8, macro);
    p->prepareToPlay(48000, 128);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    auto* bank = dynamic_cast<juce::ComboBox*>(findAny(*editor, "macro_bank_select"));
    check(bank, "bank selector missing");
    bank->setSelectedId(2, juce::sendNotificationSync);
    check(findControl(*editor, "macro9") && !findControl(*editor, "macro1"), "bank knobs not rebound");
    juce::AudioBuffer<float> audio(2, 128);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::controllerEvent(1, 74, 10), 0);
    p->processBlock(audio, midi);
    check(std::abs(p->macroInfo(8).output - .7f) < .001, "bank MIDI pickup jumped immediately");
    midi.addEvent(juce::MidiMessage::controllerEvent(1, 74, 100), 0);
    p->processBlock(audio, midi);
    check(p->macroInfo(8).output > .78f, "MIDI pickup did not catch value crossing");
    auto* draw = dynamic_cast<juce::Button*>(findAny(*editor, "macro_draw_8"));
    check(draw, "new bank drawing button absent");
    draw->onClick();
    auto* grid = dynamic_cast<DrawGrid*>(findAny(*editor, "macro_draw_grid"));
    check(grid && grid->macro == 8, "new bank drawing edited a historical macro");
}
void checkCompareRecipeAndBounce() {
    auto p = std::make_unique<ModularProcessor>();
    p->setModuleType(0, Module::Filter);
    set(*p, "m1_cutoff", 500);
    p->selectModuleVersion(0, 1);
    set(*p, "m1_cutoff", 4000);
    auto file = ModularProcessor::ankSFolder("Tests").getChildFile("comparison.anksrecipe");
    check(p->saveRecipe(file, true, 0) && p->loadRecipe(file, true, 3), "comparison module copy failed");
    check(p->moduleVersion(3) == 1 && p->selectModuleVersion(3, 0)
              && get(*p, "m4_cutoff") == 500, "copied comparison lost independent memories");
    p->chooseOscillatorSource();
    bindControlMacro(*p, 24, 0, "cutoff", .5f);
    p->prepareToPlay(48000, 128);
    set(*p, "line_bpm", 240);
    check(p->startBounce(1).isEmpty(), "four-bank bounce arm failed");
    runEditableBounce(*p);
    p->clearMacro(24);
    p->setModuleType(0, Module::Empty);
    check(p->resumeBounce(0).isEmpty() && p->moduleVersion(0) == 1
              && p->macroInfo(24).settings.module == 0, "bounce lost bank routing or comparison choice");
}
void checkAllSuiteCatalogs();
void checkLot4LiveB();
void checkBadControlState();
void checkLot4Controls() {
    checkFourBankAudio();
    checkAllSuiteCatalogs();
    checkLot4LiveB();
    checkBadControlState();
    checkMacroIdentityEpoch();
    checkModuleComparisons();
    checkBanksStateAndLegacy();
    checkBankWidgetsAndPickup();
    checkCompareRecipeAndBounce();
}

void checkAllSuiteCatalogs() {
    auto p = std::make_unique<ModularProcessor>();
    p->setModuleType(1, Module::Control1);
    for (int type = Module::Resonator; type <= Module::Last; ++type) {
        if (anks::isControl(type))
            continue;
        p->setModuleType(0, type);
        RackSlot target(*p, 0);
        target.setSize(532, 156);
        check(p->linkControlSuite(1, 0), "Suite rejected an audio module family");
        for (int page = 0; page < 10; ++page) {
            p->setControlSuitePage(1, page);
            for (const auto& field : p->controlSuiteFields(1))
                check(p->state.getParameter(field.first) && !findAny(target, field.first),
                      "Suite contains a missing parameter or duplicates its primary surface");
        }
    }
}
void checkLot4LiveB() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->enableLiveB(true);
    auto& b = p->liveRackB();
    b.setModuleType(0, Module::Filter);
    bindControlMacro(b, 31, 0, "eq1_freq", .3f);
    auto macro = b.macroInfo(31).settings;
    macro.cc = 71;
    macro.channel = 2;
    b.setMacro(31, macro);
    set(b, "m1_cutoff", 600);
    b.selectModuleVersion(0, 1);
    set(b, "m1_cutoff", 3600);
    b.setMacroBank(3);
    auto tree = bounceProject(*p);
    auto q = std::make_unique<ModularProcessor>();
    q->prepareToPlay(48000, 128);
    juce::MemoryBlock data;
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), data);
    q->setStateInformation(data.getData(), int(data.getSize()));
    auto& restored = q->liveRackB();
    check(restored.macroInfo(31).settings.cc == 71 && restored.macroInfo(31).settings.channel == 2
              && restored.macroBank() == 3 && restored.moduleVersion(0) == 1,
          "Live B lost bank mapping or module comparison during project restore");
    check(restored.selectModuleVersion(0, 0) && get(restored, "m1_cutoff") == 600,
          "Live B comparison values not preserved");
    check(get(*q, "macro32") == 0 && get(*q, "live_b_macro32") > .29f,
          "Live B bank value leaked into A");
}
int previewControls4(const juce::File& destination) {
    juce::ScopedJuceInitialiser_GUI gui;
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    p->setModuleType(0, Module::Filter);
    p->setModuleType(1, Module::Control1);
    p->setModuleType(2, Module::Granular);
    set(*p, "m1_filter_mode", 4);
    p->linkControlSuite(1, 0);
    p->selectModuleVersion(0, 1);
    bindControlMacro(*p, 31, 0, "eq1_freq", .4f);
    p->setMacroBank(3);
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

void checkBadControlState() {
    auto p = std::make_unique<ModularProcessor>();
    p->setModuleType(0, Module::Filter);
    p->selectModuleVersion(0, 1);
    bindControlMacro(*p, 31, 0, "cutoff", .6f);
    auto tree = bounceProject(*p);
    tree.getChildWithName("PERFORMANCE").getChildWithName("MACRO_BANKS")
        .getChild(0).setProperty("index", 999, nullptr);
    set(*p, "m1_cutoff", 2100);
    juce::MemoryBlock data;
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), data);
    p->setStateInformation(data.getData(), int(data.getSize()));
    check(get(*p, "m1_cutoff") == 2100, "bad bank index partially replaced current state");
    tree = bounceProject(*p);
    tree.getChildWithName("MODULE_AB").getChild(0).getChild(0).getChild(0)
        .setProperty("field", "type", nullptr);
    set(*p, "m1_cutoff", 2500);
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), data);
    p->setStateInformation(data.getData(), int(data.getSize()));
    check(get(*p, "m1_cutoff") == 2500 && p->moduleType(0) == Module::Filter,
          "comparison could replace a module identity or partially commit bad state");
}
