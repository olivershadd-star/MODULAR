// RMC7 TONE trial: source contract, lifecycle, shared voice budget and timing.
#include "ToneSource.h"
#include "Engine.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
static thread_local bool trackAlloc = false;
static thread_local size_t allocations = 0;
void* operator new(size_t n) {
    if (trackAlloc)
        ++allocations;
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
static void check(bool b, const char* m) {
    if (!b)
        throw std::runtime_error(m);
}
static void bankTests() {
    auto bank = std::make_unique<ToneBank>();
    auto sources = bank->pointers();
    for (double sr : {44100., 48000., 96000.}) {
        bank->prepare(sr);
        for (int p = 0; p < 6; ++p) {
            auto* s = sources[0];
            s->start(60, .5, 0, p, 120);
            double energy = 0;
            std::array<anks::Stereo, 1024> first{};
            allocations = 0;
            trackAlloc = true;
            for (int i = 0; i < int(sr * 2); ++i) {
                auto v = s->next();
                if (i < 1024)
                    first[i] = v;
                check(std::isfinite(v.left) && std::isfinite(v.right) && std::abs(v.left) < 2 &&
                          std::abs(v.right) < 2,
                      "TONE nonfinite/runaway");
                energy += v.left * v.left + v.right * v.right;
            }
            s->pitch(2);
            s->control(1, 80);
            s->control(74, 90);
            s->release();
            for (int i = 0; i < int(sr * 16) && !s->silent(); ++i)
                s->next();
            trackAlloc = false;
            check(allocations == 0, "audio render/release allocated");
            check(energy > .001, "silent TONE preset");
            check(s->silent(), "TONE release never ended");
            s->start(60, .5, 0, p, 120);
            for (auto a : first) {
                auto b = s->next();
                check(a.left == b.left && a.right == b.right, "reused TONE voice retained previous state");
            }
            allocations = 0;
            trackAlloc = true;
            s->start(72, .3, -1, (p + 1) % 6, 90);
            s->update((p + 1) % 6, 160);
            s->reset();
            trackAlloc = false;
            check(allocations == 0, "preset/note start allocated");
            check(s->silent(), "reset failed");
        }
    }
    // EQ cache must produce exactly the same samples as repeated original calculations.
    mcr7::dsp::Eq3 cached, uncached;
    for (int i = 0; i < 20000; ++i) {
        float lo = i < 10000 ? 3.f : -7.f;
        cached.set(lo, -2, 5, 48000);
        uncached.cachedSr = -1;
        uncached.set(lo, -2, 5, 48000);
        float x = std::sin(float(i) * .07f);
        check(cached.process(x) == uncached.process(x), "EQ cache changed audio");
    }
}
static void rackTests() {
    auto bank = std::make_unique<ToneBank>();
    bank->prepare(48000);
    auto pointers = bank->pointers();
    auto voice = std::make_unique<anks::Voice>();
    voice->external = pointers[0];
    voice->prepare(48000);
    anks::Parameters p;
    p.toneSource = true;
    p.tonePreset = 1;
    p.noSource = true;
    p.fm.enabled = true;
    p.useSample = true;
    p.rack.enabled = true;
    for (auto& m : p.rack.modules)
        m.type = 0;
    // A second source with the same seed is the dry reference. WAV/FM must not layer.
    auto reference = std::make_unique<ToneBank>();
    reference->prepare(48000);
    auto* dry = reference->pointers()[0];
    dry->start(60, .5, 0, 1, 120);
    anks::Sample wav;
    wav.mono.assign(8192, .7f);
    voice->start(60, 1, .5, 1, p, &wav, 0);
    for (int i = 0; i < 8192; ++i) {
        auto a = voice->nextStereo(), b = dry->next();
        check(std::abs(a.left - b.left) < 1e-8 && std::abs(a.right - b.right) < 1e-8,
              "TONE source layered or double enveloped");
    }
    auto engine = std::make_unique<anks::Engine>();
    engine->setVoiceSources(pointers);
    engine->parameters = p;
    engine->parameters.polyphony = 4;
    engine->prepare(48000);
    engine->beginBlock();
    for (int n = 48; n < 64; ++n)
        engine->noteOn(n, 1, .2);
    check(engine->activeVoices() == 4, "TONE ignored global voice budget");
    engine->parameters.tonePreset = 5;
    engine->beginBlock();
    check(engine->activeVoices() == 4, "preset change added voices");
    for (int i = 0; i < 48000; ++i) {
        auto v = engine->nextStereo();
        check(std::isfinite(v.left), "preset switch invalid audio");
    }
    engine->control(1, 123, 0);
    for (int i = 0; i < 48000 * 16 && engine->activeVoices(); ++i)
        engine->nextStereo();
    check(engine->activeVoices() == 0, "TONE rack voices never released");
    engine->parameters.toneSource = false;
    engine->parameters.noSource = false;
    engine->parameters.fm.enabled = false;
    engine->parameters.useSample = false;
    engine->parameters.waveform = 1;
    engine->beginBlock();
    engine->noteOn(60, 1, .3);
    double energy = 0;
    for (int i = 0; i < 10000; ++i)
        energy += std::abs(engine->next());
    check(energy > .01, "WAV/osc source unavailable after TONE");
    engine->panic();
    for (auto* s : pointers)
        check(s->silent(), "panic left native voice active");
    // An inactive preset automation lane must not restart or fade the WAV source.
    for (size_t i = 0; i < wav.mono.size(); ++i)
        wav.mono[i] = float(.2 * std::sin(double(i) * .013));
    auto wavReference = std::make_unique<anks::Engine>();
    engine->parameters.useSample = true;
    engine->parameters.loop = true;
    engine->sample = &wav;
    engine->parameters.tonePreset = 0;
    engine->prepare(48000);
    wavReference->parameters = engine->parameters;
    wavReference->sample = &wav;
    wavReference->prepare(48000);
    engine->noteOn(60, 1, .3);
    wavReference->noteOn(60, 1, .3);
    for (int i = 0; i < 8192; ++i) {
        if (i == 4096)
            engine->parameters.tonePreset = 4;
        if (i % 128 == 0) {
            engine->beginBlock();
            wavReference->beginBlock();
        }
        auto a = engine->nextStereo(), b = wavReference->nextStereo();
        check(a.left == b.left && a.right == b.right, "inactive TONE automation altered WAV");
    }
}
static void benchmark() {
    auto b = std::make_unique<ToneBank>();
    b->prepare(48000);
    auto sources = b->pointers();
    volatile double sink = 0;
    std::cout << "preset,voices,sample_rate,block_samples,mean_percent,p99_percent,max_percent\n";
    for (int preset = 0; preset < 6; ++preset)
        for (int voices : {1, 8}) {
            std::array<double, 750> times{};
            for (int v = 0; v < voices; ++v)
                sources[v]->start(48 + v * 2, .4, 0, preset, 120);
            for (int i = 0; i < 48000; ++i)
                for (int v = 0; v < voices; ++v)
                    sink = sink + sources[v]->next().left;
            for (auto& t : times) {
                auto start = std::chrono::steady_clock::now();
                for (int i = 0; i < 128; ++i)
                    for (int v = 0; v < voices; ++v)
                        sink = sink + sources[v]->next().left;
                t = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() /
                    (128. / 48000) * 100.;
            }
            double sum = 0;
            for (auto t : times)
                sum += t;
            std::sort(times.begin(), times.end());
            std::cout << ToneBank::name(preset) << ',' << voices << ",48000,128," << sum / times.size() << ','
                      << times[742] << ',' << times.back() << '\n';
            for (auto* s : sources)
                s->reset();
        }
}
#include "test_zcr_bank.h"
int main(int argc, char** argv) {
    try {
        if (argc > 1 && std::string(argv[1]) == "--bench") {
            benchmark();
            return 0;
        }
        zcrBankTests();
        bankTests();
        rackTests();
        std::cout
            << "PASS: 200 ZCR presets plus six legacy TONE presets, three rates, no render/start allocations, deterministic voice reset, exact EQ cache, exclusive stereo source, global polyphony and release/panic.\n";
        return 0;
    } catch (const std::exception& e) {
        trackAlloc = false;
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
