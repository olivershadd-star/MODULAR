#pragma once
void waitArranger(ModularProcessor& p) {
    const auto limit = juce::Time::getMillisecondCounterHiRes() + 30000;
    while (p.arrangerStatus().preparing && juce::Time::getMillisecondCounterHiRes() < limit) {
        juce::Thread::sleep(5);
        p.serviceArrangerPreparation();
    }
    const auto s = p.arrangerStatus();
    check(!s.preparing && s.ready && s.error.isEmpty(), "arranger preparation failed or timed out");
}
std::unique_ptr<ModularProcessor> arrangerFixture() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    set(*p, "rack_on", 0);
    set(*p, "output", -18);
    set(*p, "line_bpm", 120);
    auto line = p->sequencePattern();
    for (auto& step : line.steps)
        step.on = false;
    line.steps[0] = {true, 0, 100};
    p->setSequencePattern(line);
    check(p->addArrangerBlock(0, 0).isEmpty(), "arranger render fixture");
    auto block = p->arrangerDocument().blocks[0];
    block.steps = 4;
    check(p->editArrangerBlock(0, block).isEmpty(), "arranger fixture length");
    return p;
}
double renderArrangerAudio(ModularProcessor& p, int blocks) {
    juce::AudioBuffer<float> audio(2, 128);
    juce::MidiBuffer midi;
    double energy = 0;
    for (int i = 0; i < blocks; ++i) {
        p.processBlock(audio, midi);
        energy += audio.getMagnitude(0, 128);
        check(std::isfinite(energy), "arranger produced non-finite audio");
    }
    return energy;
}
void checkArrangerRenderIsolation() {
    auto p = arrangerFixture();
    const auto source = bounceProject(*p);
    check(p->playArranger().isNotEmpty(), "unprepared montage played");
    check(p->prepareArranger().isEmpty(), "prepare rejected valid montage");
    waitArranger(*p);
    check(std::abs(p->arrangerStatus().duration - .5) < 1e-9, "render duration differs from grid");
    check(p->currentVariant() == 0 && get(*p, "line_play") == 0 && get(*p, "output") == -18,
          "offline preparation modified the source rack");
    check(bounceProject(*p).isEquivalentTo(source), "offline preparation changed saved project data");
    check(p->playArranger().isEmpty() && renderArrangerAudio(*p, 188) > .01,
          "prepared oscillator sequence is silent");
    check(!p->arrangerStatus().playing, "prepared playback overran exact end");
    check(p->playArranger(0, true).isEmpty(), "block loop rejected");
    renderArrangerAudio(*p, 200);
    check(p->arrangerStatus().playing && p->arrangerStatus().seconds < .5, "block loop escaped");
    p->stopArranger();
    renderArrangerAudio(*p, 4);
    check(!p->arrangerStatus().playing, "prepared loop ignored stop");
}
void checkArrangerRenderMaster() {
    auto p = arrangerFixture();
    set(*p, "mix_master_db", -60);
    check(p->prepareArranger().isEmpty(), "master fixture preparation");
    waitArranger(*p);
    check(p->playArranger().isEmpty() && renderArrangerAudio(*p, 188) < 1e-8,
          "prepared audition bypassed master mute");
    set(*p, "mix_master_db", 0);
    check(p->playArranger().isEmpty() && renderArrangerAudio(*p, 188) > .01,
          "master was baked into prepared audio or applied twice");
    set(*p, "output", -60);
    check(p->playArranger().isEmpty() && renderArrangerAudio(*p, 188) > .01,
          "frozen source unexpectedly followed live rack edits");
}
void checkArrangerRenderInvalidation() {
    auto p = arrangerFixture();
    check(p->prepareArranger().isEmpty(), "invalidation fixture preparation");
    waitArranger(*p);
    auto block = p->arrangerDocument().blocks[0];
    block.name = "Renamed";
    check(p->editArrangerBlock(0, block).isEmpty() && p->arrangerStatus().ready,
          "renaming needlessly invalidated prepared sound");
    block.steps = 5;
    check(p->editArrangerBlock(0, block).isEmpty() && !p->arrangerStatus().ready
              && p->playArranger().isNotEmpty(), "changed montage played stale audio");
    check(p->prepareArranger().isEmpty(), "second prepare failed");
    p->cancelArrangerPreparation();
    check(!p->arrangerStatus().preparing, "cancel left preparation active");
    set(*p, "line_play", 1);
    check(p->prepareArranger().isNotEmpty(), "preparation replaced a playing sequence");
    set(*p, "line_play", 0);
    check(p->prepareArranger().isEmpty(), "device invalidation fixture");
    p->prepareToPlay(44100, 128);
    p->serviceArrangerPreparation();
    check(!p->arrangerStatus().ready && p->playArranger().isNotEmpty(),
          "sample-rate change retained incompatible cached audio");
    p->cancelArrangerPreparation();
}
void checkArrangerRenderVariants() {
    auto p = arrangerFixture();
    check(p->duplicateVariant().isEmpty(), "render variant fixture");
    set(*p, "output", -27);
    check(p->addArrangerBlock(1, 0).isEmpty(), "second variant block");
    auto block = p->arrangerDocument().blocks[1];
    block.steps = 4;
    check(p->editArrangerBlock(1, block).isEmpty(), "second variant duration");
    check(p->prepareArranger().isEmpty(), "multivariant preparation");
    waitArranger(*p);
    check(std::abs(p->arrangerStatus().duration - 1.) < 1e-9, "multivariant duration");
    check(p->playArranger().isEmpty(), "complete multivariant playback");
    const auto a = renderArrangerAudio(*p, 188);
    const auto b = renderArrangerAudio(*p, 188);
    check(a > .01 && b > .01 && b < a * .8, "render ignored independent variant levels");
    check(p->playArranger(1, true).isEmpty() && renderArrangerAudio(*p, 200) > .01,
          "variant transition or selected-block audition silent");
    check(p->arrangerStatus().block == 1 && p->currentVariant() == 1 && get(*p, "output") == -27,
          "render changed variant focus or looped wrong block");
    p->stopArranger();
    renderArrangerAudio(*p, 4);
    auto q = std::make_unique<ModularProcessor>();
    check(applyVariantTree(*q, bounceProject(*p)) && !q->arrangerStatus().ready,
          "derived audio cache was serialized as project state");
}
void checkArrangerTransportPriority() {
    auto p = arrangerFixture();
    check(p->prepareArranger().isEmpty(), "transport fixture preparation");
    waitArranger(*p);
    RackPlayHead head;
    p->setPlayHead(&head);
    head.set(0, true);
    check(p->playArranger().isNotEmpty(), "arranger took over a playing host");
    head.set(0, false);
    check(p->playArranger(-1, true).isEmpty(), "host stopped audition refused");
    head.set(0, true);
    renderArrangerAudio(*p, 4);
    check(!p->arrangerStatus().playing, "arranger did not yield to host transport");
    head.set(0, false);
    check(p->prepareArranger().isEmpty(), "transport cancellation fixture");
    set(*p, "line_play", 1);
    renderArrangerAudio(*p, 1);
    check(!p->arrangerStatus().preparing, "preparation blocked the normal sequencer");
    set(*p, "line_play", 0);
    p->cancelArrangerPreparation();
    p->setPlayHead(nullptr);
}
void checkArrangerRender() {
    checkArrangerRenderIsolation();
    checkArrangerRenderMaster();
    checkArrangerRenderInvalidation();
    checkArrangerRenderVariants();
    checkArrangerTransportPriority();
}
