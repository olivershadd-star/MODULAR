#pragma once
// KINETAKT supplies timing and editing; all events end in Modular's existing players.
void ModularProcessor::initKinetakt() {
    kinetaktMacros.fill(std::numeric_limits<double>::quiet_NaN());
    for (auto& step : kinetaktHeads)
        step.store(-1);
    kinetakt.changed = [this] { kinetaktExchange.publish(kinetakt.modularProject()); };
    kinetakt.command = [this](int action, int track, double value) {
        kinetaktCommand(action, track, value);
    };
    kinetakt.file = [this](int track, const std::string& path, std::string& error) {
        return kinetaktFile(track, path, error);
    };
    kinetakt.feedback = [this](lab::Snapshot& snapshot) { kinetaktFeedback(snapshot); };
    kinetakt.modularPublish();
}
void ModularProcessor::enableKinetakt() {
    auto& p = kinetakt.modularProject();
    if (p.enabled)
        return;
    const auto old = sequencePattern();
    auto& tr = p.patterns[size_t(p.sequence)].tracks[15];
    const int root = int(value("root"));
    for (int i = 0; i < 16; ++i) {
        const auto& step = old.steps[size_t(i)];
        auto& target = tr.steps[size_t(i)];
        target.trig = step.on;
        target.velocity = step.velocity;
        target.note = step.transpose == 0 ? -1 : std::clamp(root + step.transpose, 0, 127);
    }
    for (int i = 0; i < audioTrackCount; ++i) {
        p.edits[size_t(i)].loopSync = true;
        p.edits[size_t(i)].samplePlay = lab::SamplePlayType::NoteOn;
    }
    p.enabled = true;
    kinetakt.modularPublish();
}
double ModularProcessor::sequenceBeat() const {
    return kinetaktEnabled ? kinetaktPlayer.playPosition() : linePlayer.playPosition();
}
void ModularProcessor::kinetaktCommand(int action, int track, double v) {
    if (action == 0) {
        putParameter("line_play", v > .5 ? 1.f : 0.f);
        return;
    }
    if (action == 1) {
        putParameter("line_bpm", float(v));
        return;
    }
    if (action == 4) {
        stopPreview();
        return;
    }
    if (action == 5 && track >= 0 && track < 8) {
        putParameter("macro" + juce::String(track + 1), float(v));
        return;
    }
    queueSequenceLive(action, track, v);
}
void ModularProcessor::queueSequenceLive(int action, int track, double v) {
    if ((action != 2 && action != 3) || track < 0 || track >= 16)
        return;
    const unsigned at = liveWrite.load();
    if (at - liveRead.load() >= kinetaktLive.size())
        return;
    auto& event = kinetaktLive[at % kinetaktLive.size()].event;
    event = {};
    event.track = track;
    event.note = int(v) / 128;
    if (event.note == 128)
        event.note = track == 15 ? int(value("root")) : 60;
    event.velocity = int(v) % 128;
    event.origin = 1000000100 + track * 128 + event.note;
    event.kind = action == 2 ? anks::kinetakt::Kind::On : anks::kinetakt::Kind::Off;
    liveWrite.store(at + 1);
}
bool ModularProcessor::kinetaktFile(int track, const std::string& path, std::string& error) {
    const juce::File file(juce::String::fromUTF8(path.c_str()));
    if (track >= 0 && track < audioTrackCount) {
        error = loadLoop(track, file).toStdString();
        return error.empty();
    }
    if (track == -1)
        return savePreset(file);
    if (track == -2)
        return loadPreset(file);
    if (track == -3) {
        error = previewFile(file).toStdString();
        return error.empty();
    }
    error = "La piste 16 utilise la source sonore de Modular.";
    return false;
}
void ModularProcessor::kinetaktFeedback(lab::Snapshot& s) {
    s.playing = value("line_play") > .5f;
    s.tempo = value("line_bpm");
    auto& p = kinetakt.modularProject();
    if (p.enabled && s.playing && p.selection == kinetaktSelectionSeen.load()) {
        const int live = kinetaktSequence.load();
        const bool changed = p.sequence != live || p.queued == live;
        s.sequence = p.sequence = live;
        if (p.queued == live)
            p.queued = s.queuedSequence = -1;
        if (changed)
            kinetakt.modularPublish();
    }
    s.songPosition = kinetaktSongPosition.load();
    sequenceAudioFeedback(s);
    for (int t = 0; t < 16; ++t) {
        s.trigPlayStep[size_t(t)] = kinetaktHeads[size_t(t)].load();
        s.trigFlash[size_t(t)] = false;
        if (t == 15)
            s.names[15] = "SYNTHE MODULAR";
        for (auto& seq : s.sequences) {
            seq.tracks[size_t(t)].mute = p.mute[size_t(t)];
            seq.tracks[size_t(t)].solo = p.solo[size_t(t)];
        }
    }
    for (int seq = 0; seq < 16; ++seq) {
        s.patternUsed[size_t(seq)] = false;
        for (const auto& track : p.patterns[size_t(seq)].tracks)
            for (const auto& step : track.steps)
                s.patternUsed[size_t(seq)] = s.patternUsed[size_t(seq)] || !step.empty();
    }
}
void ModularProcessor::prepareSequenceLoops() {
    configureSequenceLoops(kinetaktPlayer.currentSequence());
}
void ModularProcessor::configureSequenceLoops(int pattern) {
    for (int t = 0; t < audioTrackCount; ++t) {
        bool managed = false;
        if (kinetaktEnabled) {
            const auto& p = kinetaktAudio->patterns[size_t(std::clamp(pattern, 0, 15))];
            for (const auto& step : p.tracks[size_t(t)].steps)
                managed |= !step.empty();
        }
        const auto& edit = kinetaktAudio->edits[size_t(t)];
        const int mode = kinetaktEnabled ? samplePlaybackMode(t) : 0;
        managed = mode == 1 ? false : mode >= 2 ? true : managed;
        const bool gated = mode == 2 ? false : mode == 3 ? true
                                                       : edit.samplePlay != lab::SamplePlayType::OneShot;
        loopPlayer.sequence(t, managed, edit.loopSync, gated, mode > 0);
    }
}
void ModularProcessor::applySequenceEvent(const anks::kinetakt::Event& e) {
    using anks::kinetakt::Kind;
    if (e.track == 16) {
        handleLiveNote(e);
        return;
    }
    if (e.kind == Kind::Stop) {
        engine.chokeLine(16);
        loopPlayer.stopSequence();
        kinetaktMacros.fill(std::numeric_limits<double>::quiet_NaN());
        return;
    }
    if (e.kind == Kind::Parameter) {
        applySequenceParameter(e);
        return;
    }
    if (e.track < audioTrackCount) {
        const int mode = samplePlaybackMode(e.track);
        if (mode == 1)
            return;
        if (e.kind == Kind::On) {
            const auto& edit = kinetaktAudio->edits[size_t(e.track)];
            const bool gated = mode == 2 ? false : mode == 3 ? true
                                                       : edit.samplePlay != lab::SamplePlayType::OneShot;
            loopPlayer.sequence(e.track, true, edit.loopSync, gated, mode > 0);
            loopPlayer.trigger(e.track, e.velocity, e.origin, e.note, e.origin >= 1000000100);
        } else
            loopPlayer.release(e.track, e.origin);
    } else if (e.kind == Kind::On && !synthMuted) {
        if (lineChoke->load() > .5f && e.offset != kinetaktChokeOffset) {
            engine.chokeLine(16);
            kinetaktChokeOffset = e.offset;
        }
        engine.noteOn(e.note, 16, e.velocity / 127., e.origin);
    } else if (e.kind == Kind::Off)
        engine.noteOff(e.note, 16, e.origin);
}
bool ModularProcessor::routeSequenceMidi(const juce::MidiMessage& m) {
    if (!kinetaktEnabled || (!m.isNoteOn() && !m.isNoteOff()))
        return false;
    const bool pads = kinetaktPadMode.load() && m.getNoteNumber() >= 36 && m.getNoteNumber() < 52;
    const int t = pads ? m.getNoteNumber() - 36 : std::clamp(kinetaktLiveTrack.load(), 0, 15);
    if (t == 15)
        return false;
    anks::kinetakt::Event e;
    e.track = t;
    e.note = pads ? 60 : m.getNoteNumber();
    e.velocity = m.getVelocity();
    e.origin = 1000000100 + t * 128 + e.note;
    e.kind = m.isNoteOn() ? anks::kinetakt::Kind::On : anks::kinetakt::Kind::Off;
    applySequenceEvent(e);
    return true;
}
bool ModularProcessor::sequenceController(unsigned& packed) {
    const unsigned at = controllerRead.load();
    if (at == controllerWrite.load())
        return false;
    packed = kinetaktControllers[at % kinetaktControllers.size()];
    controllerRead.store(at + 1);
    return true;
}
void ModularProcessor::recordSequenceMidi(const juce::MidiMessage& m) {
    if (kinetaktEnabled && m.isController()) {
        const unsigned at = controllerWrite.load();
        if (at - controllerRead.load() < kinetaktControllers.size()) {
            kinetaktControllers[at % kinetaktControllers.size()] = unsigned(0xB0 | (m.getChannel() - 1))
                | (unsigned(m.getControllerNumber()) << 8) | (unsigned(m.getControllerValue()) << 16);
            controllerWrite.store(at + 1);
        }
    }
    if (!kinetaktEnabled || !kinetaktLiveRecord.load() || !m.isNoteOn()
        || lineParams[0]->load() <= .5f)
        return;
    const unsigned at = recordWrite.load();
    if (at - recordRead.load() >= kinetaktRecorded.size())
        return;
    const int t = kinetaktPadMode.load() && m.getNoteNumber() >= 36 && m.getNoteNumber() < 52
        ? m.getNoteNumber() - 36 : std::clamp(kinetaktLiveTrack.load(), 0, 15);
    auto& hit = kinetaktRecorded[at % kinetaktRecorded.size()];
    hit.sequence = kinetaktPlayer.currentSequence();
    hit.step = kinetaktPlayer.recordStep(*kinetaktAudio, t, kinetaktMidiBeat);
    hit.event.track = t;
    hit.event.note = kinetaktPadMode.load() ? -1 : m.getNoteNumber();
    hit.event.velocity = m.getVelocity();
    recordWrite.store(at + 1);
}
void ModularProcessor::serviceSequence() {
    if (kinetaktFinished.exchange(false))
        putParameter("line_play", 0);
    auto& p = kinetakt.modularProject();
    bool changed = false;
    while (recordRead.load() != recordWrite.load()) {
        const unsigned at = recordRead.load();
        const auto hit = kinetaktRecorded[at % kinetaktRecorded.size()];
        auto& step = p.patterns[size_t(hit.sequence)].tracks[size_t(hit.event.track)].steps[size_t(hit.step)];
        step.trig = true;
        step.note = hit.event.note;
        step.velocity = hit.event.velocity;
        changed = true;
        recordRead.store(at + 1);
    }
    if (changed) {
        kinetakt.modularPublish();
        kinetaktRecordChanged.store(true);
    }
}
juce::ValueTree ModularProcessor::saveKinetakt() {
    juce::ValueTree tree("KINETAKT");
    tree.setProperty("version", 1, nullptr);
    tree.setProperty("enabled", kinetakt.modularProject().enabled, nullptr);
    if (!kinetakt.modularProject().enabled)
        return tree;
    auto bytes = anks::kinetakt::encode(kinetakt.modularProject());
    juce::MemoryBlock block(bytes.data(), bytes.size());
    tree.setProperty("data", block.toBase64Encoding(), nullptr);
    auto recall = kinetakt.modularProject().synthRecall;
    if (recall.enabled) {
        anks::kinetakt::Writer writer;
        writer.one(recall);
        const auto encoded = writer.take();
        tree.setProperty("synthRecall", juce::MemoryBlock(encoded.data(), encoded.size()).toBase64Encoding(),
                         nullptr);
    }
    return tree;
}
bool ModularProcessor::readKinetakt(const juce::ValueTree& tree, anks::kinetakt::Project& p) {
    if (!tree.isValid())
        return true;
    if (!bool(tree.getProperty("enabled", true)) && !tree.hasProperty("data"))
        return int(tree.getProperty("version", 0)) == 1;
    juce::MemoryBlock data;
    if (int(tree.getProperty("version", 0)) != 1
        || !data.fromBase64Encoding(tree.getProperty("data").toString()))
        return false;
    if (!anks::kinetakt::decode(data.getData(), data.getSize(), p))
        return false;
    if (!tree.hasProperty("synthRecall"))
        return true;
    if (!data.fromBase64Encoding(tree.getProperty("synthRecall").toString()))
        return false;
    anks::kinetakt::Reader reader(data.getData(), data.getSize());
    reader.one(p.synthRecall);
    const auto& recall = p.synthRecall;
    if (!reader.finished() || recall.sceneA < 0 || recall.sceneA >= 16 || recall.sceneB < 0
        || recall.sceneB >= 16 || recall.swing < 50 || recall.swing > 80
        || recall.crossfader < 0 || recall.crossfader > 1)
        return false;
    for (const auto& scene : recall.scenes) {
        if (scene.count > lab::TrigSceneLocks)
            return false;
        for (int i = 0; i < scene.count; ++i)
            if (scene.locks[size_t(i)].track != 15 || scene.locks[size_t(i)].param >= lab::TrigParamCount)
                return false;
    }
    return true;
}

