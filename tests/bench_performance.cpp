#include "Engine.h"
#include "PerformanceCore.h"
#include <chrono>
#include <iostream>
#include <memory>
template <class F> void measure(const char* name, int voices, F fn) {
    std::array<double, 512> times;
    for (int b = 0; b < 256; ++b)
        for (int n = 0; n < 128; ++n)
            fn(b * 128 + n);
    for (int b = 0; b < 512; ++b) {
        auto start = std::chrono::steady_clock::now();
        for (int n = 0; n < 128; ++n)
            fn(b * 128 + n);
        times[size_t(b)] = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() *
                           48000 / 128 * 100;
    }
    double mean = 0;
    for (auto t : times)
        mean += t / 512;
    std::sort(times.begin(), times.end());
    std::cout << name << ',' << voices << ',' << mean << ',' << times[506] << ',' << times.back() << '\n';
}
int main() {
    std::cout << "name,voices,mean_percent,p99_percent,max_percent\n";
    volatile double sink = 0;
    for (int kind = 1; kind <= 8; ++kind)
        for (int voices : {1, 8}) {
            auto d = std::make_unique<std::array<anks::AirBank, 8>>();
            for (int v = 0; v < voices; ++v)
                (*d)[v].prepare(48000);
            measure(anks::fxNames[size_t(kind)], voices, [&](int n) {
                double x = .2 * std::sin(n * .06);
                for (int v = 0; v < voices; ++v)
                    sink = (*d)[v].next(kind, anks::fxDefaults[size_t(kind)], {x, -x}).left;
            });
        }
    anks::Sample sample;
    for (int n = 0; n < 96000; ++n)
        sample.mono.push_back(float(.08 * std::sin(n * .00719948) + .04 * std::sin(n * .0311) +
                                    (n % 12000 < 120 ? .2 * std::sin(n % 12000 * .026) : 0)));
    anks::performance::Loops loops;
    loops.prepare(48000);
    for (int i = 0; i < 6; ++i)
        loops.set(i, &sample, false, false);
    measure("Six boucles globales", 1, [&](int) { sink = loops.next(true).left; });
    loops.reset();
    loops.clock(97, 0);
    measure("Six boucles synchronisees 120 vers 97 BPM", 1, [&](int) { sink = loops.next(true).left; });
    std::array<anks::performance::Macro, 8> macros;
    for (int i = 0; i < 8; ++i) {
        macros[size_t(i)].mode = 1;
        macros[size_t(i)].module = i;
        macros[size_t(i)].field = 1;
    }
    measure("Huit LFO globaux", 1, [&](int n) {
        if (n % 128 == 0)
            for (auto& m : macros)
                sink = m.evaluate(.5, n / 24000., n / 48000., true);
    });
    auto e = std::make_unique<anks::Engine>();
    e->parameters.rack.enabled = true;
    e->parameters.morphSource = true;
    e->parameters.polyphony = 8;
    e->parameters.rack.bpm = 97;
    int types[] = {4, 1, 14, 9, 24, 24, 24, 24};
    for (int i = 0; i < 8; ++i) {
        auto& p = e->parameters.rack.modules[size_t(i)];
        p.type = types[i];
        p.modernDsp = true;
        p.grainMode = 1;
        p.fx.kind = {i == 4 ? 6 : i == 5 ? 5 : 1, i == 6 ? 2 : 4};
        for (int s = 0; s < 2; ++s)
            p.fx.value[size_t(s)] = anks::fxDefaults[size_t(p.fx.kind[size_t(s)])];
    }
    e->prepare(48000);
    for (int i = 0; i < 8; ++i)
        e->noteOn(48 + i, 1, .1);
    measure("Quatre moteurs + quatre FX + six boucles + huit LFO", 8, [&](int n) {
        if (n % 128 == 0) {
            for (auto& m : macros)
                anks::performance::apply(e->parameters.rack.modules[size_t(m.module)], m.field,
                                         m.evaluate(.5, n * 97 / (60 * 48000.), n / 48000., true));
            e->beginBlock();
        }
        auto y = e->nextStereo();
        auto l = loops.next(true);
        sink = y.left + l.left * .25;
    });
    return sink == 123456 ? 1 : 0;
}
