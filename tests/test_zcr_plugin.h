#pragma once
void checkZcrScreens(ModularProcessor& p) {
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    auto* a = dynamic_cast<modular_screens::FilesCase*>(findAny(*editor, "files_case"));
    auto* b = dynamic_cast<modular_screens::EngineCase*>(findAny(*editor, "engine_case"));
    check(a && b, "ZCR source screens missing");
    a->screen.showPage(6);
    check(get(p, "zcr_source") == 1 && a->screen.ownPage().tab == "ZCR", "ZCR source menu inactive");
    check(a->screen.ownPage().lent.size() == 200 && b->screen.visibleRows().size() == 200,
          "ZCR browser is missing presets");
    b->screen.visibleRows()[199].press();
    check(get(p, "zcr_preset") == 199, "last ZCR preset cannot be selected");
    a->screen.showPage(5);
    check(get(p, "zcr_source") == 0 && get(p, "source_mode") == 1, "oscillators did not replace ZCR");
    a->screen.showPage(6);
    p.chooseWaveSource(true);
    check(get(p, "zcr_source") == 0 && get(p, "source_mode") == 0, "WAV did not replace ZCR");
}
void checkZcrState(ModularProcessor& p) {
    p.chooseZcrSource();
    set(p, "zcr_preset", 199);
    juce::MemoryBlock bytes;
    p.getStateInformation(bytes);
    auto q = std::make_unique<ModularProcessor>();
    q->setStateInformation(bytes.getData(), int(bytes.getSize()));
    check(get(*q, "zcr_source") == 1 && get(*q, "zcr_preset") == 199, "ZCR project state lost");
    auto xml = juce::AudioProcessor::getXmlFromBinary(bytes.getData(), int(bytes.getSize()));
    auto tree = juce::ValueTree::fromXml(*xml);
    for (auto id : {"zcr_source", "zcr_preset"})
        tree.removeChild(tree.getChildWithProperty("id", id), nullptr);
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), bytes);
    q->setStateInformation(bytes.getData(), int(bytes.getSize()));
    check(get(*q, "zcr_source") == 0 && get(*q, "zcr_preset") == 0, "legacy project enabled ZCR");
}
void checkZcrExclusiveAudio() {
    auto a = std::make_unique<ModularProcessor>();
    auto b = std::make_unique<ModularProcessor>();
    check(loadTestSample(*a).isEmpty(), "ZCR / WAV fixture load");
    for (auto* p : {a.get(), b.get()}) {
        p->chooseZcrSource();
        set(*p, "rack_on", 1);
        set(*p, "output", -18);
        set(*p, "zcr_preset", 50);
        for (int i = 0; i < ModularProcessor::slotCount; ++i)
            p->setModuleType(i, anks::Module::Empty);
        check(p->moduleHasInput(0), "rack cannot receive ZCR without a WAV");
        p->prepareToPlay(48000, 128);
    }
    set(*a, "oa_level", 0);
    set(*b, "oa_level", -60);
    set(*a, "osc_morph", 1);
    set(*b, "osc_morph", 0);
    juce::AudioBuffer<float> x(2, 128), y(2, 128);
    juce::MidiBuffer mx, my;
    double energy = 0, difference = 0;
    for (int n = 0; n < 300; ++n) {
        mx.clear();
        my.clear();
        if (n == 0) {
            mx.addEvent(juce::MidiMessage::noteOn(1, 60, .7f), 0);
            my.addEvent(juce::MidiMessage::noteOn(1, 60, .7f), 0);
        }
        a->processBlock(x, mx);
        b->processBlock(y, my);
        for (int i = 0; i < 128; ++i) {
            energy += std::abs(x.getSample(0, i));
            difference += std::abs(x.getSample(0, i) - y.getSample(0, i));
        }
    }
    check(energy > .01 && difference < 1e-5, "ZCR mixed WAV or oscillator audio into its output");
}
void checkZcrIntegration() {
    checkZcrExclusiveAudio();
    auto p = std::make_unique<ModularProcessor>();
    checkZcrScreens(*p);
    checkZcrState(*p);
}
