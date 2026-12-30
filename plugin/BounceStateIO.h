#pragma once
// Construction snapshots live with the audio lane. They contain no accompaniment,
// no other bounce snapshots and no live DSP instance. Message thread only.
bool ModularProcessor::hasBounceState(int id) const {
    if (id < 0 || id >= audioTrackCount)
        return false;
    const juce::ScopedLock lock(loopFileLock);
    return loopFiles[size_t(id)].sample && loopFiles[size_t(id)].construction.isValid();
}
bool ModularProcessor::validBounceConstruction(const juce::ValueTree& saved) {
    const auto patch = saved.getChildWithName("ANKS3");
    const int bars = int(saved.getProperty("bars", 0));
    const double tempo = double(saved.getProperty("tempo", 0));
    if (!saved.hasType("BOUNCE_STATE") || int(saved.getProperty("version", 0)) != 1
        || !patch.isValid() || (bars != 1 && bars != 2 && bars != 4 && bars != 8)
        || !std::isfinite(tempo) || tempo < 20 || tempo > 400
        || int(saved.getProperty("liveRack", 0)) < 0 || int(saved.getProperty("liveRack", 0)) > 1)
        return false;
    const auto performance = patch.getChildWithName("PERFORMANCE");
    for (int i = 0; i < performance.getNumChildren(); ++i)
        if (!performance.getChild(i).hasType("MACRO")
            && !performance.getChild(i).hasType("MACRO_BANKS"))
            return false;
    return !patch.getChildWithName("BOUNCE_STATE").isValid();
}
juce::ValueTree ModularProcessor::saveBounceSequence() {
    auto project = std::make_unique<anks::kinetakt::Project>();
    const auto& original = kinetakt.modularProject();
    project->enabled = original.enabled;
    project->fill = original.synthRecall.enabled ? original.synthRecall.fill : original.fill;
    if (original.enabled) {
        auto& pattern = project->patterns[0];
        pattern = original.patterns[size_t(original.sequence)];
        for (int i = 0; i < audioTrackCount; ++i)
            pattern.tracks[size_t(i)] = {};
        for (auto& scene : pattern.scenes) {
            int count = 0;
            for (int i = 0; i < scene.count; ++i)
                if (scene.locks[size_t(i)].track == anks::kinetakt::synthTrack)
                    scene.locks[size_t(count++)] = scene.locks[size_t(i)];
            scene.count = uint8_t(count);
        }
        project->edits[15] = original.edits[15];
        project->crossfader = original.crossfader;
        if (original.synthRecall.enabled) {
            pattern.scenes = original.synthRecall.scenes;
            pattern.sceneA = original.synthRecall.sceneA;
            pattern.sceneB = original.synthRecall.sceneB;
            pattern.swing = original.synthRecall.swing;
            project->crossfader = original.synthRecall.crossfader;
        }
    }
    const auto bytes = anks::kinetakt::encode(*project);
    juce::ValueTree tree("KINETAKT");
    tree.setProperty("version", 1, nullptr);
    tree.setProperty("enabled", project->enabled, nullptr);
    tree.setProperty("data", juce::MemoryBlock(bytes.data(), bytes.size()).toBase64Encoding(), nullptr);
    return tree;
}
juce::ValueTree ModularProcessor::saveBounceConstruction(int bars) {
    auto patch = state.copyState();
    if (liveMirror)
        liveMirror->snapshot(patch);
    for (int i = patch.getNumChildren() - 1; i >= 0; --i)
        if (!patch.getChild(i).hasType("PARAM")
            || patch.getChild(i).getProperty("id").toString().startsWith(anks::post::prefix)
            || patch.getChild(i).getProperty("id").toString().startsWith("live_b_"))
            patch.removeChild(i, nullptr);
    patch.addChild(saveControlSuites(), -1, nullptr);
    patch.addChild(saveModuleComparisons(), -1, nullptr);
    for (int i = 0; i < macroCount; ++i)
        if (midiVersion[size_t(i)].load() != midiApplied[size_t(i)].load())
            patch.getChildWithProperty("id", "macro" + juce::String(i + 1))
                .setProperty("value", midiValues[size_t(i)].load(), nullptr);
    patch.addChild(savePerformance(false), -1, nullptr);
    patch.addChild(saveLine(), -1, nullptr);
    patch.addChild(saveBounceSequence(), -1, nullptr);
    patch.setProperty("anksSuiteSchema", 15, nullptr);
    patch.setProperty("instrumentVersion", "1.16.10", nullptr);
    juce::StringArray order;
    for (int id : rackChain())
        order.add(juce::String(id));
    patch.setProperty("rackChain", order.joinIntoString(","), nullptr);
    {
        const juce::ScopedLock lock(sampleStateLock);
        patch.setProperty("sourceName", sourceName, nullptr);
        patch.setProperty("audioBase64", sourceBytes.toBase64Encoding(), nullptr);
    }
    juce::ValueTree saved("BOUNCE_STATE");
    saved.setProperty("version", 1, nullptr);
    saved.setProperty("bars", bars, nullptr);
    saved.setProperty("tempo", lineParams[1]->load(), nullptr);
    saved.addChild(patch, -1, nullptr);
    return saved;
}
void ModularProcessor::clearBounceSequence() {
    auto& p = kinetakt.modularProject();
    if (p.synthRecall.enabled) {
        p.synthRecall.enabled = false;
        kinetakt.modularPublish();
    }
}
void ModularProcessor::restoreBounceSequence(const juce::ValueTree& patch) {
    auto saved = std::make_unique<anks::kinetakt::Project>();
    readKinetakt(patch.getChildWithName("KINETAKT"), *saved);
    auto& current = kinetakt.modularProject();
    if (saved->enabled) {
        auto& target = current.patterns[size_t(current.sequence)];
        target.tracks[15] = saved->patterns[0].tracks[15];
        current.edits[15] = saved->edits[15];
        auto& recall = current.synthRecall;
        recall.enabled = true;
        recall.fill = saved->fill;
        recall.scenes = saved->patterns[0].scenes;
        recall.sceneA = saved->patterns[0].sceneA;
        recall.sceneB = saved->patterns[0].sceneB;
        recall.swing = saved->patterns[0].swing;
        recall.crossfader = saved->crossfader;
        current.enabled = true;
        kinetakt.modularPublish();
    } else {
        if (current.enabled) {
            current.patterns[size_t(current.sequence)].tracks[15] = {};
            current.patterns[size_t(current.sequence)].tracks[15].type = lab::TrigTrackType::Midi;
            current.synthRecall = {};
            current.synthRecall.enabled = true;
        }
        restoreLine(patch.getChildWithName("SIMPLE_SEQUENCE"));
        kinetakt.modularPublish();
    }
    const auto choke = patch.getChildWithProperty("id", "line_choke");
    if (choke.isValid())
        putParameter("line_choke", float(choke.getProperty("value")));
}
juce::String ModularProcessor::resumeBounce(int id) {
    if (bounceBusy())
        return "Terminer ou annuler le bounce en cours avant de reprendre une piste.";
    juce::ValueTree saved;
    {
        const juce::ScopedLock lock(loopFileLock);
        if (id < 0 || id >= audioTrackCount || !loopFiles[size_t(id)].construction.isValid())
            return "Cette piste ne possede pas de construction sauvegardee.";
        saved = loopFiles[size_t(id)].construction.createCopy();
    }
    if (!validBounceConstruction(saved))
        return "Etat du bounce invalide ou incompatible.";
    const auto patch = saved.getChildWithName("ANKS3");
    auto sequence = std::make_unique<anks::kinetakt::Project>();
    if (!readKinetakt(patch.getChildWithName("KINETAKT"), *sequence))
        return "Sequence du bounce invalide.";
    juce::MemoryBlock data;
    copyXmlToBinary(*patch.createXml(), data);
    const int rack = int(saved.getProperty("liveRack", 0));
    const int oldTrack = bounceEditing.load(), oldRack = editingLiveRack.load();
    if (rack == 1) {
        auto& b = liveRackB();
        if (!b.restoreState(data.getData(), int(data.getSize()), true))
            return "Impossible de reprendre la construction Live B.";
        b.restoreLine(patch.getChildWithName("SIMPLE_SEQUENCE"));
        const juce::ScopedLock lock(getCallbackLock());
        enableLiveB(true);
        if (oldTrack >= 0 && oldRack != rack)
            muteLiveRack(oldRack);
        editingLiveRack.store(1);
        liveEditorFocus.store(1);
        bounceEditing.store(id);
        b.putParameter("synth_mute", 0);
        if (id == 0)
            audioPostRack.reset();
        return {};
    }
    if (!restoreState(data.getData(), int(data.getSize()), true, id))
        return "Impossible de reprendre cette construction.";
    if (oldTrack >= 0 && oldRack != rack)
        muteLiveRack(oldRack);
    restoreBounceSequence(patch);
    liveEditorFocus.store(0);
    return {};
}
juce::String ModularProcessor::rebounce(int id) {
    if (id != bounceEditing.load() || !hasBounceState(id))
        return "Reprendre cette piste avant de la rebouncer.";
    int bars;
    {
        const juce::ScopedLock lock(loopFileLock);
        bars = int(loopFiles[size_t(id)].construction.getProperty("bars", 1));
    }
    return startLiveBounce(editingLiveRack.load(), bars, id, false);
}
void ModularProcessor::finishBounceEdit() {
    const juce::ScopedLock lock(getCallbackLock());
    if (bounceBusy() && bounceLiveRack.load() == editingLiveRack.load())
        cancelBounce();
    closePostRackPreview();
    bounceEditing.store(-1);
    if (editingLiveRack.load() == 0)
        clearBounceSequence();
    muteLiveRack(editingLiveRack.load());
}
void ModularProcessor::completeBounceEdit(int target) {
    const juce::ScopedLock lock(getCallbackLock());
    if (bounceEditing.load() == target) {
        closePostRackPreview();
        bounceEditing.store(-1);
        if (editingLiveRack.load() == 0)
            clearBounceSequence();
        muteLiveRack(editingLiveRack.load());
    }
}
