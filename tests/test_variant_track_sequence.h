#pragma once
#include "../plugin/VariantTrackSequence.h"
#include <stdexcept>
void trackRequire(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
void checkVariantTrackSequence() {
    auto source = std::make_unique<Project>();
    auto target = std::make_unique<Project>();
    source->enabled = target->enabled = true;
    source->sequence = 3;
    target->sequence = 5;
    auto& from = source->patterns[3];
    auto& to = target->patterns[5];
    from.tracks[1].steps[0].note = 67;
    from.tracks[1].steps[0].micro = 4;
    from.scenes[0].count = 1;
    from.scenes[0].locks[0] = {1, lab::TrigPitch, 650};
    source->edits[1].start = .2;
    to.tracks[0].steps[0].note = 40;
    to.scenes[0].count = 2;
    to.scenes[0].locks[0] = {4, lab::TrigPan, 300};
    to.scenes[0].locks[1] = {1, lab::TrigPitch, 100};
    to.swing = 62;
    target->patterns[2].tracks[1].steps[0].note = 48;
    trackRequire(modular_variants::copyTrackSequence(*source, *target, 1), "track copy failed");
    trackRequire(to.tracks[1].steps[0].note == 67 && to.tracks[1].steps[0].micro == 4
                     && target->edits[1].start == .2, "track events or region lost");
    trackRequire(to.tracks[0].steps[0].note == 40 && to.swing == 62
                     && target->patterns[2].tracks[1].steps[0].note == 48, "other material changed");
    trackRequire(to.scenes[0].count == 2 && to.scenes[0].locks[0].track == 4
                     && to.scenes[0].locks[1].value == 650, "scene locks leaked or were lost");
}
void checkVariantTrackCapacity() {
    auto source = std::make_unique<Project>();
    auto target = std::make_unique<Project>();
    source->enabled = target->enabled = true;
    auto& scene = target->patterns[0].scenes[0];
    scene.count = lab::TrigSceneLocks;
    for (int i = 0; i < lab::TrigSceneLocks; ++i)
        scene.locks[size_t(i)] = {uint8_t(2 + i / lab::TrigParamCount),
                                 uint8_t(i % lab::TrigParamCount), 100};
    source->patterns[0].scenes[0].count = 1;
    source->patterns[0].scenes[0].locks[0] = {1, lab::TrigPitch, 200};
    target->patterns[0].tracks[1].steps[0].note = 50;
    source->patterns[0].tracks[1].steps[0].note = 70;
    trackRequire(!modular_variants::copyTrackSequence(*source, *target, 1), "scene overflow accepted");
    trackRequire(target->patterns[0].tracks[1].steps[0].note == 50, "overflow partially committed");
    target->enabled = false;
    trackRequire(!modular_variants::copyTrackSequence(*source, *target, 1), "global mode was changed");
    source->enabled = false;
    trackRequire(modular_variants::copyTrackSequence(*source, *target, 1), "free loop copy rejected");
    trackRequire(!modular_variants::copyTrackSequence(*source, *target, 15), "synth track copied as audio");
}
