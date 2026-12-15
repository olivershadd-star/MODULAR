#include "Engine.h"
#include <memory>
#include <stdexcept>
#include <iostream>
#include <new>
#include <cstdlib>
static bool track = false;
static size_t allocations = 0;
void* operator new(std::size_t n) {
    if (track)
        ++allocations;
    if (auto* p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept {
    std::free(p);
}
void operator delete(void* p, std::size_t) noexcept {
    std::free(p);
}
void* operator new[](std::size_t n) {
    return ::operator new(n);
}
void operator delete[](void* p) noexcept {
    std::free(p);
}
void operator delete[](void* p, std::size_t) noexcept {
    std::free(p);
}
void check(bool v, const char* m) {
    if (!v)
        throw std::runtime_error(m);
}
int main() {
    for (int type = 16; type <= 19; ++type)
        for (double sr : {44100., 48000., 96000.}) {
            auto m = std::make_unique<anks::StereoRackModule>();
            auto fresh = std::make_unique<anks::StereoRackModule>();
            m->prepare(sr);
            fresh->prepare(sr);
            anks::RackParameters p;
            p.type = type;
            p.mix = 1;
            m->configure(p, 220, 120, 0, true);
            fresh->configure(p, 220, 120, 0, true);
            double energy = 0, change = 0;
            for (int i = 0; i < 12000; ++i) {
                double x = .15 * std::sin(2 * anks::pi * 223 * i / sr);
                auto y = m->next({x, 0});
                check(std::isfinite(y.left) && std::isfinite(y.right) && std::abs(y.left) <= 16,
                      "Surge unsafe");
                if (type != 18)
                    check(std::abs(y.right) < 1e-7, "Surge channels leaked");
                energy += y.left * y.left;
                change += std::abs(y.left - x);
            }
            check(energy > .01 && change > 1, "Surge inactive");
            m->reset();
            m->configure(p, 220, 120, 0, true);
            for (int i = 0; i < 4096; ++i) {
                double x = .1 * std::sin(2 * anks::pi * 311 * i / sr);
                auto a = m->next({x, -x}), b = fresh->next({x, -x});
                if (std::abs(a.left - b.left) >= 1e-9 || std::abs(a.right - b.right) >= 1e-9) {
                    std::cerr << "reset type=" << type << " rate=" << sr << " sample=" << i
                              << " diff=" << a.left - b.left << "," << a.right - b.right << "\n";
                    throw std::runtime_error("Surge note reset differs");
                }
            }
            p.mix = 0;
            m->configure(p, 220, 120, 0);
            for (int i = 0; i < 16000; ++i)
                m->next({0, 0});
            for (int i = 0; i < 1000; ++i) {
                double input = i == 0 ? .25 : 0;
                auto y = m->next({input, -input});
                int expected = anks::surgeLatency(type);
                check(std::abs(y.left - (i == expected ? .25 : 0)) < 1e-7, "dry mix latency mismatch");
            }
            p.on = false;
            m->configure(p, 220, 120, 0);
            for (int i = 0; i < 16000; ++i)
                m->next({0, 0});
            for (int i = 0; i < 128; ++i) {
                auto y = m->next({i == 0 ? .1 : 0, 0});
                check(std::abs(y.left - (i == anks::surgeLatency(type) ? .1 : 0)) < 1e-7,
                      "OFF bypass mismatch");
            }
            p.on = true;
            p.mix = 1;
            p.sgDrive = 24;
            p.sgBias = .5;
            p.sgAsym = .8;
            p.sgHigh = 18000;
            p.sgLow = 2000;
            p.sgRate = 10;
            p.sgRotor = 2;
            p.sgDoppler = p.sgTremolo = 1;
            p.sgWidth = 2;
            p.sgFeedback = .95;
            p.sgNoise = 1;
            p.sgOffset2 = -24;
            p.sgOffset3 = 24;
            p.sgShape = 7;
            m->configure(p, 440, 120, 0, true);
            for (int i = 0; i < 8192; ++i) {
                auto y = m->next({i < 2048 ? .5 : 0, i % 17 == 0 ? .2 : 0});
                check(std::isfinite(y.left) && std::abs(y.left) <= 16, "Surge extreme settings unsafe");
            }
        }
    // Independent upstream block renderer verifies mapping and bridge timing.
    for (int type : {17, 18}) {
        using C = anks::surge_adapter::Config;
        C::GS global(48000);
        C::ES settings;
        float* values = nullptr;
        auto tree = std::make_unique<anks::surge_adapter::Tree>(&global, &settings, &values);
        auto rotary = std::make_unique<anks::surge_adapter::Rotary>(&global, &settings, &values);
        for (auto& v : tree->paramStorage)
            v = 0;
        for (auto& v : rotary->paramStorage)
            v = 0;
        anks::RackParameters p;
        p.type = type;
        p.mix = 1;
        tree->paramStorage[0] = float(p.sgThreshold);
        tree->paramStorage[1] = float(p.sgSpeed);
        tree->paramStorage[2] = float(12 * std::log2(p.sgLow / 440));
        tree->paramStorage[3] = float(12 * std::log2(p.sgHigh / 440));
        tree->paramStorage[5] = 1;
        tree->paramStorage[6] = 1;
        tree->paramStorage[7] = 1;
        rotary->paramStorage[0] = float(std::log2(p.sgRate));
        rotary->paramStorage[1] = float(p.sgDoppler);
        rotary->paramStorage[2] = float(p.sgTremolo);
        rotary->paramStorage[3] = float(p.sgRotor);
        rotary->paramStorage[6] = 1;
        rotary->paramStorage[7] = 1;
        tree->initialize();
        rotary->initialize();
        auto m = std::make_unique<anks::StereoRackModule>();
        m->prepare(48000);
        m->configure(p, 220, 120, 0, true);
        alignas(16) float previousL[16]{}, previousR[16]{}, inputL[16]{}, inputR[16]{};
        double error = 0;
        for (int block = 0; block < 128; ++block) {
            for (int i = 0; i < 16; ++i) {
                inputL[i] = float(.1 * std::sin((block * 16 + i) * .031));
                inputR[i] = float(.07 * std::sin((block * 16 + i) * .071));
                auto y = m->next({inputL[i], inputR[i]});
                error = std::max({error, std::abs(y.left - previousL[i]), std::abs(y.right - previousR[i])});
            }
            if (type == 17)
                tree->processBlock(inputL, inputR);
            else
                rotary->processBlock(inputL, inputR);
            std::copy_n(inputL, 16, previousL);
            std::copy_n(inputR, 16, previousR);
        }
        check(error < 1e-8, "SST block reference differs");
    }
    // All shaper LUTs are prepared outside the callback; source changes and note resets allocate nothing.
    auto engine = std::make_unique<anks::Engine>();
    auto& p = engine->parameters;
    p.rack.enabled = true;
    p.polyphony = 8;
    p.waveform = 1;
    engine->prepare(48000);
    allocations = 0;
    track = true;
    for (int block = 0; block < 48; ++block) {
        for (int i = 0; i < 8; ++i) {
            auto& m = p.rack.modules[size_t(i)];
            m.type = 16 + (block + i) % 4;
            m.sgShape = block % 8;
            m.mix = .3;
            m.sgDrive = block % 24;
            m.sgFeedback = .6;
        }
        if (block % 6 == 0)
            for (int i = 0; i < 8; ++i)
                engine->noteOn(48 + i, 1, .05);
        engine->beginBlock();
        for (int i = 0; i < 128; ++i) {
            auto y = engine->nextStereo();
            if (!std::isfinite(y.left))
                std::abort();
        }
    }
    track = false;
    check(allocations == 0, "Surge audio allocated");
    std::cout
        << "PASS: four Surge/adapted effects, three rates, stereo, reset, latency-aligned mix/bypass, extremes, eight voices/eight modules and allocation-free topology.\n";
}
