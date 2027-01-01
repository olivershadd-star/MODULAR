#pragma once
#include "../src/KinetaktSequence.h"
// Message-thread data copy only. Timing, rendering and the serialized format remain unchanged.
namespace modular_variants {
inline bool copyTrackScene(const lab::TrigScene& source, lab::TrigScene& target, int lane) {
    if (source.count > lab::TrigSceneLocks || target.count > lab::TrigSceneLocks)
        return false;
    lab::TrigScene next;
    for (int i = 0; i < target.count; ++i)
        if (target.locks[size_t(i)].track != lane)
            next.locks[size_t(next.count++)] = target.locks[size_t(i)];
    for (int i = 0; i < source.count; ++i)
        if (source.locks[size_t(i)].track == lane) {
            if (next.count >= lab::TrigSceneLocks)
                return false;
            next.locks[size_t(next.count++)] = source.locks[size_t(i)];
        }
    target = next;
    return true;
}
inline bool copyTrackSequence(const anks::kinetakt::Project& source,
                              anks::kinetakt::Project& target, int lane) {
    if (lane < 0 || lane >= anks::kinetakt::audioTracks || source.sequence < 0
        || source.sequence >= lab::Sequences || target.sequence < 0 || target.sequence >= lab::Sequences
        || (source.enabled && !target.enabled))
        return false;
    const auto& from = source.patterns[size_t(source.sequence)];
    auto& to = target.patterns[size_t(target.sequence)];
    auto scenes = to.scenes;
    for (int i = 0; i < lab::TrigScenes; ++i) {
        const auto incoming = source.enabled ? from.scenes[size_t(i)] : lab::TrigScene{};
        if (!copyTrackScene(incoming, scenes[size_t(i)], lane))
            return false;
    }
    to.tracks[size_t(lane)] = source.enabled ? from.tracks[size_t(lane)] : lab::TrigTrack{};
    to.scenes = scenes;
    target.edits[size_t(lane)] = source.edits[size_t(lane)];
    return true;
}
}
