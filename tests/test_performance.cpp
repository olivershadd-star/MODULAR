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
// 1.15.2 : Play / Stop d'une piste : Stop coupe ; Play attend le debut du cycle suivant de la boucle.
static void testLoopPlayStop() {
    anks::Sample s;
    s.rate = 48000;
    s.mono.assign(48000, .25f); // 1 s a 120 BPM = 2 temps
    anks::performance::Loops loops;
    loops.prepare(48000);
    loops.set(15, &s, false, false, 2);
    for (int n = 0; n < 4800; ++n)
        loops.next(true);
    check(loops.next(true).left > .2, "lane 16 plays");
    loops.set(15, &s, false, false, 2, 0, false);
    for (int n = 0; n < 4800; ++n)
        loops.next(true);
    check(std::abs(loops.next(true).left) < 1e-4, "Stop did not silence the lane");
    // Play a 0,2 s dans le cycle (0 a 1 s) : silence jusqu'a 1 s, puis la boucle repart sur son 1.
    loops.set(15, &s, false, false, 2, 0, true);
    for (int n = 0; n < 24000; ++n)
        loops.next(true);
    check(std::abs(loops.next(true).left) < 1e-4, "Play started before the next cycle");
    for (int n = 0; n < 24000; ++n)
        loops.next(true);
    check(loops.next(true).left > .2, "Play did not start on the next cycle");
}
// 1.15.2 : dessin d'une macro (escalier, courbe, points) suivi pendant la lecture.
static void testDrawing() {
    anks::performance::Macro m;
    m.mode = 2;
    auto& d = m.drawing;
    for (int k = 0; k < 16; ++k)
        d.value[size_t(k)] = float(k) / 15;
    check(std::abs(m.evaluate(.3, 1, 0, true) - d.value[4]) < 1e-6, "stairs: beat 1 = step 5");
    check(std::abs(m.evaluate(.3, 1, 0, false) - .3) < 1e-9, "stopped: drawing replaced the manual value");
    d.shape = anks::performance::drawCurve;
    // La courbe passe par le milieu des pas : au milieu du pas 5, la valeur du pas 5.
    check(std::abs(m.evaluate(0, 1 + .125, 0, true) - d.value[4]) < 1e-9, "curve misses the step middle");
    const double half = m.evaluate(0, 1.25, 0, true);
    check(half > d.value[4] && half < d.value[5], "curve not between steps");
    d.shape = anks::performance::drawPoints;
    d.point.fill(false);
    d.value.fill(0);
    d.point[0] = d.point[8] = true;
    d.value[8] = 1;
    check(std::abs(d.at(4. / 16) - .5) < 1e-9 && std::abs(d.at(12. / 16) - .5) < 1e-9, "points not linked");
    d.bars = 2;
    check(d.steps() == 32 && std::abs(m.evaluate(0, 4, 0, true) - d.at(.5)) < 1e-9, "two-bar drawing");
}
void checkDetailedCurvePlayback() {
    std::array<anks::performance::Macro, 8> lanes;
    for (auto& m : lanes) {
        m.mode = 2;
        m.drawing.preset(3);
        m.drawing.smooth();
    }
    double sum = 0;
    tracking = true;
    for (int n = 0; n < 10000; ++n)
        for (auto& m : lanes)
            sum += m.evaluate(.5, double(n) / 300, n / 100., true);
    tracking = false;
    check(allocs == 0 && std::isfinite(sum) && sum > 1, "detailed curve playback allocated or failed");
}
int main() {
    try {
        checkDetailedCurvePlayback();
        testLoopPlayStop();
        testDrawing();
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
