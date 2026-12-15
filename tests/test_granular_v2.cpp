#include "Engine.h"
#include <memory>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <new>

namespace {
std::atomic<bool> countAllocations{false};
std::atomic<size_t> allocations{0};
int failures = 0;
void check(bool good, const char* message) {
    if (!good) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}
using anks::GranularV2;
using anks::RackParameters;
using anks::Stereo;
constexpr double tau = 6.2831853071795864769;
RackParameters basic() {
    RackParameters p;
    p.grainMode = 1;
    p.grainSize = .08;
    p.density = 64;
    p.position = 0;
    p.scatter = 0;
    p.pitch = 0;
    p.grainWidth = 0;
    p.grainScan = 1;
    p.grainSoftness = 1;
    return p;
}
bool finite(Stereo x) {
    return std::isfinite(x.left) && std::isfinite(x.right) && std::abs(x.left) <= 16 &&
           std::abs(x.right) <= 16;
}
void startupAndCausality(double rate) {
    GranularV2 g;
    auto p = basic();
    g.prepare(rate);
    g.configure(p, true);
    double earlyEnergy = 0, error = 0;
    for (int i = 0; i < int(rate * .4); ++i) {
        const double ramp = .1 + .6 * i / rate;
        const Stereo x = g.next({ramp, ramp});
        if (i < int(rate * .02))
            earlyEnergy += x.left * x.left;
        if (i > int(rate * .2))
            error = std::max(error, std::abs(x.left - (.1 + .6 * (i - 1) / rate)));
        check(finite(x), "startup output finite");
    }
    check(earlyEnergy > .001, "audible startup before nominal 80ms grain is captured");
    check(error < 1e-6, "forward zero-lookback tracks fresh input, never a repeated startup fragment");
    for (bool reverse : {false, true}) {
        g.reset();
        p.pitch = 24;
        p.grainReverse = reverse;
        g.configure(p, true);
        double energy = 0;
        for (int i = 0; i < int(rate * .04); ++i) {
            auto x = g.next({.25, .25});
            energy += x.left * x.left;
        }
        check(energy > .01, "pitched/reverse startup adapts grain length without nominal-length silence");
    }
    g.reset();
    p = basic();
    g.configure(p, true);
    double leaked = 0;
    for (int i = 0; i < int(rate * .15); ++i)
        leaked += std::abs(g.next({}).left);
    check(leaked == 0, "O(1) reset never exposes stale ring samples");
}
void stereoAndWidth(double rate) {
    auto p = basic();
    p.grainWidth = 0;
    GranularV2 mono, side, wide, antiphase;
    for (auto* g : {&mono, &side, &wide, &antiphase})
        g->prepare(rate);
    mono.configure(p, true);
    side.configure(p, true);
    antiphase.configure(p, true);
    p.grainWidth = 1;
    wide.configure(p, true);
    double monoError = 0, sideLeak = 0, width = 0, antiError = 0, signal = 0;
    for (int i = 0; i < int(rate * .4); ++i) {
        const double wave = .3 * std::sin(tau * 311 * i / rate);
        const auto m = mono.next({wave, wave}), s = side.next({wave, 0});
        const auto w = wide.next({wave, wave}), a = antiphase.next({wave, -wave});
        monoError = std::max(monoError, std::abs(m.left - m.right));
        sideLeak += std::abs(s.right);
        width += (w.left - w.right) * (w.left - w.right);
        antiError += std::abs(a.left + a.right);
        signal += s.left * s.left;
    }
    check(monoError < 1e-12, "width zero is mono compatible");
    check(sideLeak == 0 && signal > 1, "stereo source is not collapsed or crossfed");
    check(antiError < 1e-9, "antiphase stereo is preserved");
    check(width > .1, "width creates a stereo cloud from mono input");
}
void freezeAndTail(double rate) {
    auto p = basic();
    p.position = .03;
    p.grainSize = .12;
    GranularV2 a, b;
    a.prepare(rate);
    b.prepare(rate);
    a.configure(p, true);
    b.configure(p, true);
    for (int i = 0; i < int(rate * .4); ++i) {
        Stereo x{.2 * std::sin(tau * 233 * i / rate), .3 * std::cos(tau * 419 * i / rate)};
        a.next(x);
        b.next(x);
    }
    const auto captured = a.capturedSamples();
    p.grainFreeze = true;
    a.configure(p);
    b.configure(p);
    double different = 0, energy = 0;
    for (int i = 0; i < int(rate * .2); ++i) {
        const auto x = a.next({1, 0}), y = b.next({0, -1});
        different += std::abs(x.left - y.left) + std::abs(x.right - y.right);
        energy += x.left * x.left + x.right * x.right;
    }
    check(different == 0 && energy > 1, "freeze isolates captured stereo from subsequent input");
    check(a.capturedSamples() == captured, "freeze stops writing history");
    check(a.activeGrainCount() > 0, "freeze has overlapping grains before note off");
    a.setGate(false);
    double tailEnergy = 0, finalEnergy = 0;
    for (int i = 0; i < int(rate * .16); ++i) {
        const auto x = a.next({});
        if (i < int(rate * .03))
            tailEnergy += x.left * x.left + x.right * x.right;
        if (i > int(rate * .14))
            finalEnergy += std::abs(x.left) + std::abs(x.right);
    }
    check(tailEnergy > .01, "note off preserves existing frozen grain tails");
    check(a.activeGrainCount() == 0 && finalEnergy == 0,
          "note off prevents fresh frozen grains and tail ends");
    a.setGate(true);
    a.next({});
    a.next({});
    check(a.activeGrainCount() == 1, "frozen gate resumes without a burst of overdue grain births");
    // Live tails must drain even when the source scanner has moved backwards.
    for (double scan : {1., -2.}) {
        a.reset();
        p = basic();
        p.position = .04;
        p.grainScan = scan;
        p.grainSize = .06;
        a.configure(p, true);
        for (int i = 0; i < int(rate * .3); ++i)
            a.next({.4, .2});
        a.setGate(false);
        const int silence = int(rate * (GranularV2::maximumTailSeconds(p) + .03));
        double remaining = 0;
        for (int i = 0; i < silence; ++i) {
            const auto x = a.next({});
            if (i > silence - int(rate * .01))
                remaining += std::abs(x.left) + std::abs(x.right);
        }
        check(remaining == 0, "declared live tail includes history/scanner playback");
    }
}
void reverseWindowsAndScan(double rate) {
    auto p = basic();
    p.grainSize = .08;
    p.density = 1;
    p.position = .02;
    p.grainSoftness = 0;
    p.grainWindow = 2;
    GranularV2 forward, reverse;
    forward.prepare(rate);
    reverse.prepare(rate);
    forward.configure(p, true);
    reverse.configure(p, true);
    for (int i = 0; i < int(rate * .5); ++i) {
        const Stereo x{double(i) / rate, double(i) / rate};
        forward.next(x);
        reverse.next(x);
    }
    p.grainFreeze = true;
    forward.configure(p);
    p.grainReverse = true;
    reverse.configure(p);
    Stereo fa{}, fb{}, ra{}, rb{};
    for (int i = 0; i <= int(rate * .06); ++i) {
        const auto f = forward.next({}), r = reverse.next({});
        if (i == int(rate * .01)) {
            fa = f;
            ra = r;
        }
        if (i == int(rate * .06)) {
            fb = f;
            rb = r;
        }
    }
    check(fb.left > fa.left + .04, "forward grain traverses recorded ramp forwards");
    check(rb.left < ra.left - .04, "reverse grain traverses recorded ramp backwards");
    std::array<double, 3> energies{};
    for (int shape = 0; shape < 3; ++shape) {
        forward.reset();
        p = basic();
        p.density = 4;
        p.grainSize = .2;
        p.grainWindow = shape;
        forward.configure(p, true);
        for (int i = 0; i < int(rate * .9); ++i) {
            const auto x = forward.next({.5, .5});
            energies[size_t(shape)] += x.left * x.left;
        }
    }
    check(std::abs(energies[0] - energies[1]) > rate * .001 &&
              std::abs(energies[1] - energies[2]) > rate * .001,
          "three windows produce distinct envelopes");
    // A negative scan must differ from zero, rather than silently clamp to it.
    forward.reset();
    reverse.reset();
    p = basic();
    p.grainSize = .03;
    p.density = 80;
    forward.configure(p, true);
    reverse.configure(p, true);
    for (int i = 0; i < int(rate); ++i) {
        const Stereo x{double(i) / rate, 0};
        forward.next(x);
        reverse.next(x);
    }
    p.grainFreeze = true;
    p.grainScan = 0;
    forward.configure(p, true);
    p.grainScan = -1;
    reverse.configure(p, true);
    double signedDifference = 0;
    for (int i = 0; i < int(rate * .15); ++i) {
        signedDifference += std::abs(forward.next({}).left - reverse.next({}).left);
    }
    check(signedDifference > rate * .001,
          "negative source scan remains available across the signed control range");
}
void modesAndPool(double rate) {
    auto p = basic();
    p.grainMode = 3;
    p.grainSize = .005;
    p.density = 20;
    GranularV2 g;
    g.prepare(rate);
    constexpr double start = .01;
    g.configure(p, 120, start, true);
    std::array<int, 16> births{};
    int birthsCount = 0, previous = 0;
    for (int i = 0; i < int(rate * .3); ++i) {
        if (i % 256 == 0 && i != 0)
            g.configure(p, 120, start + double(i) * 2 / rate);
        if (i % 256 == 127) {
            p.pitch = i % 2 ? 3 : -3;
            g.configure(p, 120, start + double((i / 256) * 256) * 2 / rate, false, false);
        }
        g.next({.2, .2});
        const int active = g.activeGrainCount();
        if (active > previous && birthsCount < int(births.size()))
            births[size_t(birthsCount++)] = i;
        previous = active;
    }
    const double period = rate / 24.;
    check(birthsCount > 4, "tempo sync creates its selected grain cadence");
    if (birthsCount > 0) {
        check(std::abs(births[0] - (.08333333333333333 - start) * rate / 2) <= 2,
              "sync first grain aligns with host PPQ rather than block boundaries");
        for (int i = 1; i < birthsCount; ++i)
            check(std::abs(births[size_t(i)] - births[size_t(i - 1)] - period) <= 2,
                  "sync cadence stays stable across configure blocks");
    }
    g.reset();
    p = basic();
    p.grainMode = 3;
    p.grainSize = .5;
    p.density = 128;
    g.configure(p, 120, start, true);
    int firstDenseBirth = -1;
    for (int i = 0; i < int(rate * .08); ++i) {
        g.next({.2, .2});
        if (g.activeGrainCount() > 0 && firstDenseBirth < 0)
            firstDenseBirth = i;
    }
    check(std::abs(firstDenseBirth - (.0625 - start) * rate / 2) <= 2,
          "Sync pool cap selects a slower musical subdivision and preserves PPQ alignment");
    for (int mode : {1, 2, 3}) {
        g.reset();
        p = basic();
        p.grainMode = mode;
        p.grainSize = .5;
        p.density = 128;
        p.scatter = 1;
        p.pitch = -24;
        p.position = 1.5;
        g.configure(p, 90, 0, true);
        int maximum = 0;
        for (int i = 0; i < int(rate * 2.4); ++i) {
            const auto x = g.next({.3 * std::sin(tau * 83 * i / rate), -.2});
            maximum = std::max(maximum, g.activeGrainCount());
            check(finite(x), "full-ring/pool render finite");
        }
        check(maximum <= 16 && maximum > 4, "all modes keep a fixed bounded overlapping grain pool");
        if (mode == 1)
            check(maximum == 16, "dense Live cloud reaches the 16-grain pool without growth");
    }
}
void fullRingCausality(double rate) {
    for (bool reverse : {false, true})
        for (double pitch : {-24., 0., 24.}) {
            GranularV2 g;
            auto p = basic();
            p.grainReverse = reverse;
            p.pitch = pitch;
            p.grainSize = .5;
            p.position = 1.5;
            p.density = 128;
            g.prepare(rate);
            g.configure(p, true);
            double maximumError = 0;
            for (int i = 0; i < int(rate * 2.8); ++i) {
                const auto x = g.next({.3, -.2});
                if (i > int(rate * 2.3)) {
                    maximumError = std::max({maximumError, std::abs(x.left - .3), std::abs(x.right + .2)});
                }
            }
            if (maximumError >= 1e-6)
                std::cerr << "ring case rate=" << rate << " reverse=" << reverse << " pitch=" << pitch
                          << " error=" << maximumError << "\n";
            check(maximumError < 1e-6,
                  "complete live trajectories remain in valid history across ring overwrite");
        }
}
void reverseTailLifetime(double rate) {
    // A reverse grain falls behind the moving write head by both its age and
    // its backwards travel. Exercise real audio after a long, steady source.
    for (double pitch : {-24., 0., 24.}) {
        GranularV2 g;
        auto p = basic();
        p.type = 4;
        p.grainReverse = true;
        p.grainSize = .5;
        p.density = 64;
        p.pitch = pitch;
        p.mix = 1;
        g.prepare(rate);
        g.configure(p, 120, 0, true);
        for (int i = 0; i < int(rate * 2.5); ++i)
            g.next({.2, .2});
        g.setGate(false);
        const double declared = GranularV2::maximumTailSeconds(p);
        double afterOldCut = 0, afterDeclared = 0;
        for (int i = 0; i < int(rate * (declared + .15)); ++i) {
            const auto y = g.next({});
            if (i > int(rate * .55))
                afterOldCut += y.left * y.left;
            if (i > int(rate * declared))
                afterDeclared += y.left * y.left + y.right * y.right;
        }
        if (pitch <= 0)
            check(afterOldCut > .001,
                  "reverse source contains useful audio beyond the former 550ms lifetime");
        check(afterDeclared == 0,
              "reverse tail estimate includes every remaining audible grain at all pitches");
    }
}
void reverseEngineLifetime() {
    constexpr double rate = 48000;
    auto normal = std::make_unique<anks::Engine>();
    auto reference = std::make_unique<anks::Engine>();
    anks::Sample sample;
    sample.rate = rate;
    sample.mono.assign(480, .2f);
    anks::Parameters p;
    p.rack.enabled = true;
    p.useSample = true;
    p.loop = true;
    p.attack = 0;
    p.release = .001;
    p.root = 60;
    p.polyphony = 1;
    p.inputDb = p.outputDb = 0;
    auto& grains = p.rack.modules[0];
    grains = basic();
    grains.type = 4;
    grains.grainReverse = true;
    grains.grainSize = .5;
    grains.density = 64;
    grains.mix = 1;
    normal->parameters = reference->parameters = p;
    // A completely dry delay preserves the reference audio but declares a
    // longer voice lifetime, exposing truncation by the granular tail estimate.
    auto& dry = reference->parameters.rack.modules[7];
    dry.type = 5;
    dry.mix = 0;
    dry.level = 0;
    dry.time = 2;
    dry.feedback = 0;
    normal->sample = reference->sample = &sample;
    normal->prepare(rate);
    reference->prepare(rate);
    normal->noteOn(60, 1, 1);
    reference->noteOn(60, 1, 1);
    double difference = 0, referenceAfterOldCut = 0, missedEnergy = 0;
    for (int i = 0; i < int(rate * 2.5); ++i) {
        if (i % 128 == 0) {
            normal->beginBlock();
            reference->beginBlock();
        }
        const auto a = normal->nextStereo(), b = reference->nextStereo();
        difference = std::max({difference, std::abs(a.left - b.left), std::abs(a.right - b.right)});
    }
    normal->noteOff(60, 1);
    reference->noteOff(60, 1);
    for (int i = 0; i < int(rate * 1.5); ++i) {
        if (i % 128 == 0) {
            normal->beginBlock();
            reference->beginBlock();
        }
        const auto a = normal->nextStereo(), b = reference->nextStereo();
        difference = std::max({difference, std::abs(a.left - b.left), std::abs(a.right - b.right)});
        if (i > int(rate * .56))
            referenceAfterOldCut += b.left * b.left;
        if (normal->activeVoices() == 0)
            missedEnergy += b.left * b.left + b.right * b.right;
    }
    check(referenceAfterOldCut > 1,
          "reverse engine reference has audible material after the old voice cutoff");
    check(difference < 1e-10 && missedEnergy == 0,
          "reverse voice lifetime preserves the complete reference tail and its fade");
    check(normal->activeVoices() == 0, "reverse voice still retires after its finite tail");
}
void wrapperRouting() {
    constexpr double rate = 48000;
    auto module = std::make_unique<anks::StereoRackModule>();
    module->prepare(rate);
    auto p = basic();
    p.type = 4;
    p.mix = 0;
    p.level = -6;
    module->configure(p, 220, 120, 0, true);
    auto x = module->next({.2, -.3});
    const double level = std::pow(10., -6. / 20);
    check(std::abs(x.left - .2 * level) < 1e-12 && std::abs(x.right + .3 * level) < 1e-12,
          "wrapper applies module level even at dry mix");
    p.on = false;
    module->configure(p, 220, 120, 0);
    for (int i = 0; i < int(rate * .2); ++i)
        x = module->next({.2, -.3});
    check(x.left == .2 && x.right == -.3, "OFF wrapper settles to exact unscaled dry stereo");
    p.on = true;
    p.level = 0;
    p.mix = 1;
    module->configure(p, 220, 120, 0);
    double leak = 0;
    for (int i = 0; i < int(rate * .2); ++i) {
        x = module->next({});
        leak += std::abs(x.left) + std::abs(x.right);
    }
    check(leak == 0, "OFF-to-ON wake invalidates stale captured history");
    p.grainMode = 0;
    p.mix = 0;
    module->configure(p, 220, 120, 0);
    for (int i = 0; i < int(rate * .2); ++i)
        x = module->next({.2, -.3});
    check(std::abs(x.left - .2) < 1e-12 && std::abs(x.right + .3) < 1e-12,
          "Classic mode still routes to its dry legacy path");
    p.mix = 1;
    module->configure(p, 220, 120, 0);
    for (int i = 0; i < int(rate * .5); ++i)
        module->next({.5, .25});
    p.grainMode = 1;
    module->configure(p, 220, 120, 0);
    for (int i = 0; i < int(rate * .15); ++i)
        module->next({});
    p.grainMode = 0;
    module->configure(p, 220, 120, 0);
    double oldClassicLeak = 0;
    for (int i = 0; i < int(rate * .2); ++i) {
        x = module->next({});
        oldClassicLeak += std::abs(x.left) + std::abs(x.right);
    }
    check(oldClassicLeak == 0, "Classic to V2 to Classic does not resurrect old captured sound");
    p.grainMode = 1;
    module->configure(p, 220, 120, 0);
    bool valid = true;
    allocations = 0;
    countAllocations = true;
    for (int i = 0; i < 8192; ++i) {
        if (i % 256 == 0) {
            p.on = i % 1024 != 0;
            module->configure(p, 220, 120, double(i) * 2 / rate);
        }
        module->setGate(i < 4096);
        valid = valid && finite(module->next({.1, -.2}));
    }
    countAllocations = false;
    check(valid && allocations == 0,
          "wrapper configure/gate/bypass/wake render is allocation-free and bounded");
}
void boundsAndRealtime() {
    GranularV2 g;
    g.prepare(48000);
    auto p = basic();
    g.configure(p, true);
    const auto start = std::chrono::steady_clock::now();
    allocations = 0;
    countAllocations = true;
    bool valid = true;
    for (int block = 0; block < 1000; ++block) {
        p.grainSize = block % 2 ? std::numeric_limits<double>::quiet_NaN() : 1e9;
        p.density = block % 3 ? 1e9 : -1e9;
        p.position = -1e9;
        p.pitch = block % 2 ? 1e9 : -1e9;
        p.scatter = 1e9;
        p.grainWidth = -1e9;
        p.grainScan = -2;
        p.grainSoftness = std::numeric_limits<double>::infinity();
        p.grainMode = block % 3 + 1;
        p.grainWindow = block % 8 - 3;
        p.grainReverse = block % 2;
        p.grainFreeze = block % 17 == 0;
        if (block % 127 == 0)
            g.reset();
        g.configure(p, block % 5 ? 120 : std::numeric_limits<double>::quiet_NaN(), double(block) / 100);
        g.setGate(block % 9 != 0);
        for (int i = 0; i < 128; ++i) {
            const auto x = g.next({i % 7 ? .3 : std::numeric_limits<double>::quiet_NaN(),
                                   i % 11 ? -.2 : std::numeric_limits<double>::infinity()});
            valid = valid && finite(x) && g.activeGrainCount() <= 16;
        }
    }
    countAllocations = false;
    const auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    check(valid, "extreme/nonfinite parameters, source and mode transitions stay bounded");
    check(allocations == 0, "configure, next, setGate and reset allocate nothing");
    check(std::isfinite(GranularV2::maximumTailSeconds(p)), "tail estimate sanitizes invalid controls");
    std::cout << "128000 transition samples in " << elapsed * 1000 << " ms; audio allocations " << allocations
              << '\n';
}
} // namespace
void* operator new(std::size_t n) {
    if (countAllocations)
        ++allocations;
    if (void* p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t n) {
    return ::operator new(n);
}
void operator delete(void* p) noexcept {
    std::free(p);
}
void operator delete[](void* p) noexcept {
    std::free(p);
}
void operator delete(void* p, std::size_t) noexcept {
    std::free(p);
}
void operator delete[](void* p, std::size_t) noexcept {
    std::free(p);
}
int main() {
    for (double rate : {44100., 48000., 96000.}) {
        startupAndCausality(rate);
        stereoAndWidth(rate);
        freezeAndTail(rate);
        reverseWindowsAndScan(rate);
        modesAndPool(rate);
        fullRingCausality(rate);
        reverseTailLifetime(rate);
        std::cout << "Granular V2 checks at " << rate << " Hz complete\n";
    }
    wrapperRouting();
    reverseEngineLifetime();
    boundsAndRealtime();
    if (failures) {
        std::cerr << failures << " granular checks failed\n";
        return 1;
    }
    std::cout << "Granular V2: all checks passed\n";
}