void ModularProcessor::applySequenceParameter(const anks::kinetakt::Event& e) {
    if (e.parameter < 0) {
        configureSequenceLoops(e.note);
        kinetaktMacros.fill(std::numeric_limits<double>::quiet_NaN());
        for (size_t i = 0; i < macroCache.size(); ++i) {
            const auto& cache = macroCache[i];
            if (cache.manual && (cache.module == anks::performance::engineTarget
                || (cache.module >= 0 && cache.epoch == instanceEpochs[size_t(cache.module)].load())))
                applyMacro(cache.module, cache.field,
                           cache.low + (cache.high - cache.low) * macroPointers[i]->load());
        }
    } else if (e.track < audioTrackCount)
        loopPlayer.sequenceParameter(e.track, e.parameter, e.value);
    else if (lab::trigIsCc(e.parameter)) {
        const size_t slot = size_t(e.parameter - lab::TrigCcFirst);
        kinetaktMacros[slot] = e.value;
        const auto& cache = macroCache[slot];
        if (cache.manual && (cache.module == anks::performance::engineTarget
                || (cache.module >= 0 && cache.epoch == instanceEpochs[size_t(cache.module)].load()))) {
            const double output = std::clamp(cache.low + (cache.high - cache.low) * e.value, 0., 1.);
            applyMacro(cache.module, cache.field, output);
            macroOutputs[slot].store(float(output));
        }
    }
}

