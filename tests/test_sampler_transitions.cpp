#include "LoopSync.h"
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
using namespace anks;
static bool tracking = false;
static size_t allocations = 0;
void* operator new(size_t size) {
    if (tracking)
        ++allocations;
    if (auto* p = std::malloc(size ? size : 1))
        return p;
    throw std::bad_alloc();
}
void* operator new[](size_t size) { return ::operator new(size); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }
void operator delete[](void* p, size_t) noexcept { std::free(p); }

void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
Sample fixture(double rate) {
    Sample sample;
    sample.rate = rate;
    const int frames = int(rate);
    for (int i = 0; i < frames; ++i) {
        const auto left = float(.2 * std::sin(i * .031));
        const auto right = float(.13 * std::cos(i * .019));
        sample.mono.push_back((left + right) * .5f);
        sample.left.push_back(left);
        sample.right.push_back(right);
    }
    return sample;
}
void start(performance::Loops& loops, const Sample& sample, bool sync) {
    loops.prepare(sample.rate);
    loops.set(0, &sample, false, false, 2);
    loops.sequence(0, true, sync, false, true);
    loops.clock(120, 0);
    loops.trigger(0, 127, 1);
}
void warm(performance::Loops& a, performance::Loops& b, int frames) {
    for (int i = 0; i < frames; ++i) {
        a.next(true);
        b.next(true);
    }
}
void checkMovingOutgoing(bool sync, bool region, double rate) {
    const auto sample = fixture(rate);
    performance::Loops actual, old;
    start(actual, sample, sync);
    start(old, sample, sync);
    const int frames = int(rate / 8);
    warm(actual, old, frames);
    if (region)
        actual.sequenceParameter(0, 1, .5);
    actual.trigger(0, 127, 2);
    const int length = std::max(16, int(rate * .002));
    for (int i = 0; i <= length; ++i) {
        const auto prior = old.next(true);
        const auto y = actual.next(true);
        const size_t index = size_t((region ? int(rate) / 2 : 0) + i);
        const double edge = sync ? 1 : std::min(1., (i + 1) / (rate * .002));
        const double gain = 1 - std::exp(-(frames + i + 1) / (rate * .01));
        const double weight = double(std::max(0, length - i)) / length;
        const double left = prior.left * weight + sample.left[index] * edge * gain * (1 - weight);
        const double right = prior.right * weight + sample.right[index] * edge * gain * (1 - weight);
        check(std::abs(y.left - left) < 1e-8 && std::abs(y.right - right) < 1e-8,
              "retrigger froze or replaced the outgoing reader instead of continuing it");
    }
}
void checkPitchSnapshot(bool sync) {
    const auto sample = fixture(48000);
    performance::Loops actual, old;
    start(actual, sample, sync);
    start(old, sample, sync);
    warm(actual, old, 6000);
    actual.sequenceParameter(0, 0, .75);
    actual.sequenceParameter(0, 1, .4);
    actual.trigger(0, 127, 2, 67);
    const auto a = actual.next(true), b = old.next(true);
    check(std::abs(a.left - b.left) < 1e-8 && std::abs(a.right - b.right) < 1e-8,
          "outgoing reader inherited the new region, pitch or note");
}
void checkDenseRetriggers(bool sync) {
    const auto sample = fixture(48000);
    performance::Loops loops, reference;
    start(loops, sample, sync);
    start(reference, sample, sync);
    warm(loops, reference, 6000);
    Stereo previous;
    double jump = 0;
    tracking = true;
    for (int i = 0; i < 2400; ++i) {
        if (i % 7 == 0) {
            loops.sequenceParameter(0, 1, i % 2 ? .4 : .2);
            loops.trigger(0, 90 + i % 30, i + 2);
        }
        const auto y = loops.next(true);
        check(std::isfinite(y.left) && std::isfinite(y.right)
                  && std::abs(y.left) < 1 && std::abs(y.right) < 1, "dense retrigger became unstable");
        if (i > 0)
            jump = std::max({jump, std::abs(y.left - previous.left), std::abs(y.right - previous.right)});
        previous = y;
    }
    tracking = false;
    check(jump < .04, "overlapping retriggers broke continuity");
    check(allocations == 0, "transition allocated in audio processing");
}
void checkRepeatedHighPitch(bool sync) {
    const auto sample = fixture(48000);
    performance::Loops loops, reference;
    start(loops, sample, sync);
    start(reference, sample, sync);
    warm(loops, reference, 6000);
    loops.sequenceParameter(0, 0, 1);
    for (int i = 0; i < 96000; ++i) {
        if (i % 7 == 0)
            loops.trigger(0, 127, i + 2);
        const auto y = loops.next(true);
        check(std::abs(y.left) < .5 && std::abs(y.right) < .5,
              "repeated high-pitch triggers accumulated a stationary correction");
    }
}
void checkTransitionCleanup() {
    auto sample = std::make_unique<Sample>(fixture(48000));
    const auto refreshed = fixture(48000);
    auto replacement = fixture(48000);
    replacement.mono.assign(48000, 0);
    replacement.left.assign(48000, 0);
    replacement.right.assign(48000, 0);
    performance::Loops loops, reference;
    start(loops, *sample, false);
    start(reference, *sample, false);
    warm(loops, reference, 6000);
    loops.trigger(0, 127, 2);
    loops.next(true);
    loops.set(0, &replacement, false, false, 2);
    sample.reset();
    for (int i = 0; i < 200; ++i)
        check(loops.next(true).left == 0, "old sample leaked after replacement");
    loops.set(0, &refreshed, false, false, 2);
    loops.trigger(0, 127, 3);
    for (int i = 0; i < 1000; ++i)
        loops.next(true);
    loops.trigger(0, 127, 4);
    loops.reset();
    for (int i = 0; i < 200; ++i)
        check(loops.next(true).left == 0, "transition survived reset");
}
void checkBlockClock(double rate, double bpm) {
    const auto sample = fixture(48000);
    const double beats = bpm / 60;
    performance::Loops a, b;
    a.prepare(rate);
    b.prepare(rate);
    a.set(0, &sample, false, false, beats);
    b.set(0, &sample, false, false, beats);
    for (int i = 0; i < int(rate * 3); ++i) {
        const double position = i * bpm / (60 * rate);
        if (i % 64 == 0)
            a.clock(bpm, position);
        if (i % 1024 == 0)
            b.clock(bpm, position);
        const auto x = a.next(true), y = b.next(true);
        check(std::abs(x.left - y.left) < 1e-8 && std::abs(x.right - y.right) < 1e-8,
              "native playback phase depends on host block size");
    }
}
void checkBoundedStretchReader() {
    const auto sample = fixture(48000);
    for (const int phase : {0, 240, 900})
        for (const int frames : {700, 900, 950, 960, 1100}) {
            performance::SyncLoop full;
            full.prepare(48000, nullptr, phase);
            full.set(&sample, 2);
            full.region(.1, .9, 7);
            for (int i = 0; i < frames; ++i)
                full.next(i * 125. / (60 * 48000), 125);
            auto bounded = full;
            for (int i = 0; i < 96; ++i) {
                const double beat = (frames + i) * 125. / (60 * 48000);
                const auto a = full.next(beat, 125), b = bounded.next(beat, 125, 96 - i);
                check(a.left == b.left && a.right == b.right,
                      "skipping unreachable grain preparation changed the outgoing audio");
            }
        }
}
void checkShortIncoming() {
    const auto sample = fixture(48000);
    performance::Loops loops, old;
    start(loops, sample, false);
    start(old, sample, false);
    warm(loops, old, 6000);
    loops.sequenceParameter(0, 2, .001);
    loops.trigger(0, 127, 2);
    double energy = 0;
    for (int i = 0; i < 96; ++i) {
        const auto y = loops.next(true);
        if (i > 50)
            energy += std::abs(y.left);
    }
    check(energy > .1, "short incoming region cut off the outgoing fade");
    for (int i = 0; i < 128; ++i)
        check(loops.next(true).left == 0, "expired outgoing voice kept playing");
}
int main() {
    try {
        for (const double rate : {44100., 48000., 96000.})
            for (const bool sync : {false, true})
                for (const bool region : {false, true})
                    checkMovingOutgoing(sync, region, rate);
        checkPitchSnapshot(false);
        checkPitchSnapshot(true);
        checkDenseRetriggers(false);
        checkDenseRetriggers(true);
        checkRepeatedHighPitch(false);
        checkRepeatedHighPitch(true);
        checkTransitionCleanup();
        checkShortIncoming();
        checkBoundedStretchReader();
        for (const double rate : {44100., 48000.})
            for (const double bpm : {100., 125., 160.})
                checkBlockClock(rate, bpm);
        std::cout << "PASS: moving stereo outgoing reader, regions, pitch snapshots and sample rates\n";
        return 0;
    } catch (const std::exception& e) {
        tracking = false;
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
