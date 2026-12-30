#pragma once
bool applyVariantTree(ModularProcessor& p, const juce::ValueTree& tree) {
    const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getNonexistentChildFile("modular-variant", ".modular");
    juce::MemoryBlock data;
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), data);
    const bool loaded = file.replaceWithData(data.getData(), data.getSize()) && p.loadPreset(file);
    file.deleteFile();
    return loaded;
}
void checkVariantIsolation() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    prepareFactoryAccompaniment(*p);
    p->setModuleType(0, Module::Filter);
    set(*p, "m1_cutoff", 900);
    bindControlMacro(*p, 31, 0, "cutoff", .4f);
    const auto originalWave = bounceProject(*p).getProperty("audioBase64");
    p->renameVariant("Original");
    check(p->duplicateVariant().isEmpty() && p->currentVariant() == 1, "variant copy failed");
    set(*p, "m1_cutoff", 2400);
    check(loadTestSample(*p, 2).isEmpty(), "variant source edit failed");
    auto line = p->sequencePattern();
    line.steps[3] = {true, 5, 76};
    p->setSequencePattern(line);
    set(*p, "loop1_level", -9);
    set(*p, "master_lim_ceiling", -3);
    p->setLoopBeats(0, 4);
    check(p->selectVariant(0).isEmpty(), "original recall failed");
    check(get(*p, "m1_cutoff") == 900 && p->loopBeats(0) == 8
              && p->sequencePattern().steps[3].transpose != 5, "copy changed original construction");
    check(get(*p, "loop1_level") == -9 && get(*p, "master_lim_ceiling") == -3,
          "variant recall changed shared console");
    check(bounceProject(*p).getProperty("audioBase64") == originalWave,
          "copy replaced original source WAV");
    check(!p->macroInfo(31).orphaned, "variant recall lost module target identity");
    check(p->selectVariant(1).isEmpty() && get(*p, "m1_cutoff") == 2400
              && p->sequencePattern().steps[3].transpose == 5 && p->loopBeats(0) == 4,
          "return to copy lost edits");
    auto state = bounceProject(*p);
    auto q = std::make_unique<ModularProcessor>();
    check(applyVariantTree(*q, state) && q->currentVariant() == 1, "variant project did not reopen");
    check(q->selectVariant(0).isEmpty() && get(*q, "m1_cutoff") == 900
              && q->variantName(0) == "Original", "original lost after reopening project");
}
void checkVariantProtection() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    check(p->duplicateVariant().isEmpty(), "variant protection copy failed");
    set(*p, "line_play", 1);
    check(p->selectVariant(0).isNotEmpty() && p->duplicateVariant().isNotEmpty()
              && p->currentVariant() == 1, "running sequence allowed a destructive recall");
    set(*p, "line_play", 0);
    RackPlayHead head;
    p->setPlayHead(&head);
    head.set(0, true);
    check(p->selectVariant(0).isNotEmpty(), "playing host allowed a variant recall");
    p->setPlayHead(nullptr);
    auto state = bounceProject(*p);
    state.getChildWithName("VARIANTS").setProperty("active", 999, nullptr);
    set(*p, "output", -7);
    check(!applyVariantTree(*p, state) && get(*p, "output") == -7 && p->currentVariant() == 1,
          "invalid variant bank altered current state");
    check(p->startBounce(1).isEmpty(), "variant protection bounce fixture");
    check(p->selectVariant(0).isNotEmpty() && p->duplicateVariant().isNotEmpty(),
          "bounce in progress allowed a variant change");
    p->cancelBounce();
    state = bounceProject(*p);
    state.removeChild(state.getChildWithName("VARIANTS"), nullptr);
    check(applyVariantTree(*p, state) && p->currentVariant() == 0 && !p->hasVariant(1),
          "legacy project retained unrelated variants");
}
void checkVariantBounce() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    set(*p, "rack_on", 0);
    set(*p, "line_bpm", 240);
    check(p->startBounce(1).isEmpty(), "original variant bounce failed");
    runEditableBounce(*p);
    const auto original = bounceLane(*p, 0).getProperty("audio").toString();
    check(p->duplicateVariant().isEmpty(), "bounce variant copy failed");
    check(p->resumeBounce(0).isEmpty(), "copy bounce construction recall failed");
    set(*p, "output", -12);
    check(p->rebounce(0).isEmpty(), "copy rebounce failed");
    runEditableBounce(*p);
    const auto changed = bounceLane(*p, 0).getProperty("audio").toString();
    check(changed != original, "rebounce fixture did not change audio");
    check(p->selectVariant(0).isEmpty() && bounceLane(*p, 0).getProperty("audio") == original,
          "rebounce overwrote original variant audio");
    check(p->hasBounceState(0), "original construction lost after copy rebounce");
    auto state = bounceProject(*p);
    auto q = std::make_unique<ModularProcessor>();
    check(applyVariantTree(*q, state) && q->selectVariant(1).isEmpty()
              && bounceLane(*q, 0).getProperty("audio") == changed,
          "rebounced variant did not survive project reopen");
}
void checkVariantLiveB() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->enableLiveB(true);
    auto& b = p->liveRackB();
    b.setModuleType(0, Module::Filter);
    set(b, "m1_cutoff", 800);
    check(p->duplicateVariant().isEmpty(), "Live B variant copy failed");
    set(b, "m1_cutoff", 2700);
    check(p->selectVariant(0).isEmpty() && get(p->liveRackB(), "m1_cutoff") == 800,
          "copy changed original Live B");
    check(p->selectVariant(1).isEmpty() && get(p->liveRackB(), "m1_cutoff") == 2700,
          "Live B variant edits lost");
}
void checkVariantInstrument() {
    auto p = std::make_unique<ModularProcessor>();
    check(p->duplicateVariant().isEmpty(), "instrument variant copy failed");
    const auto file = ModularProcessor::ankSRoot().getChildFile("variant-instrument.anksres");
    check(p->saveInstrumentPreset(file), "variant instrument export failed");
    juce::MemoryBlock data;
    check(file.loadFileAsData(data), "variant instrument file missing");
    auto xml = juce::AudioProcessor::getXmlFromBinary(data.getData(), int(data.getSize()));
    check(xml && !juce::ValueTree::fromXml(*xml).getChildWithName("VARIANTS").isValid(),
          "instrument embedded unrelated project variants");
    check(p->loadInstrumentPreset(file) && p->currentVariant() == 1 && p->hasVariant(0),
          "instrument recall discarded project variants");
    file.deleteFile();
}
void checkVariants() {
    checkVariantIsolation();
    checkVariantProtection();
    checkVariantBounce();
    checkVariantLiveB();
    checkVariantInstrument();
}

int previewVariants(const juce::File& destination) {
    juce::ScopedJuceInitialiser_GUI gui;
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    p->setModuleType(0, Module::Filter);
    p->renameVariant("Original");
    if (p->duplicateVariant().isNotEmpty())
        return 1;
    p->renameVariant("Texture alternative");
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
