#pragma once
// Included after PerformanceIO's definitions. All conversion runs on the message
// thread. The audio callback never encodes, allocates, opens files or commits slots.
juce::String ModularProcessor::startBounce(int bars, int destination) {
    if (liveOwner)
        return liveOwner->startLiveBounce(1, bars, destination, false);
    serviceBounce();
    const auto heldRack = nextBounceRack == 1 ? std::atomic_load(&liveBStorage) : nullptr;
    auto* capturedRack = nextBounceRack == 1 ? heldRack.get() : this;
    if (!capturedRack)
        return "Rack Live indisponible.";
    if (destination < -1 || destination >= audioTrackCount)
        return "Piste de bounce invalide.";
    if (destination >= 0 && (destination != bounceEditing.load() || !hasBounceState(destination)))
        return "Reprendre cette piste avant de la rebouncer.";
    double rate, tempo;
    {
        const juce::ScopedLock lock(getCallbackLock());
        if (bounceBusy())
            return "Un bounce est deja en cours.";
        if (capturedRack->synthMute->load() > .5f)
            return "Reactiver le synthe avant le bounce.";
        {
            const juce::ScopedLock files(loopFileLock);
            bool empty = false;
            for (const auto& l : loopFiles)
                empty |= !l.sample;
            if (!empty && destination < 0)
                return "Les 15 pistes sont occupees. Liberer une piste avant le bounce.";
        }
        rate = audioRate;
        tempo = lineParams[1]->load();
    }
    const auto frames = anks::performance::BounceCapture::frameCount(rate, tempo, bars);
    if (!frames)
        return "Bounce trop long : maximum 60 secondes et 32 Mo stereo. Reduire les mesures ou augmenter le tempo.";
    std::vector<float> prepared;
    try {
        prepared.resize(frames * 2);
    } catch (const std::bad_alloc&) {
        return "Memoire insuffisante pour le bounce.";
    }
    auto construction = capturedRack->saveBounceConstruction(bars);
    construction.setProperty("liveRack", nextBounceRack, nullptr);
    const juce::ScopedLock lock(getCallbackLock());
    const juce::ScopedLock files(loopFileLock);
    if (bounceBusy())
        return "Un bounce est deja en cours.";
    if (nextBounceRack == 1 && capturedRack != liveBPublished.load())
        return "Rack B modifie : relancer le bounce.";
    if (rate != audioRate || tempo != lineParams[1]->load() || capturedRack->synthMute->load() > .5f)
        return "Reglages modifies : relancer le bounce.";
    int target = -1;
    for (int i = 0; i < audioTrackCount; ++i)
        if (!loopFiles[size_t(i)].sample) {
            target = i;
            break;
        }
    if (destination >= 0) {
        if (bounceEditing.load() != destination || !loopFiles[size_t(destination)].construction.isValid())
            return "La piste a change. Reprendre le son avant de rebouncer.";
        target = destination;
    }
    if (target < 0)
        return "Les 15 pistes sont occupees. Liberer une piste avant le bounce.";
    bounceLiveRack.store(nextBounceRack);
    bounceConstruction = std::move(construction);
    bounceReplacing = destination >= 0;
    ++bounceGeneration;
    bounceReserved.store(target);
    bounce.arm(std::move(prepared), rate, tempo, bars, sequenceBeat(),
               lineParams[0]->load() > .5f);
    return {};
}
void ModularProcessor::cancelBounce() {
    if (liveOwner) {
        liveOwner->cancelBounce();
        return;
    }
    const juce::ScopedLock lock(getCallbackLock());
    bounce.abort();
}
juce::String ModularProcessor::bounceMessage() const {
    if (liveOwner)
        return liveOwner->bounceMessage();
    using B = anks::performance::BounceCapture;
    auto phase = bounce.state();
    const int slot = bounceReserved.load() + 1;
    if (phase == B::Armed)
        return "Arme -> piste " + juce::String(slot) + " / prochaine mesure (PLAY)";
    if (phase == B::Recording)
        return "Capture du synthe -> piste " + juce::String(slot);
    if (bounceBusy())
        return "Finalisation de la boucle...";
    const juce::ScopedLock files(loopFileLock);
    return lastBounce;
}
void ModularProcessor::serviceBounce() {
    using B = anks::performance::BounceCapture;
    std::vector<float> audio;
    int target;
    uint64_t generation;
    double rate, beats, offset;
    B::State result;
    {
        const juce::ScopedLock lock(getCallbackLock());
        result = bounce.state();
        if (result == B::Idle || result == B::Armed || result == B::Recording)
            return;
        target = bounceReserved.load();
        generation = bounceGeneration.load();
        rate = bounce.rate();
        beats = bounce.lengthBeats();
        offset = std::fmod(bounce.startBeat(), beats);
        audio = bounce.take();
    }
    LoopFile captured, retired;
    bool replaced = false;
    juce::String message;
    if (result == B::Ready && target >= 0) {
        try {
            const size_t frames = audio.size() / 2;
            captured.sample = std::make_unique<anks::Sample>();
            auto& s = *captured.sample;
            s.rate = rate;
            s.mono.resize(frames);
            s.left.resize(frames);
            s.right.resize(frames);
            juce::MemoryOutputStream wav;
            wav.preallocate(44 + audio.size() * sizeof(float));
            wav.write("RIFF", 4);
            wav.writeInt(int(36 + audio.size() * sizeof(float)));
            wav.write("WAVEfmt ", 8);
            wav.writeInt(16);
            wav.writeShort(3);
            wav.writeShort(2);
            wav.writeInt(int(rate));
            wav.writeInt(int(rate) * 8);
            wav.writeShort(8);
            wav.writeShort(32);
            wav.write("data", 4);
            wav.writeInt(int(audio.size() * sizeof(float)));
            for (size_t i = 0; i < frames; ++i) {
                s.left[i] = audio[i * 2];
                s.right[i] = audio[i * 2 + 1];
                s.mono[i] = (s.left[i] + s.right[i]) * .5f;
                wav.writeFloat(s.left[i]);
                wav.writeFloat(s.right[i]);
            }
            captured.bytes = juce::MemoryBlock(wav.getData(), wav.getDataSize());
            captured.beats = beats;
            captured.offset = offset;
            captured.name = "Bounce " + juce::String(int(beats / 4)) + " mesures.wav";
            message =
                "Bounce termine -> piste " + juce::String(target + 1) + " / bouton Couper synthe disponible";
        } catch (const std::bad_alloc&) {
            captured = {};
            message = "Bounce abandonne : memoire insuffisante.";
        }
    } else {
        switch (result) {
            case B::Stopped:
                message = "Bounce annule : sequence arretee.";
                break;
            case B::TempoChanged:
                message = "Bounce annule : tempo modifie.";
                break;
            case B::Muted:
                message = "Bounce annule : synthe coupe.";
                break;
            case B::Interrupted:
                message = "Bounce annule : audio ou transport reinitialise.";
                break;
            default:
                message = "Bounce annule.";
                break;
        }
    }
    {
        const juce::ScopedLock lock(getCallbackLock());
        const juce::ScopedLock files(loopFileLock);
        if (generation != bounceGeneration.load())
            return;
        if (captured.sample && target >= 0) {
            if (bounceReplacing || !loopFiles[size_t(target)].sample) {
                captured.construction = std::move(bounceConstruction);
                retired = std::move(loopFiles[size_t(target)]);
                loopPlayer.set(target, nullptr, false, false);
                loopFiles[size_t(target)] = std::move(captured);
                replaced = bounceReplacing;
                if (freezeAfterBounce)
                    muteLiveRack(bounceLiveRack.load());
            } else
                message = "Bounce abandonne : piste occupee (aucun ecrasement).";
        }
        lastBounce = message;
        bounceReserved.store(-1);
        bounceConstruction = {};
        bounceReplacing = false;
        freezeAfterBounce = false;
    }
    if (replaced)
        completeBounceEdit(target);
    // audio and any uncommitted sample are destroyed after releasing the audio lock.
}
