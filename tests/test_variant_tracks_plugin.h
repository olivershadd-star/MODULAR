#pragma once
juce::MemoryBlock variantTrackAudio(int index) {
    auto sample = std::make_unique<ModularProcessor>();
    check(loadTestSample(*sample, index).isEmpty(), "track audio fixture failed");
    juce::MemoryBlock bytes;
    check(bytes.fromBase64Encoding(bounceProject(*sample).getProperty("audioBase64").toString()),
          "track fixture bytes missing");
    return bytes;
}
std::unique_ptr<ModularProcessor> variantTrackFixture() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    set(*p, "rack_on", 0);
    set(*p, "line_bpm", 240);
    check(p->startBounce(1).isEmpty(), "track source bounce failed");
    runEditableBounce(*p);
    p->enableKinetakt();
    auto& source = p->sequenceEditor().modularProject();
    source.sequence = 2;
    auto& pattern = source.patterns[2];
    pattern.tracks[0].steps[0].trig = true;
    pattern.tracks[0].steps[0].note = 53;
    pattern.tracks[0].steps[0].micro = 3;
    pattern.scenes[0].count = 1;
    pattern.scenes[0].locks[0] = {0, lab::TrigPitch, 700};
    source.edits[0].start = .1;
    source.edits[0].end = .9;
    p->sequenceEditor().modularPublish();
    set(*p, "loop1_sequence_mode", 2);
    set(*p, "loop1_post_enabled", 1);
    set(*p, "loop1_post_cutoff", 1100);
    check(p->duplicateVariant().isEmpty(), "track destination variation failed");
    check(p->loadLoopBytes(0, variantTrackAudio(3), "destination.wav").isEmpty(), "track fixture load");
    check(p->loadLoopBytes(1, variantTrackAudio(4), "other.wav").isEmpty(), "other track fixture load");
    set(*p, "loop1_post_cutoff", 6400);
    set(*p, "loop1_level", -9);
    set(*p, "master_lim_ceiling", -2);
    return p;
}
void checkVariantTrackCopy() {
    auto p = variantTrackFixture();
    auto& project = p->sequenceEditor().modularProject();
    project.sequence = 5;
    project.patterns[5].tracks[0].steps[0].note = 90;
    project.patterns[5].tracks[1].steps[0].note = 44;
    project.patterns[5].tracks[15].steps[0].note = 57;
    project.patterns[5].scenes[0].count = 1;
    project.patterns[5].scenes[0].locks[0] = {1, lab::TrigPan, 400};
    p->sequenceEditor().modularPublish();
    p->setModuleType(0, Module::Filter);
    set(*p, "m1_cutoff", 3100);
    p->enableLiveB(true);
    auto* b = &p->liveRackB();
    set(*b, "output", -7);
    const auto other = bounceLane(*p, 1).getProperty("audio");
    check(p->variantTracks(0).size() == 1 && p->variantTracks(1).empty(), "wrong copy source list");
    check(p->copyVariantTrack(0, 0).isEmpty(), "single track copy failed");
    check(p->currentVariant() == 1 && p->hasBounceState(0) && p->loopLabel(0) != "destination.wav",
          "copied track lost audio or construction");
    check(project.patterns[5].tracks[0].steps[0].note == 53
              && project.patterns[5].tracks[0].steps[0].micro == 3 && project.edits[0].start == .1,
          "copied track lost sequence or region");
    check(project.patterns[5].tracks[1].steps[0].note == 44
              && project.patterns[5].tracks[15].steps[0].note == 57 && project.sequence == 5,
          "track copy replaced other sequences or global selection");
    check(project.patterns[5].scenes[0].count == 2
              && project.patterns[5].scenes[0].locks[0].track == 1, "track copy changed other scene locks");
    check(get(*p, "loop1_level") == -9 && get(*p, "master_lim_ceiling") == -2
              && get(*p, "loop1_post_cutoff") == 1100, "console or track insert not preserved correctly");
    check(get(*p, "m1_cutoff") == 3100 && &p->liveRackB() == b && get(*b, "output") == -7,
          "copy replaced a live synthesis rack");
    check(bounceLane(*p, 1).getProperty("audio") == other && p->loopLabel(1) == "other.wav",
          "copy replaced another audio track");
}
void checkCopiedAudioIsAudible(const juce::String& encoded) {
    juce::MemoryBlock bytes;
    std::unique_ptr<anks::Sample> sample;
    check(bytes.fromBase64Encoding(encoded)
              && anks::decodeSample(bytes, sample, 60, 32 * 1024 * 1024).isEmpty(),
          "copied bounce audio cannot be decoded");
    double peak = 0;
    const auto measure = [&](const auto& channel) {
        for (double value : channel)
            peak = std::max(peak, std::abs(value));
    };
    measure(sample->mono);
    measure(sample->left);
    measure(sample->right);
    check(peak > .0001, "copied construction rebounced silence");
}
void checkCopiedTrackRebounce() {
    auto p = variantTrackFixture();
    check(p->copyVariantTrack(0, 0).isEmpty(), "rebounce track copy failed");
    const auto original = bounceLane(*p, 0).getProperty("audio").toString();
    check(p->resumeBounce(0).isEmpty(), "copied construction could not resume");
    set(*p, "output", -18);
    check(p->copyVariantTrack(0, 0).isNotEmpty(), "copy replaced an open construction");
    check(p->rebounce(0).isEmpty(), "copied construction could not rebounce");
    runEditableBounce(*p);
    const auto changed = bounceLane(*p, 0).getProperty("audio").toString();
    check(changed != original, "copied rebounce did not change audio");
    checkCopiedAudioIsAudible(changed);
    const auto state = bounceProject(*p);
    auto q = std::make_unique<ModularProcessor>();
    check(applyVariantTree(*q, state) && q->selectVariant(0).isEmpty(), "copied project did not reopen");
    check(bounceLane(*q, 0).getProperty("audio") == original && q->hasBounceState(0),
          "copied rebounce damaged source variation");
    check(q->selectVariant(1).isEmpty() && bounceLane(*q, 0).getProperty("audio") == changed
              && q->loopLabel(1) == "other.wav", "copied result or other track lost on reopen");
}
void checkVariantTrackGuards() {
    auto p = variantTrackFixture();
    const auto before = bounceLane(*p, 0).getProperty("audio");
    check(p->copyVariantTrack(16, 0).isNotEmpty() && p->copyVariantTrack(0, 15).isNotEmpty()
              && p->copyVariantTrack(1, 0).isNotEmpty(), "invalid track copy accepted");
    set(*p, "line_play", 1);
    check(p->copyVariantTrack(0, 0).isNotEmpty(), "copy during playback accepted");
    set(*p, "line_play", 0);
    check(p->startBounce(1).isEmpty(), "copy guard bounce fixture failed");
    check(p->copyVariantTrack(0, 0).isNotEmpty(), "copy during bounce accepted");
    p->cancelBounce();
    auto& project = p->sequenceEditor().modularProject();
    project.enabled = false;
    p->sequenceEditor().modularPublish();
    check(p->copyVariantTrack(0, 0).isNotEmpty() && !project.enabled, "copy changed sequencing mode");
    project.enabled = true;
    auto& scene = project.patterns[size_t(project.sequence)].scenes[0];
    scene.count = lab::TrigSceneLocks;
    for (int i = 0; i < lab::TrigSceneLocks; ++i)
        scene.locks[size_t(i)] = {uint8_t(1 + i / lab::TrigParamCount),
                                 uint8_t(i % lab::TrigParamCount), 100};
    p->sequenceEditor().modularPublish();
    check(p->copyVariantTrack(0, 0).isNotEmpty(), "scene overflow accepted during track copy");
    check(bounceLane(*p, 0).getProperty("audio") == before, "rejected copy changed destination audio");
}
juce::ValueTree savedVariantRoot(const juce::ValueTree& tree, int index) {
    for (auto entry : tree.getChildWithName("VARIANTS"))
        if (entry.hasType("VARIANT") && int(entry.getProperty("index", -1)) == index)
            return entry.getChild(0);
    return {};
}
void checkVariantTrackMalformed() {
    auto p = variantTrackFixture();
    auto state = bounceProject(*p);
    auto source = savedVariantRoot(state, 0);
    source.getChildWithProperty("id", "loop1_post_cutoff").setProperty("value", 999999, nullptr);
    check(applyVariantTree(*p, state), "malformed inactive fixture could not load");
    const auto before = bounceLane(*p, 0).getProperty("audio");
    check(p->copyVariantTrack(0, 0).isNotEmpty()
              && bounceLane(*p, 0).getProperty("audio") == before, "bad insert partially copied audio");
    state = bounceProject(*p);
    source = savedVariantRoot(state, 0);
    source.getChildWithProperty("id", "loop1_post_cutoff").setProperty("value", 1100, nullptr);
    const auto perf = source.getChildWithName("PERFORMANCE");
    juce::ValueTree audio;
    for (auto node : perf)
        if (node.hasType("LOOP")) {
            audio = node;
            break;
        }
    const int reference = int(audio.getProperty("audioRef", -1));
    for (auto resource : state.getChildWithName("VARIANTS").getChildWithName("RESOURCES"))
        if (int(resource.getProperty("index", -2)) == reference)
            resource.setProperty("data", "YmFk", nullptr);
    check(applyVariantTree(*p, state), "malformed audio fixture could not load");
    check(p->copyVariantTrack(0, 0).isNotEmpty()
              && bounceLane(*p, 0).getProperty("audio") == before, "bad audio partially replaced a track");
}
void checkFreeVariantTrack() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    prepareFactoryAccompaniment(*p);
    set(*p, "loop1_sequence_mode", 2);
    check(p->duplicateVariant().isEmpty(), "free track variation fixture failed");
    p->enableKinetakt();
    auto& project = p->sequenceEditor().modularProject();
    const auto note = project.patterns[0].tracks[15].steps[0].note;
    check(p->copyVariantTrack(0, 0).isEmpty(), "free loop could not enter sequenced variant");
    check(project.enabled && project.patterns[0].tracks[15].steps[0].note == note
              && get(*p, "loop1_sequence_mode") == 1, "free copy changed synth sequencing or playback");
    check(p->loopHasAudio(0) && !p->hasBounceState(0), "free audio lost or invented a construction");
}
void checkVariantTrackCopies() {
    checkVariantTrackCopy();
    checkCopiedTrackRebounce();
    checkVariantTrackGuards();
    checkVariantTrackMalformed();
    checkFreeVariantTrack();
}
