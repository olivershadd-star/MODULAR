#pragma once
std::atomic<float>* ModularProcessor::rawParameter(const juce::String& id) const {
    if (liveOwner)
        if (auto* pointer = liveOwner->state.getRawParameterValue(modular_live::hostId(id)))
            return pointer;
    return state.getRawParameterValue(id);
}
bool ModularProcessor::liveBEnabled() const {
    return liveOwner ? liveOwner->liveBEnabled() : liveBEnable && liveBEnable->load() > .5f;
}
ModularProcessor& ModularProcessor::liveRackB() {
    if (liveOwner)
        return *this;
    if (!liveBStorage) {
        liveBStorage = std::make_unique<ModularProcessor>(this);
        liveBStorage->liveMirror = std::make_unique<LiveParameterMirror>(state, liveBStorage->state,
                                                                        *liveBStorage);
    }
    if (preparedAudio && !liveBStorage->preparedAudio)
        prepareLiveB(audioRate);
    return *liveBStorage;
}
void ModularProcessor::prepareLiveB(double sr) {
    if (!liveBStorage)
        return;
    liveBStorage->prepareToPlay(sr, 0);
    liveBPublished.store(liveBStorage.get(), std::memory_order_release);
}
void ModularProcessor::enableLiveB(bool enabled) {
    if (liveOwner) {
        liveOwner->enableLiveB(enabled);
        return;
    }
    if (enabled)
        liveRackB();
    putParameter("live_b_enabled", enabled ? 1.f : 0.f);
}
void ModularProcessor::updateLiveParameters() {
    if (liveOwner)
        return;
    liveBBus.target(liveBLevel->load(), liveBPan->load());
}
void ModularProcessor::beginLiveBlock(const juce::MidiBuffer& midi, bool play, double bpm,
                                     double beat, int frames) {
    auto* b = liveBPublished.load(std::memory_order_acquire);
    if (!b || !liveBlockReady)
        return;
    b->liveBlockSamples = 0;
    const bool enabled = liveBEnabled();
    if (enabled && !liveWasEnabled)
        engine.control(2, 123, 0);
    liveWasEnabled = enabled;
    b->synthMuted = !enabled || b->synthMute->load() > .5f;
    if (b->synthMuted && b->synthSleeping)
        return;
    b->updateParameters();
    b->engine.parameters.rack.bpm = bpm;
    b->engine.parameters.rack.ppq = beat;
    b->engine.parameters.rack.clockRunning = play;
    b->currentBpm.store(float(bpm));
    b->processMacros(midi, play, beat, frames, 2);
    b->linePosition.store(play ? float(beat) : -1.f);
    if (b->lineDirty.load()) {
        const juce::SpinLock::ScopedTryLockType lock(b->lineLock);
        if (lock.isLocked()) {
            b->lineAudio = b->lineEdit;
            b->lineDirty.store(false);
        }
    }
    b->engine.beginBlock();
    b->liveBlockSamples = 0;
}
int ModularProcessor::collectLiveEvents(int count, int base, double beat, double bpm, bool play, int used) {
    auto* b = liveBPublished.load(std::memory_order_acquire);
    if (!b || !liveBlockReady)
        return used;
    const bool sequence = play && liveBEnabled() && !b->synthMuted && liveBSequence->load() > .5f;
    if (sequence)
        b->linePlayer.alignStart(beat, audioRate, bpm);
    const auto& p = b->engine.parameters;
    const bool shot = p.useSample && b->source && !p.toneSource && !p.fm.enabled && !p.noSource && !p.loop;
    const double duration = shot ? b->source->mono.size() / b->source->rate : 0;
    b->linePlayer.process(b->lineAudio, count, audioRate, bpm, sequence, int(std::lround(p.root)), duration,
        [&](anks::simple::Event e) {
            if (used >= int(kinetaktEvents.size()))
                return;
            anks::kinetakt::Event event;
            event.track = 16;
            event.offset = e.offset;
            event.note = e.note;
            event.velocity = e.velocity;
            event.origin = e.origin;
            event.kind = e.velocity ? anks::kinetakt::Kind::On : anks::kinetakt::Kind::Off;
            kinetaktEvents[size_t(used++)] = event;
        });
    b->lineCursor.store(sequence ? b->linePlayer.currentStep() : -1);
    return used;
}
void ModularProcessor::handleLiveNote(const anks::kinetakt::Event& e) {
    auto* b = liveBPublished.load(std::memory_order_acquire);
    if (!b || !liveBlockReady)
        return;
    if (e.kind == anks::kinetakt::Kind::On && !b->synthMuted) {
        if (b->lineChoke->load() > .5f)
            b->engine.chokeLine(16);
        b->engine.noteOn(e.note, 16, e.velocity / 127., e.origin);
    } else if (e.kind == anks::kinetakt::Kind::Off)
        b->engine.noteOff(e.note, 16, e.origin);
}
anks::Stereo ModularProcessor::renderLiveB() {
    auto* b = liveBPublished.load(std::memory_order_acquire);
    if (!b || !liveBlockReady)
        return {};
    if (b->synthMuted)
        b->synthGain = std::max(0., b->synthGain - 1 / (.005 * audioRate));
    else {
        b->synthGain = std::min(1., b->synthGain + 1 / (.005 * audioRate));
        b->synthSleeping = false;
    }
    if (b->synthGain == 0 && b->synthMuted && !b->synthSleeping) {
        b->engine.panic();
        b->synthSleeping = true;
    }
    if (b->synthSleeping)
        return {};
    auto y = b->engine.nextStereo();
    ++b->liveBlockSamples;
    return {y.left * b->synthGain, y.right * b->synthGain};
}
juce::ValueTree ModularProcessor::saveLiveRackB() {
    if (!liveBStorage)
        return {};
    juce::MemoryBlock data;
    liveBStorage->getStateInformation(data);
    auto xml = getXmlFromBinary(data.getData(), int(data.getSize()));
    juce::ValueTree tree("LIVE_RACK_B");
    tree.setProperty("version", 1, nullptr);
    tree.addChild(juce::ValueTree::fromXml(*xml), -1, nullptr);
    return tree;
}
bool ModularProcessor::stageLiveRackB(const juce::ValueTree& tree,
                                     std::unique_ptr<ModularProcessor>& staged) {
    if (!tree.isValid())
        return true;
    if (!tree.hasType("LIVE_RACK_B") || int(tree.getProperty("version", 0)) != 1
        || tree.getNumChildren() != 1 || !tree.getChild(0).hasType("ANKS3"))
        return false;
    auto candidate = std::make_unique<ModularProcessor>(this);
    candidate->liveMirror = std::make_unique<LiveParameterMirror>(state, candidate->state, *candidate);
    candidate->liveMirror->suspended.store(true);
    juce::MemoryBlock data;
    copyXmlToBinary(*tree.getChild(0).createXml(), data);
    if (!candidate->restoreState(data.getData(), int(data.getSize())))
        return false;
    if (preparedAudio)
        candidate->prepareToPlay(audioRate, 0);
    candidate->stopTimer();
    staged = std::move(candidate);
    return true;
}
void ModularProcessor::muteLiveRack(int rack) {
    auto* p = rack == 0 ? this : liveBPublished.load(std::memory_order_acquire);
    if (!p)
        return;
    const juce::ScopedLock lock(p->getCallbackLock());
    p->putParameter("synth_mute", 1);
    p->engine.panic();
    p->synthGain = 0;
    p->synthSleeping = true;
}
juce::String ModularProcessor::freezeLiveRack(int rack, int bars) {
    if (rack == 1 && !liveBEnabled())
        return "Activer Live B avant de le figer.";
    return startLiveBounce(rack, bars, -1, true);
}
juce::String ModularProcessor::startLiveBounce(int rack, int bars, int destination, bool freeze) {
    if (liveOwner)
        return liveOwner->startLiveBounce(1, bars, destination, freeze);
    if (rack < 0 || rack > 1 || (rack == 1 && !liveBPublished.load()))
        return "Rack Live indisponible.";
    if (bounceBusy())
        return "Terminer le bounce en cours.";
    serviceBounce();
    nextBounceRack = rack;
    freezeAfterBounce = freeze;
    const auto error = startBounce(bars, destination);
    if (error.isNotEmpty())
        freezeAfterBounce = false;
    nextBounceRack = 0;
    return error;
}
