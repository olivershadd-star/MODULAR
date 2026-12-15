#include "Engine.h"
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#ifdef _MSC_VER
#include <malloc.h>
#endif

static thread_local bool track = false;
static thread_local size_t allocations = 0;
void* operator new(std::size_t n) {
    if (track)
        ++allocations;
    if (auto* p = std::malloc(n ? n : 1))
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
void* operator new(std::size_t n, std::align_val_t alignment) {
    if (track)
        ++allocations;
#ifdef _MSC_VER
    if (auto* p = _aligned_malloc(n ? n : 1, size_t(alignment)))
        return p;
#else
    void* p = nullptr;
    if (posix_memalign(&p, size_t(alignment), n ? n : 1) == 0)
        return p;
#endif
    throw std::bad_alloc();
}
void* operator new[](std::size_t n, std::align_val_t alignment) {
    return ::operator new(n, alignment);
}
void operator delete(void* p, std::align_val_t) noexcept {
#ifdef _MSC_VER
    _aligned_free(p);
#else
    std::free(p);
#endif
}
void operator delete[](void* p, std::align_val_t alignment) noexcept {
    ::operator delete(p, alignment);
}
void operator delete(void* p, std::size_t, std::align_val_t alignment) noexcept {
    ::operator delete(p, alignment);
}
void operator delete[](void* p, std::size_t, std::align_val_t alignment) noexcept {
    ::operator delete(p, alignment);
}
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}

