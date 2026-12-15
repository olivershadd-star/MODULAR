#include "Engine.h"
#include <chrono>
#include <iostream>
#include <memory>
#include <array>
#include <algorithm>
#if defined(__SSE__) || defined(_M_X64)
#include <xmmintrin.h>
#endif
static const char* names[] = {"Vide",
                              "Double corps",
                              "Filtre / EQ",
                              "Saturation",
                              "Granulaire Live",
                              "Delay",
                              "Chorus",
                              "Decalage de frequence V2",
                              "Freeze spectral V2",
                              "Semi-modulaire",
                              "Ring mod",
                              "Bitcrusher",
                              "Phaser",
                              "Peigne / Comb",
                              "FM traitement V2",
                              "Wavetable traitement",
                              "Surge Waveshaper",
                              "Surge Treemonster",
                              "Surge Rotary",
                              "Surge Combulator",
                              "LPG",
                              "Texture slew",
                              "Saturation a memoire",
                              "Suiveur (seul)",
                              "FX Rack Echo + Chorus"};
static void profile(anks::RackParameters& p, int type, int mode, double t) {
    p.type = type;
    p.modernDsp = true;
    p.grainMode = 1;
    p.inputConnected = true;
    p.mix = 1;
    p.light[anks::lg_mode] = 1;
    if (type == 24) {
        p.fx.kind = {6, 5};
        p.fx.value[0] = anks::fxDefaults[6];
        p.fx.value[1] = anks::fxDefaults[5];
    }
    if (!mode)
        return;
    p.body[0].decay = 3 + 4 * t;
    p.body[0].brightness = .3 + .65 * t;
    p.q = .7 + 5 * t;
    p.cutoff = 500 + 9000 * t;
    p.drive = 12 * t;
    p.density = 35 + 25 * t;
    p.grainSize = .06 + .18 * t;
    p.position = .3 + .5 * t;
    p.scatter = .2;
    p.time = .1 + .4 * t;
    p.feedback = .65;
    p.depth = .5;
    p.shiftHz = -200 + 400 * t;
    p.freezeHold = true;
    p.smResonance = .25 + .55 * t;
    p.smCutoff = 500 + 4500 * t;
    p.smDrive = 6;
    p.fxFrequency = 120 + 1500 * t;
    p.fxFeedback = .65;
    p.crushDrive = 6;
    p.genIndex = 3 + 4 * t;
    p.wtDepth = .5;
    p.wtPosition = t;
    p.sgDrive = 12 * t;
    p.sgFeedback = .65;
    p.sgRate = .2 + 2 * t;
    for (size_t i = 0; i < anks::lightFields.size(); ++i)
        if (anks::lightFields[i].group == type && anks::lightFields[i].step < 1) {
            const auto& f = anks::lightFields[i];
            p.light.v[i] = f.initial + (f.max - f.initial) * (.15 + .35 * t);
        }
    p.light[anks::lg_mode] = 1;
}
int main() {
#if defined(__SSE__) || defined(_M_X64)
    _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
    constexpr int blocks = 768, sr = 48000, block = 128;
    constexpr double budget = 1e6 * block / double(sr);
    std::array<anks::Stereo, 65536> signal{};
    for (size_t n = 0; n < signal.size(); ++n) {
        const double a = .2 + .8 * (n % 12000 < 6000);
        signal[n] = {a * (.17 * std::sin(n * .0288) + .06 * std::sin(n * .331)),
                     a * (.17 * std::cos(n * .0314) + .06 * std::cos(n * .289))};
    }
    std::cout << "type,name,voices,profile,rate,buffer,mean_percent,p99_percent,max_percent,peak\n";
    for (int type = 1; type <= 24; ++type)
        for (int voices : {1, 8})
            for (int mode : {0, 1}) {
                auto modules = std::make_unique<std::array<anks::StereoRackModule, 8>>();
                anks::RackParameters p;
                profile(p, type, mode, .3);
                for (int v = 0; v < voices; ++v) {
                    (*modules)[v].prepare(sr);
                    if (type == 24)
                        (*modules)[v].prepareFx(sr);
                    (*modules)[v].setSpectralPhase(v * 32);
                    (*modules)[v].configure(p, anks::midiHz(48 + v * 2), 120, 0, true);
                    (*modules)[v].setGate(true);
                }
                for (int n = 0; n < 24000; ++n)
                    for (int v = 0; v < voices; ++v)
                        (*modules)[v].next(signal[size_t(n)]);
                std::array<double, blocks> times{};
                double peak = 0;
                for (int b = 0; b < blocks; ++b) {
                    if (mode)
                        profile(p, type, mode, (1 + std::sin(b * .021)) * .5);
                    auto start = std::chrono::steady_clock::now();
                    for (int v = 0; v < voices; ++v)
                        (*modules)[v].configure(p, anks::midiHz(48 + v * 2), 120, b * block / 24000.);
                    for (int n = 0; n < block; ++n) {
                        const int absolute = b * block + n;
                        auto x = signal[size_t(absolute) & 65535];
                        for (int v = 0; v < voices; ++v) {
                            (*modules)[v].setGate((absolute / 12000) % 2 == 0);
                            auto y = (*modules)[v].next(x);
                            if (!std::isfinite(y.left) || !std::isfinite(y.right))
                                return 2;
                            peak = std::max({peak, std::abs(y.left), std::abs(y.right)});
                        }
                    }
                    times[size_t(b)] =
                        std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start)
                            .count() /
                        budget * 100;
                }
                double mean = 0;
                for (auto t : times)
                    mean += t / blocks;
                std::sort(times.begin(), times.end());
                std::cout << type << ',' << names[type] << ',' << voices << ','
                          << (mode ? "mobile" : "normal") << ",48000,128," << mean << ','
                          << times[size_t(blocks * .99)] << ',' << times.back() << ',' << peak << '\n';
            }
    // Extra realistic context: cost of source module, modulated destination and routing.
    for (int voices : {1, 8}) {
        auto engine = std::make_unique<anks::Engine>();
        anks::Sample wave;
        for (auto x : signal)
            wave.mono.push_back(float(x.left));
        engine->sample = &wave;
        auto& p = engine->parameters;
        p.useSample = p.loop = p.rack.enabled = true;
        p.polyphony = voices;
        p.rack.modules[0].type = 23;
        p.rack.modules[0].mix = 1;
        p.rack.modules[1].type = 2;
        p.rack.modules[1].mix = 1;
        engine->prepare(sr);
        for (int v = 0; v < voices; ++v)
            engine->noteOn(48 + v * 2, 1, .4);
        for (int n = 0; n < 24000; ++n) {
            if (n % block == 0)
                engine->beginBlock();
            engine->next();
        }
        std::array<double, blocks> times{};
        for (auto& t : times) {
            auto start = std::chrono::steady_clock::now();
            engine->beginBlock();
            for (int n = 0; n < block; ++n)
                engine->next();
            t = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count() /
                budget * 100;
        }
        double mean = 0;
        for (auto t : times)
            mean += t / blocks;
        std::sort(times.begin(), times.end());
        std::cout << "25,Suiveur + filtre + source," << voices << ",contexte,48000,128," << mean << ','
                  << times[size_t(blocks * .99)] << ',' << times.back() << ",0\n";
    }
}
