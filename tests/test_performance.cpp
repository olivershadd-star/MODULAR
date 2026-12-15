#include "Engine.h"
#include "PerformanceCore.h"
#include <iostream>
#include <stdexcept>
static bool tracking = false;
static size_t allocs = 0;
void* operator new(size_t n) {
    if (tracking)
        ++allocs;
    if (auto* p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void* operator new[](size_t n) {
    return ::operator new(n);
}
void operator delete(void* p) noexcept {
    std::free(p);
}
void operator delete[](void* p) noexcept {
    std::free(p);
}
void operator delete(void* p, size_t) noexcept {
    std::free(p);
}
void operator delete[](void* p, size_t) noexcept {
    std::free(p);
}
void check(bool b, const char* s) {
    if (!b)
        throw std::runtime_error(s);
}
int main() {
    try {
        anks::performance::Macro m;
        m.module = 0;
        m.mode = 1;
        check(std::abs(m.evaluate(1, 0, 0, true)) < 1e-6 && std::abs(m.evaluate(1, 2, 1, true) - 1) < 1e-6,
              "LFO sync");
        m.mode = 0;
        m.record = true;
        for (int n = 0; n <= 1024; ++n)
            m.evaluate(double(n) / 1024, 4. * n / 1024, 2. * n / 1024, true);
        check(m.hasCurve && !m.recording, "one cycle record");
        check(m.evaluate(0, 1, 1, true) > .2 && m.evaluate(0, 1, 1, true) < .3, "curve replay");
        m.clear();
        check(!m.hasCurve, "clear");
        anks::RackConfig emptyFx;
        emptyFx.modules[0].type = 24;
        check(anks::rackTailSeconds(emptyFx) == anks::rackTailSeconds(anks::RackConfig{}),
              "empty FX reserves a tail");
        anks::Sample s;
        s.rate = 48000;
        s.mono.assign(4800, .25f);
        anks::performance::Loops loops;
        loops.prepare(48000);
        loops.set(0, &s, false, false);
        for (int n = 0; n < 20000; ++n)
            loops.next(true);
        check(loops.next(true).left > .24, "loop playback");
        loops.set(1, &s, false, true);
        loops.set(0, &s, false, false);
        for (int n = 0; n < 20000; ++n)
            loops.next(true);
        check(std::abs(loops.next(true).left - .25) < 1e-5, "solo");
        for (int n = 0; n < 20000; ++n)
            loops.next(false);
        check(loops.next(false).left == 0, "stop fade");
        anks::performance::Loops late;
        late.prepare(48000);
        anks::Sample ramp;
        ramp.rate = 48000;
        for (int n = 0; n < 4800; ++n)
            ramp.mono.push_back(float(n) / 4800);
        for (int n = 0; n < 2400; ++n)
            late.next(true);
        late.set(0, &ramp, false, false);
        for (int n = 0; n < 7200; ++n)
            late.next(true);
        check(late.next(true).left < .001, "late loop did not follow existing clock");
        auto rack = std::make_unique<anks::StereoRackModule>();
        rack->prepare(48000);
        rack->prepareFx(48000);
        anks::RackParameters p;
        p.type = 24;
        p.mix = 1;
        for (int kind = 1; kind <= 8; ++kind) {
            p.fx.kind = {kind, 0};
            p.fx.value[0] = anks::fxDefaults[size_t(kind)];
            rack->reset();
            rack->configure(p, 220, 120, 0, true);
            double energy = 0;
            tracking = true;
            for (int n = 0; n < 48000; ++n) {
                double a = .15 * std::sin(n * .06);
                auto y = rack->next({a, -a});
                check(std::isfinite(y.left) && std::isfinite(y.right), "Air DSP finite");
                energy += std::abs(y.left);
            }
            rack->reset();
            rack->configure(p, 220, 120, 0, true);
            tracking = false;
            check(energy > 1, "Air DSP silent");
            check(allocs == 0, "FX note/reset allocated");
        }
        p.on = false;
        rack->configure(p, 220, 120, 0);
        for (int n = 0; n < 20000; ++n)
            rack->next({.1, .2});
        auto y = rack->next({.1, .2});
        check(y.left == .1 && y.right == .2, "rack bypass");
        std::cout
            << "PASS performance: one-cycle record/replay, LFO, global loop solo/stop, eight Airwindows effects and bypass.\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