anks::Sample source() {
    anks::Sample s;
    s.rate = 24000;
    s.mono.resize(257);
    s.left.resize(257);
    s.right.resize(257);
    for (size_t i = 0; i < s.mono.size(); ++i) {
        s.left[i] = float(.17 * std::sin(i * .1));
        s.right[i] = float(.11 * std::cos(i * .17));
        s.mono[i] = float((double(s.left[i]) + s.right[i]) * .5);
    }
    return s;
}
std::vector<anks::Stereo> render(const anks::Sample& s, const anks::Parameters& p, int count = 4096,
                                 int blockSize = 128) {
    auto engine = std::make_unique<anks::Engine>();
    engine->parameters = p;
    engine->sample = &s;
    engine->prepare(48000);
    engine->noteOn(60, 1, 1);
    std::vector<anks::Stereo> out;
    out.reserve(size_t(count));
    for (int i = 0; i < count; ++i) {
        if (i % blockSize == 0)
            engine->beginBlock();
        out.push_back(engine->nextStereo());
    }
    return out;
}
void equal(const std::vector<anks::Stereo>& a, const std::vector<anks::Stereo>& b, const char* message) {
    check(a.size() == b.size(), message);
    for (size_t i = 0; i < a.size(); ++i)
        check(a[i].left == b[i].left && a[i].right == b[i].right, message);
}
int main() {
    check(!anks::Parameters{}.stereoSource, "core default changed historical mono source");
    auto s = source();
    anks::Parameters p;
    p.useSample = true;
    p.loop = true;
    p.rack.enabled = true;
    p.stereoSource = true;
    auto stereo = render(s, p);
    double separation = 0;
    // Both channels must interpolate and wrap on the same sample cursor.
    for (size_t n = 0; n < stereo.size(); ++n) {
        double position = std::fmod(n * .5, double(s.mono.size()));
        size_t i = size_t(position), j = (i + 1) % s.mono.size();
        double fraction = position - double(i);
        double left = s.left[i] + (s.left[j] - s.left[i]) * fraction,
               right = s.right[i] + (s.right[j] - s.right[i]) * fraction;
        check(std::abs(stereo[n].left - left) < 1e-14 && std::abs(stereo[n].right - right) < 1e-14,
              "stereo sample interpolation/loop changed");
        separation += std::abs(stereo[n].left - stereo[n].right);
    }
    check(separation > 10, "stereo source collapsed to mono");
    auto antiphase = s;
    for (size_t i = 0; i < s.mono.size(); ++i) {
        antiphase.right[i] = -antiphase.left[i];
        antiphase.mono[i] = 0;
    }
    auto anti = render(antiphase, p);
    double energy = 0;
    for (auto y : anti) {
        energy += y.left * y.left + y.right * y.right;
        check(y.left == -y.right, "antiphase channel relation changed");
    }
    check(energy > 1, "antiphase WAV cancelled before rack");
    p.stereoSource = false;
    auto legacy = render(s, p);
    auto mono = s;
    mono.left.clear();
    mono.right.clear();
    equal(legacy, render(mono, p), "legacy stereo data changed mono render");
    for (size_t n = 0; n < legacy.size(); ++n) {
        double position = std::fmod(n * .5, double(s.mono.size()));
        size_t i = size_t(position), j = (i + 1) % s.mono.size();
        double expected = s.mono[i] + (s.mono[j] - s.mono[i]) * (position - double(i));
        check(legacy[n].left == expected && legacy[n].right == expected,
              "historical mono source render changed");
    }
    p.stereoSource = true;
    equal(legacy, render(mono, p), "mono excitation changed under stereo mode");
    auto malformed = s;
    malformed.right.pop_back();
    equal(legacy, render(malformed, p), "incomplete stereo channel storage not safely downmixed");
    p.stereoSource = false;
    p.rack.modules[0].type = 2;
    p.rack.modules[0].cutoff = 730;
    p.rack.modules[1].type = 3;
    p.rack.modules[1].drive = 8;
    equal(render(s, p), render(mono, p), "legacy downstream processing changed with stereo storage");
    // The opt-in is limited to sample sources in the rack. Other sources and the
    // historical non-rack resonator path retain their original render exactly.
    p.rack.enabled = false;
    p.bodiesOn = false;
    auto classic = render(s, p);
    p.stereoSource = true;
    equal(classic, render(s, p), "classic mono path changed");
    p.rack.enabled = true;
    p.waveform = 1;
    p.useSample = false;
    p.stereoSource = false;
    auto oscillator = render(s, p);
    p.stereoSource = true;
    equal(oscillator, render(s, p), "internal oscillator changed under stereo mode");
    p.fm.enabled = true;
    p.stereoSource = false;
    auto fm = render(s, p);
    p.stereoSource = true;
    equal(fm, render(s, p), "FM source changed under stereo mode");
    // MIDI can keep playing while the host transport is stopped. Sync grains
    // retain its tempo, but must free-run instead of seeking to a frozen PPQ at
    // each callback. Different callback sizes must therefore render identically.
    p = anks::Parameters{};
    p.useSample = p.loop = p.stereoSource = p.rack.enabled = true;
    p.rack.clockRunning = false;
    p.rack.bpm = 120;
    p.rack.ppq = 7.13;
    auto& g = p.rack.modules[0];
    g.type = 4;
    g.grainMode = 3;
    g.density = 64;
    g.grainSize = .03;
    g.position = .02;
    g.scatter = 0;
    g.grainWidth = 0;
    g.mix = 1;
    auto stoppedSync = render(s, p, 12000, 64);
    equal(stoppedSync, render(s, p, 12000, 512), "stopped Sync grains rephased at callback boundaries");
    p.rack.bpm = 80;
    auto slowerSync = render(s, p, 12000, 128);
    double tempoDifference = 0;
    for (size_t i = 0; i < stoppedSync.size(); ++i)
        tempoDifference += std::abs(stoppedSync[i].left - slowerSync[i].left);
    check(tempoDifference > .1, "stopped Sync grains lost the host tempo");
    // Preparation, sample storage and output allocation happen before tracking.
    auto engine = std::make_unique<anks::Engine>();
    p = anks::Parameters{};
    p.useSample = p.loop = p.stereoSource = p.rack.enabled = true;
    p.rack.modules[0].type = 2;
    engine->parameters = p;
    engine->sample = &s;
    engine->prepare(48000);
    allocations = 0;
    track = true;
    bool finite = true;
    for (int block = 0; block < 24; ++block) {
        if (block % 4 == 0)
            engine->noteOn(48 + block, 1, .1);
        if (block % 4 == 3)
            engine->noteOff(48 + block - 3, 1);
        engine->parameters.stereoSource = block % 3 != 0;
        engine->beginBlock();
        if (block % 6 == 0)
            engine->pitchBend(1, .5);
        for (int i = 0; i < 128; ++i) {
            auto y = engine->nextStereo();
            finite = finite && std::isfinite(y.left) && std::isfinite(y.right);
        }
    }
    track = false;
    check(finite, "stereo source realtime render nonfinite");
    check(allocations == 0, "stereo source allocated during audio processing");
    std::cout
        << "PASS: stereo WAV channel/antiphase preservation, pitch interpolation and loop seam, bit-exact legacy/mono/FM/oscillator paths, stopped Sync clock invariance and tempo, zero audio allocations.\n";
}
