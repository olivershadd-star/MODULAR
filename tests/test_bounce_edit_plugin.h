#pragma once
juce::ValueTree bounceProject(ModularProcessor& p) {
    juce::MemoryBlock data;
    p.getStateInformation(data);
    auto xml = juce::AudioProcessor::getXmlFromBinary(data.getData(), int(data.getSize()));
    return juce::ValueTree::fromXml(*xml);
}
juce::ValueTree bounceLane(ModularProcessor& p, int index) {
    auto performance = bounceProject(p).getChildWithName("PERFORMANCE");
    for (int i = 0, lane = 0; i < performance.getNumChildren(); ++i)
        if (auto t = performance.getChild(i); t.hasType("LOOP") && lane++ == index)
            return t;
    return {};
}
void runEditableBounce(ModularProcessor& p) {
    set(p, "line_play", 1);
    juce::AudioBuffer<float> audio(2, 128);
    juce::MidiBuffer midi;
    for (int n = 0; n < 800; ++n)
        p.processBlock(audio, midi);
    p.serviceBounce();
    check(!p.bounceBusy(), "editable bounce never completed");
    set(p, "line_play", 0);
}
void checkNoRecursiveAccompaniment(const juce::ValueTree& tree) {
    check(!tree.hasType("LOOP") && !tree.hasType("BOUNCE_STATE"),
          "construction recursively saved accompaniment or other bounces");
    for (const auto& child : tree)
        checkNoRecursiveAccompaniment(child);
}
void checkConstructionMacros(const juce::ValueTree& construction) {
    const auto performance = construction.getChildWithName("PERFORMANCE");
    check(performance.getNumChildren() == 9, "construction macro envelope lost its frozen format");
    for (int i = 0; i < 8; ++i)
        check(performance.getChild(i).hasType("MACRO"), "historical macro envelope changed");
    const auto banks = performance.getChild(8);
    check(banks.hasType("MACRO_BANKS") && int(banks.getProperty("version", 0)) == 1
              && banks.getNumChildren() == 24, "construction did not retain the other three banks");
    for (const auto& child : banks)
        check(child.hasType("MACRO"), "unexpected resource inside macro banks");
    checkNoRecursiveAccompaniment(performance);
}
void checkBounceRecall() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    set(*p, "line_bpm", 240);
    check(loadTestSample(*p).isEmpty(), "editable WAV fixture");
    p->setModuleType(8, anks::Module::Filter);
    set(*p, "m9_cutoff", 1379);
    p->swapRackSlots(8, 1);
    auto order = p->rackChain();
    auto m = p->macroInfo(0).settings;
    m.module = 8;
    m.mode = 1;
    m.hz = .37;
    p->setMacro(0, m);
    auto line = p->sequencePattern();
    line.steps[3] = {true, 5, 73};
    p->setSequencePattern(line);
    check(p->startBounce(1).isEmpty(), "arm editable bounce");
    runEditableBounce(*p);
    check(p->hasBounceState(0), "bounce lacks construction");
    auto construction = bounceLane(*p, 0).getChildWithName("BOUNCE_STATE").getChild(0);
    checkConstructionMacros(construction);
    p->clearSample();
    p->setModuleType(8, anks::Module::Empty);
    set(*p, "loop1_level", -9);
    set(*p, "master_lim_ceiling", -3);
    check(p->resumeBounce(0).isEmpty(), "cannot recall bounce");
    check(p->hasWave() && p->moduleType(8) == anks::Module::Filter && p->rackChain() == order,
          "recall lost embedded source or rack order");
    check(get(*p, "m9_cutoff") == 1379 && p->sequencePattern().steps[3].transpose == 5,
          "recall lost controls or notes");
    check(std::abs(p->macroInfo(0).settings.hz - .37) < .001 && get(*p, "loop1_level") == -9
              && get(*p, "master_lim_ceiling") == -3,
          "recall lost modulation or changed mix");
    check(p->editingBounceTrack() == 0 && get(*p, "synth_mute") == 0,
          "recall did not audition construction");
}
void checkFailedReplacement(ModularProcessor& p, const juce::ValueTree& old) {
    check(p.rebounce(0).isEmpty(), "failure fixture rebounce");
    set(p, "line_play", 1);
    juce::AudioBuffer<float> audio(2, 128);
    juce::MidiBuffer midi;
    p.processBlock(audio, midi);
    set(p, "line_bpm", 239);
    p.processBlock(audio, midi);
    p.serviceBounce();
    check(!p.bounceBusy() && bounceLane(p, 0).isEquivalentTo(old),
          "failed replacement destroyed old audio or construction");
    set(p, "line_bpm", 240);
    set(p, "line_play", 0);
}
void checkBounceReplacement() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    set(*p, "line_bpm", 240);
    check(p->startBounce(1).isEmpty(), "replacement fixture");
    runEditableBounce(*p);
    const auto old = bounceLane(*p, 0).createCopy();
    check(p->resumeBounce(0).isEmpty(), "replacement recall");
    set(*p, "output", -19);
    check(p->rebounce(0).isEmpty(), "cannot rebounce occupied lane");
    p->cancelBounce();
    p->serviceBounce();
    check(bounceLane(*p, 0).isEquivalentTo(old), "cancel destroyed old audio or construction");
    checkFailedReplacement(*p, old);
    check(p->rebounce(0).isEmpty(), "cannot retry rebounce");
    runEditableBounce(*p);
    check(p->loopLabel(1) == "Vide" && p->hasBounceState(0), "rebounce used a different lane");
    check(get(*p, "synth_mute") == 1 && p->editingBounceTrack() == -1,
          "rebounce left live synth layered over the loop");
    check(p->resumeBounce(0).isEmpty() && get(*p, "output") == -19,
          "replacement did not update construction");
    p->finishBounceEdit();
    check(p->editingBounceTrack() == -1 && get(*p, "synth_mute") == 1,
          "return to audio did not restore old loop monitoring");
    juce::MemoryBlock data;
    p->getStateInformation(data);
    auto q = std::make_unique<ModularProcessor>();
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(q->hasBounceState(0) && q->resumeBounce(0).isEmpty() && get(*q, "output") == -19,
          "construction lost after project reload");
    q->finishBounceEdit();
    q->removeLoop(0);
    check(!q->hasBounceState(0) && q->resumeBounce(0).isNotEmpty(), "deleted loop retained state");
}
void checkBounceKinetakt() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseZcrSource();
    set(*p, "zcr_preset", 199);
    set(*p, "line_bpm", 240);
    p->enableKinetakt();
    auto& project = p->sequenceEditor().modularProject();
    project.patterns[0].tracks[15].steps[29].trig = true;
    project.patterns[0].tracks[15].steps[29].micro = -7;
    project.patterns[0].tracks[15].length = 64;
    p->sequenceEditor().modularPublish();
    check(p->startBounce(1).isEmpty(), "Kinetakt bounce arm");
    runEditableBounce(*p);
    project.patterns[0].tracks[15].steps[29].micro = 0;
    project.patterns[0].tracks[2].steps[11].trig = true;
    project.patterns[0].tracks[2].steps[11].note = 74;
    p->sequenceEditor().modularPublish();
    p->chooseOscillatorSource();
    set(*p, "line_bpm", 230);
    check(p->resumeBounce(0).isEmpty(), "Kinetakt bounce recall");
    check(get(*p, "zcr_source") == 1 && get(*p, "zcr_preset") == 199,
          "ZCR source or bank preset lost");
    check(project.patterns[0].tracks[15].steps[29].micro == -7,
          "recall lost full 64-step synth sequence");
    check(project.patterns[0].tracks[2].steps[11].note == 74 && get(*p, "line_bpm") == 230,
          "recall overwrote other sequence tracks or current tempo");
}
void checkEditableBounces() {
    checkBounceRecall();
    checkBounceReplacement();
    checkBounceKinetakt();
}