int ModularProcessor::sequenceFirstStep() const {
    const auto& p = kinetakt.modularProject();
    if (!p.enabled)
        return 0;
    const int length = p.patterns[size_t(p.sequence)].tracks[15].length;
    const int head = kinetaktHeads[15].load();
    const int page = value("line_play") > .5f && head >= 0 ? head / 16 : kinetaktSummaryPage.load();
    return std::clamp(page, 0, (std::clamp(length, 1, 64) - 1) / 16) * 16;
}

void ModularProcessor::sequenceAudioFeedback(lab::Snapshot& s) {
    const juce::ScopedLock lock(loopFileLock);
    for (size_t t = 0; t < size_t(audioTrackCount); ++t) {
        const auto* sample = loopFiles[t].sample.get();
        s.names[t] = loopFiles[t].name.toStdString();
        s.paths[t] = sample ? s.names[t] : "";
        s.durations[t] = sample ? sample->mono.size() / sample->rate : 0;
        if (kinetaktWaveformSources[t] == sample)
            continue;
        kinetaktWaveformSources[t] = sample;
        s.waveforms[t].clear();
        if (!sample || sample->mono.empty())
            continue;
        s.waveforms[t].resize(512);
        for (size_t point = 0; point < 512; ++point) {
            const size_t first = point * sample->mono.size() / 512;
            const size_t last = std::min(sample->mono.size(), std::max(first + 1,
                (point + 1) * sample->mono.size() / 512));
            float peak = 0;
            for (size_t frame = first; frame < last; ++frame)
                peak = std::max(peak, std::abs(sample->mono[frame]));
            s.waveforms[t][point] = peak;
        }
    }
}
