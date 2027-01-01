#pragma once
#include <stdexcept>
// Offline preparation owns its processors. The device callback only reads the published audio.
struct ModularProcessor::ArrangerJob final : juce::Thread {
    std::array<juce::MemoryBlock, modular_variants::count> sources;
    std::unique_ptr<modular_arranger::Prepared> result;
    std::atomic<float> progress{0};
    std::atomic<bool> done{false};
    uint64_t epoch = 0;
    juce::String error;
    explicit ArrangerJob() : Thread("MODULAR arrangement preparation") {}
    ~ArrangerJob() override { stopThread(-1); }
    std::unique_ptr<ModularProcessor> open(int variant) {
        auto p = std::make_unique<ModularProcessor>(nullptr, true);
        const auto& data = sources[size_t(variant)];
        if (!p->restoreState(data.getData(), int(data.getSize())))
            throw std::runtime_error("Impossible de preparer une variante.");
        p->prepareToPlay(result->plan.rate, 256);
        p->enableKinetakt();
        auto& project = p->kinetakt.modularProject();
        project.songPlaying = false;
        project.queued = -1;
        p->kinetakt.modularPublish();
        p->putParameter("line_bpm", float(result->plan.bpm));
        p->putParameter("line_play", 1);
        return p;
    }
    void render(ModularProcessor& p, int64_t first, int64_t end,
                const juce::AudioBuffer<float>& tail) {
        juce::AudioBuffer<float> buffer(2, 256);
        juce::MidiBuffer midi;
        for (auto at = first; at < end && !threadShouldExit();) {
            const int count = int(std::min<int64_t>(256, end - at));
            buffer.setSize(2, count, false, false, true);
            p.processBlock(buffer, midi);
            for (int i = 0; i < count; ++i) {
                const auto offset = at + i - first;
                const double mix = tail.getNumSamples() > offset
                    ? double(offset) / tail.getNumSamples() : 1.;
                for (int ch = 0; ch < 2; ++ch) {
                    double y = buffer.getSample(ch, i);
                    if (mix < 1)
                        y = y * mix + tail.getSample(ch, int(offset)) * (1 - mix);
                    if (!std::isfinite(y))
                        throw std::runtime_error("Signal non fini ; rendu refuse.");
                    result->channels[size_t(ch)][size_t(at + i)] = float(y);
                }
            }
            at += count;
            progress.store(float(double(at) / result->plan.frames));
        }
    }
    void build() {
        for (auto& ch : result->channels)
            ch.resize(size_t(result->plan.frames));
        std::unique_ptr<ModularProcessor> p;
        int previous = -1;
        for (const auto& run : result->plan.runs) {
            if (threadShouldExit())
                return;
            juce::AudioBuffer<float> tail;
            if (previous != run.variant) {
                if (p) {
                    tail.setSize(2, int(result->plan.rate * .005));
                    juce::MidiBuffer midi;
                    p->putParameter("line_play", 0);
                    p->processBlock(tail, midi);
                }
                p = open(run.variant);
            }
            p->kinetakt.modularProject().patterns[size_t(run.pattern)].masterLength = run.steps;
            p->kinetakt.selectSequence(run.pattern);
            render(*p, run.first, run.end, tail);
            previous = run.variant;
        }
    }
    void run() override {
        try {
            build();
        } catch (const std::exception& e) {
            error = e.what();
        } catch (...) {
            error = "Preparation impossible ; rendu precedent conserve.";
        }
        done.store(true, std::memory_order_release);
    }
};
ModularProcessor::~ModularProcessor() {
    stopTimer();
    resetArrangerPlayback();
    removeTypeListeners();
    liveBPublished.store(nullptr);
    liveBStorage.reset();
}
void ModularProcessor::silenceArrangerSources() {
    const juce::ScopedLock lock(getCallbackLock());
    engine.panic();
    linePlayer.reset();
    kinetaktPlayer.reset();
    loopPlayer.reset();
    activeVoiceCount.store(0);
    liveRead.store(liveWrite.load());
    liveVoiceCountB.store(0);
    synthBusPeak = 0;
    synthStereoPeak = {};
    if (auto* b = liveBPublished.load()) {
        const juce::ScopedLock childLock(b->getCallbackLock());
        b->engine.panic();
        b->linePlayer.reset();
        b->kinetaktPlayer.reset();
        b->activeVoiceCount.store(0);
        b->liveRead.store(b->liveWrite.load());
    }
}
void ModularProcessor::cancelArrangerPreparation() {
    if (liveOwner) {
        liveOwner->cancelArrangerPreparation();
        return;
    }
    const juce::ScopedLock control(controlSuiteLock);
    arrangerJob.reset();
    const juce::ScopedLock lock(getCallbackLock());
    arrangerPreparing = false;
}
void ModularProcessor::resetArrangerPlayback() {
    if (liveOwner)
        return;
    cancelArrangerPreparation();
    std::unique_ptr<modular_arranger::Prepared> retired;
    {
        const juce::ScopedLock lock(getCallbackLock());
        arrangerAudition = arrangerReady = false;
        arrangerCursor = {};
        retired = std::move(arrangerPrepared);
    }
}
void ModularProcessor::invalidateArrangerDevice() {
    if (liveOwner)
        return;
    arrangerEpoch.fetch_add(1);
    const juce::ScopedLock lock(getCallbackLock());
    arrangerAudition = arrangerPreparing = arrangerReady = false;
    arrangerCursor = {};
}
void ModularProcessor::invalidateArrangerPlayback() {
    if (arrangerPrepared && !modular_arranger::sameSound(arrangement, arrangerPrepared->document)) {
        const juce::ScopedLock lock(getCallbackLock());
        arrangerReady = false;
        arrangerCursor.stop();
    }
}
juce::String ModularProcessor::prepareArranger() {
    if (liveOwner)
        return liveOwner->prepareArranger();
    const juce::ScopedLock control(controlSuiteLock);
    if (const auto error = variantChangeError(); error.isNotEmpty())
        return error;
    modular_arranger::Plan plan;
    if (!preparedAudio || !modular_arranger::Plan::build(arrangement, value("line_bpm"), audioRate, plan))
        return "Montage vide, audio arrete, ou limite de 10 minutes / 256 Mio depassee.";
    cancelArrangerPreparation();
    auto job = std::make_unique<ArrangerJob>();
    job->epoch = arrangerEpoch.load();
    job->result = std::make_unique<modular_arranger::Prepared>();
    job->result->plan = std::move(plan);
    job->result->document = arrangement;
    if (const auto error = captureArrangerSources(*job); error.isNotEmpty())
        return error;
    stopPreview();
    {
        const juce::ScopedLock lock(getCallbackLock());
        silenceArrangerSources();
        arrangerCursor = {};
        arrangerAudition = false;
        arrangerPreparing = true;
    }
    arrangerError.clear();
    arrangerJob = std::move(job);
    if (!arrangerJob->startThread()) {
        cancelArrangerPreparation();
        return "Impossible de demarrer la preparation.";
    }
    return {};
}
juce::String ModularProcessor::captureArrangerSources(ArrangerJob& job) {
    size_t bytes = 0;
    for (const auto& run : job.result->plan.runs) {
        auto& data = job.sources[size_t(run.variant)];
        if (data.getSize() != 0)
            continue;
        auto tree = run.variant == variants.active ? variantSnapshot() : variants.snapshot(run.variant);
        if (!tree.isValid())
            return "Variante absente ; rendu precedent conserve.";
        preserveVariantMixer(tree);
        copyXmlToBinary(*tree.createXml(), data);
        bytes += data.getSize();
        if (bytes > 128 * 1024 * 1024)
            return "Les sources depassent 128 Mio : figer ou alleger les variantes avant preparation.";
    }
    return {};
}
void ModularProcessor::serviceArrangerPreparation() {
    if (liveOwner)
        return;
    const juce::ScopedLock control(controlSuiteLock);
    if (arrangerJob && arrangerJob->epoch != arrangerEpoch.load())
        arrangerJob->signalThreadShouldExit();
    if (!arrangerJob || !arrangerJob->done.load(std::memory_order_acquire))
        return;
    auto job = std::move(arrangerJob);
    std::unique_ptr<modular_arranger::Prepared> retired;
    const bool valid = job->error.isEmpty() && !job->threadShouldExit()
        && job->epoch == arrangerEpoch.load()
        && modular_arranger::sameSound(arrangement, job->result->document);
    {
        const juce::ScopedLock lock(getCallbackLock());
        arrangerPreparing = false;
        if (valid) {
            retired = std::move(arrangerPrepared);
            arrangerPrepared = std::move(job->result);
            arrangerReady = true;
        }
    }
    arrangerError = valid ? juce::String{} : job->error.isEmpty()
        ? "Preparation annulee ou contexte modifie ; preparer a nouveau." : job->error;
}
juce::String ModularProcessor::playArranger(int block, bool loop) {
    if (liveOwner)
        return liveOwner->playArranger(block, loop);
    const juce::ScopedLock control(controlSuiteLock);
    serviceArrangerPreparation();
    if (const auto error = variantChangeError(); error.isNotEmpty())
        return error;
    const juce::ScopedLock lock(getCallbackLock());
    if (arrangerPreparing || !arrangerReady || !arrangerPrepared)
        return "Preparer le montage avant lecture.";
    const auto& plan = arrangerPrepared->plan;
    if (block < -1 || block >= int(plan.cues.size()) - 1)
        return "Bloc absent.";
    if (arrangerCursor.running)
        return "Arreter la lecture avant de changer de point de depart.";
    silenceArrangerSources();
    masterBus.prepare(audioRate, mixMasterDb->load(), 0);
    const auto first = block < 0 ? 0 : plan.cues[size_t(block)];
    const auto end = loop && block >= 0 ? plan.cues[size_t(block + 1)] : plan.frames;
    arrangerCursor.start(plan.frames, first, end, loop, int(audioRate * .005));
    arrangerAudition = true;
    return {};
}
void ModularProcessor::stopArranger() {
    if (liveOwner) {
        liveOwner->stopArranger();
        return;
    }
    const juce::ScopedLock lock(getCallbackLock());
    arrangerCursor.stop();
}
ModularProcessor::ArrangerStatus ModularProcessor::arrangerStatus() const {
    if (liveOwner)
        return liveOwner->arrangerStatus();
    const juce::ScopedLock control(controlSuiteLock);
    const juce::ScopedLock lock(getCallbackLock());
    ArrangerStatus s;
    s.preparing = arrangerPreparing;
    s.ready = arrangerReady;
    s.playing = arrangerAudition && arrangerCursor.running;
    s.progress = arrangerJob ? arrangerJob->progress.load() : 0;
    s.error = arrangerError;
    if (arrangerPrepared) {
        const auto& plan = arrangerPrepared->plan;
        s.bpm = plan.bpm;
        s.duration = plan.frames / plan.rate;
        s.seconds = arrangerCursor.position / plan.rate;
        const auto it = std::upper_bound(plan.cues.begin(), plan.cues.end(), arrangerCursor.position);
        s.block = std::clamp(int(it - plan.cues.begin()) - 1, 0, int(plan.cues.size()) - 2);
    }
    return s;
}
bool ModularProcessor::processArrangerAudio(juce::AudioBuffer<float>& out, juce::MidiBuffer& midi) {
    if (liveOwner || offlineRender || (!arrangerPreparing && !arrangerAudition))
        return false;
    bool hostPlaying = false;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            hostPlaying = pos->getIsPlaying();
    const bool priority = hostPlaying || lineParams[0]->load() > .5f || bounceBusy();
    if (arrangerPreparing && priority) {
        arrangerEpoch.fetch_add(1);
        arrangerPreparing = false;
        return false;
    }
    midi.clear();
    if (arrangerPreparing)
        return true;
    if (priority)
        arrangerCursor.stop();
    masterBus.target(mixMasterDb->load(), 0);
    const auto& tone = consoleTonePointers[17];
    masterTone.beginBlock(tone[0]->load(), tone[1]->load(), tone[2]->load(), tone[3]->load());
    masterEffects.beginBlock(readMasterSettings());
    for (int i = 0; i < out.getNumSamples() && arrangerCursor.running; ++i) {
        for (int ch = 0; ch < 2; ++ch)
            out.setSample(ch, i, arrangerPrepared->channels[size_t(ch)][size_t(arrangerCursor.position)]
                                   * arrangerCursor.gain());
        arrangerCursor.advance();
    }
    finishMixer(out);
    if (!arrangerCursor.running)
        arrangerAudition = false;
    return true;
}
