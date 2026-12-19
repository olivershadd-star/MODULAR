#ifdef NDEBUG
#undef NDEBUG
#endif
#include "MasterDynamics.h"
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>
static bool measuring = false;
static int allocations = 0;
void* operator new(size_t size) {
    if (measuring)
        ++allocations;
    if (void* data = std::malloc(size))
        return data;
    throw std::bad_alloc();
}
void operator delete(void* data) noexcept { std::free(data); }
void operator delete(void* data, size_t) noexcept { std::free(data); }
using anks::Stereo;
using anks::performance::MasterDynamics;
using anks::performance::MasterSettings;
void bypassAndStereo() {
    MasterDynamics master;
    master.prepare(48000, {});
    for (double x : {0., .123456789, -.8, 1.5}) {
        const auto y = master.next({x, x * .25});
        assert(y.left == x && y.right == x * .25);
    }
    MasterSettings settings;
    settings.limiter = true;
    master.prepare(48000, settings);
    const double ceiling = std::pow(10., settings.ceilingDb / 20);
    for (int i = 0; i < 96000; ++i) {
        const double x = 1.5 * std::sin(i * .0321);
        const auto y = master.next({x, -x * .25});
        assert(std::abs(y.left) <= ceiling + 1e-12);
        assert(std::abs(y.right + y.left * .25) < 1e-12);
    }
    assert(master.limiterReduction() > 0);
}
void compressorLawAndMix() {
    MasterSettings settings;
    settings.compressor = true;
    settings.thresholdDb = -12;
    settings.ratio = 4;
    settings.kneeDb = 0;
    settings.sidechainHz = 0;
    MasterDynamics master;
    master.prepare(48000, settings);
    Stereo y;
    for (int i = 0; i < 48000; ++i)
        y = master.next({1, .25});
    const double expected = std::pow(10., -9. / 20);
    assert(std::abs(y.left - expected) < .001);
    assert(std::abs(y.right - y.left * .25) < 1e-12);
    assert(std::abs(master.compressorReduction() - 9) < .01);
    settings.compressorMix = 0;
    master.prepare(48000, settings);
    for (int i = 0; i < 1000; ++i)
        assert(master.next({.23, -.41}).left == .23);
}
void releaseAndBypass() {
    for (double rate : {8000., 44100., 48000., 96000., 192000., 384000.}) {
        MasterSettings settings;
        settings.limiter = true;
        settings.releaseLimitMs = 100;
        MasterDynamics master;
        master.prepare(rate, settings);
        master.next({4, 1});
        master.beginBlock(settings);
        for (int i = 0; i < int(rate * .1); ++i)
            master.next({.01, .01});
        const double gain = master.next({.1, .1}).left / .1;
        const double initial = std::pow(10., -1. / 20) / 4;
        assert(std::abs(gain - (1 - (1 - initial) / std::exp(1.))) < .002);
        settings.bypass = true;
        master.beginBlock(settings);
        for (int i = 0; i < int(rate * .05); ++i)
            master.next({.3, .15});
        const auto y = master.next({.3, .15});
        assert(std::abs(y.left - .3) < 1e-4);
    }
}
void sixLoopsAndNoAllocation() {
    MasterSettings settings;
    settings.compressor = settings.limiter = true;
    MasterDynamics master;
    master.prepare(48000, settings);
    int oldClips = 0;
    measuring = true;
    for (int block = 0; block < 500; ++block) {
        settings.thresholdDb = -18 + (block % 7);
        master.beginBlock(settings);
        for (int i = 0; i < 128; ++i) {
            const double x = 6 * .98 * std::pow(10., -12. / 20) * std::sin((block * 128 + i) * .03);
            oldClips += std::abs(x) > 1;
            const auto y = master.next({x, x});
            assert(std::abs(y.left) <= std::pow(10., -1. / 20) + 1e-12);
            assert(std::isfinite(y.left));
        }
    }
    measuring = false;
    assert(oldClips > 1000 && allocations == 0);
}
int main() {
    bypassAndStereo();
    compressorLawAndMix();
    releaseAndBypass();
    sixLoopsAndNoAllocation();
    std::cout << "PASS master: neutral bypass, compressor law, stereo limiter, rates, "
                 "six loops, no allocations\n";
}
