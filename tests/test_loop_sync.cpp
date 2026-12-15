#include "LoopSync.h"
#include <iostream>
#include <stdexcept>
#include <new>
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
        {
            anks::Sample wave;
            wave.rate = 48000;
            wave.mono.resize(192000);
            for (size_t i = 0; i < wave.mono.size(); ++i)
                wave.mono[i] = float(i) / wave.mono.size();
            anks::performance::Loops shifted, reference;
            shifted.prepare(48000);
            reference.prepare(48000);
            shifted.set(0, &wave, false, false, 8, 4);
            reference.set(0, &wave, false, false, 8);
            shifted.clock(120, 12);
            reference.clock(120, 8);
            for (int i = 0; i < 5000; ++i) {
                auto a = shifted.next(true), b = reference.next(true);
                if (std::abs(a.left - b.left) > 1e-8)
                    throw std::runtime_error("bounce musical phase offset lost");
            }
        }

        for (double sr : {44100., 48000., 96000.})
            for (double hz : {55., 220.})
                for (double bpm : {80., 140., 180.}) {
                    anks::Sample wave;
                    wave.rate = 48000;
                    for (int n = 0; n < 96000; ++n) {
                        float x = float(.2 * std::sin(n * 6.283185307179586 * hz / 48000));
                        wave.mono.push_back(x);
                        wave.left.push_back(x);
                        wave.right.push_back(-x);
                    }
                    anks::performance::Loops p;
                    p.prepare(sr);
                    p.set(0, &wave, false, false, 4);
                    p.clock(bpm, 0);
                    double previous = 0;
                    int crossings = 0;
                    tracking = true;
                    for (int n = 0; n < int(sr * 3); ++n) {
                        auto y = p.next(true);
                        check(std::isfinite(y.left) && std::abs(y.left + y.right) < 1e-10,
                              "stereo link lost");
                        if (n >= int(sr) && y.left >= 0 && previous < 0)
                            ++crossings;
                        previous = y.left;
                    }
                    tracking = false;
                    check(std::abs(crossings / 2. - hz) < 1, "tempo change transposed loop");
                }
        // Distinct 1- and 2-bar files stay on the same musical beat grid for many cycles.
        anks::Sample a, b;
        a.rate = b.rate = 48000;
        a.mono.assign(96000, 0);
        b.mono.assign(192000, 0);
        for (int n = 0; n < 96000; n += 24000)
            for (int k = 0; k < 256; ++k)
                a.mono[size_t(n + k)] = float(.5 * std::sin(k * 3.141592653589793 / 256));
        for (int n = 0; n < 192000; n += 24000)
            for (int k = 0; k < 256; ++k)
                b.mono[size_t(n + k)] = float(.5 * std::sin(k * 3.141592653589793 / 256));
        anks::performance::Loops p;
        p.prepare(48000);
        p.set(0, &a, false, false, 4);
        p.set(1, &b, false, false, 8);
        p.clock(90, 0);
        std::array<double, 16> energy{};
        tracking = true;
        for (int n = 0; n < 512000; ++n) {
            auto y = p.next(true);
            int beat = int(std::lround(n / 32000.));
            if (beat < 16 && std::abs(n - beat * 32000) < 2000)
                energy[size_t(beat)] += y.left * y.left;
        }
        tracking = false;
        for (auto e : energy)
            check(e > 1, "loop lost beat grid");
        // A block-clocked tempo switch retains duration grid without reset or allocation.
        double position = 0, last = 0, largest = 0;
        tracking = true;
        p.reset();
        for (int n = 0; n < 240000; ++n) {
            double bpm = n < 120000 ? 120 : 150;
            if (n % 128 == 0)
                p.clock(bpm, position);
            auto y = p.next(true);
            largest = std::max(largest, std::abs(y.left - last));
            last = y.left;
            position += bpm / (60 * 48000.);
        }
        tracking = false;
        check(std::isfinite(largest) && largest < .8, "tempo switch discontinuity");
        check(allocs == 0, "tempo processing allocated");
        anks::performance::Loops single, twins;
        single.prepare(48000);
        twins.prepare(48000);
        single.set(0, &a, false, false, 4);
        twins.set(0, &a, false, false, 4);
        twins.set(5, &a, false, false, 4);
        single.clock(97, 0);
        twins.clock(97, 0);
        double delta = 0;
        for (int n = 0; n < 192000; ++n)
            delta = std::max(delta, std::abs(twins.next(true).left - 2 * single.next(true).left));
        check(delta < 1e-6, "staggered alignment changed identical loop phase");
        check(anks::performance::inferLoopBeats(a, 120) == 4 &&
                  anks::performance::inferLoopBeats(b, 120) == 8,
              "measure estimate");
        std::cout
            << "PASS synchronized loops: pitch at 3 rates / 3 tempos, stereo, musical phase, tempo edits and zero audio allocations.\n";
    } catch (const std::exception& e) {
        tracking = false;
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
