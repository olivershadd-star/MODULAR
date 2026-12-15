#include "Engine.h"
#include "SpectralHoldReference.h"
#include <iostream>
#include <memory>
#include <stdexcept>
void check(bool v, const char* m) {
    if (!v)
        throw std::runtime_error(m);
}
int main() {
    for (int signal = 0; signal < 3; ++signal) {
        anks::SpectralHold now;
        reference::SpectralHold old;
        now.prepare();
        old.prepare();
        double error = 0;
        uint32_t rng = 7;
        for (int i = 0; i < 48000; ++i) {
            rng ^= rng << 13;
            rng ^= rng >> 17;
            rng ^= rng << 5;
            double x = signal == 0   ? .15 * std::sin(2 * anks::pi * 440 * i / 48000)
                       : signal == 1 ? (double(rng) / 4294967295. - .5) * .2
                                     : (i % 377 == 0 ? .2 : 0);
            bool hold = i >= 8000 && i < 18000 || i >= 18050 && i < 30000 || i >= 33000 && i % 2001 > 2;
            double a = now.next(x, hold), b = old.next(x, hold);
            error = std::max(error, std::abs(a - b));
        }
        check(error < 1e-10, "live optimization changed reconstruction/capture");
        std::cout << "Reference maximum error " << signal << ": " << error << '\n';
    }
    for (int phase : {0, 16, 64, 127, 192, 255}) {
        anks::SpectralHold f;
        f.setHopPhase(phase);
        f.prepare();
        double energy = 0;
        for (int i = 0; i < 48000; ++i) {
            double x = .2 * std::sin(2 * anks::pi * 440 * i / 48000);
            double y = f.next(x, false);
            if (i > 4096)
                check(std::abs(y - .2 * std::sin(2 * anks::pi * 440 * (i - 1024) / 48000)) < 1e-10,
                      "stagger changed live latency");
        }
        f.reset();
        for (int i = 0; i < 48000; ++i) {
            double y = f.next(i < 12000 ? .2 * std::sin(2 * anks::pi * 440 * i / 48000) : 0, i >= 8000);
            check(std::isfinite(y) && std::abs(y) < .5, "staggered capture unsafe");
            if (i > 24000)
                energy += y * y;
        }
        check(energy > 10, "staggered freeze lost capture");
    }
    // Four simultaneous voices must not schedule all their frames together.
    std::array<anks::SpectralHold, 4> four;
    const int phase[] = {0, 128, 64, 192};
    for (int i = 0; i < 4; ++i) {
        four[size_t(i)].setHopPhase(phase[i]);
        four[size_t(i)].prepare();
    }
    int maximum = 0;
    for (int i = 0; i < 8192; ++i) {
        int frames = 0;
        for (auto& f : four) {
            auto before = f.processedFrames();
            f.next(.1, true);
            frames += f.processedFrames() != before;
        }
        if (i > 4096)
            maximum = std::max(maximum, frames);
    }
    check(maximum == 1, "spectral frames still aligned");
    auto e = std::make_unique<anks::Engine>();
    e->parameters.waveform = 1;
    e->parameters.bodiesOn = false;
    e->parameters.bodyMix = 0;
    e->parameters.release = .01;
    e->parameters.polyphony = 1;
    e->prepare(48000);
    e->noteOn(60, 1, 1);
    for (int i = 0; i < 4096; ++i) {
        if (i % 128 == 0)
            e->beginBlock();
        e->next();
    }
    double before = e->next();
    e->noteOn(72, 1, 1);
    double after = e->next();
    check(std::abs(before - after) < 1e-10, "voice steal discontinuity");
    check(e->activeVoices() == 1, "polyphony limit ignored");
    e->noteOff(72, 1);
    for (int i = 0; i < 4000; ++i)
        e->next();
    check(e->activeVoices() == 0, "stolen note stuck");
    e->parameters.polyphony = 16;
    e->panic();
    for (int i = 0; i < 16; ++i)
        e->noteOn(48 + i, 1, .05);
    for (int i = 0; i < 1000; ++i)
        e->next();
    e->parameters.polyphony = 4;
    double prev = e->next();
    e->beginBlock();
    check(e->activeVoices() == 4, "lowered polyphony ignored");
    double next = e->next();
    check(std::abs(prev - next) < .01, "lowered voice budget discontinuity");
    for (int i = 0; i < 1000; ++i)
        e->next();
    e->control(1, 120, 0);
    check(e->next() == 0, "panic left a declick tail");
    for (int limit : {1, 4, 8, 16}) {
        e->parameters.polyphony = limit;
        e->panic();
        e->setSustain(1, true);
        for (int i = 0; i < 40; ++i) {
            e->noteOn(48 + i % 12, 1, .1);
            e->noteOff(48 + i % 12, 1);
            for (int j = 0; j < 64; ++j)
                e->next();
            check(e->activeVoices() <= limit, "sustain exceeded budget");
        }
        e->setSustain(1, false);
        for (int i = 0; i < 4000; ++i)
            e->next();
        check(e->activeVoices() == 0, "sustain left stolen notes active");
    }
    std::cout
        << "PASS: live spectral equivalence, staggered capture/latency, distributed frame schedule, voice budgets, smooth replacement, sustain and panic.\n";
}
