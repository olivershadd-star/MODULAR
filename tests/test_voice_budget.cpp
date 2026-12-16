#include "Engine.h"
#include "SpectralHoldReference.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
void check(bool v, const char* m) {
    if (!v)
        throw std::runtime_error(m);
}
// 1.12.1 : rack avec queue longue (reverb FX Rack, 6 s prevues) derriere un filtre.
static std::unique_ptr<anks::Engine> tailRack(int fxKind) {
    auto e = std::make_unique<anks::Engine>();
    auto& p = e->parameters;
    p.rack.enabled = true;
    p.waveform = 3;
    p.release = .05;
    p.polyphony = 16;
    p.rack.modules[0].type = Module::Filter;
    p.rack.modules[1].type = Module::FxRack;
    p.rack.modules[1].mix = .8;
    p.rack.modules[1].fx.on[0] = true;
    p.rack.modules[1].fx.kind[0] = fxKind;
    e->prepare(48000);
    e->prepareFx(1);
    return e;
}
static double run(anks::Engine& e, int frames) {
    double top = 0;
    for (int n = 0; n < frames; ++n) {
        if (n % 128 == 0)
            e.beginBlock();
        top = std::max(top, std::abs(e.next()));
    }
    return top;
}
// Une note devenue inaudible n'est plus calculee pendant toute sa queue prevue.
static void silentVoicesStop() {
    auto e = tailRack(7);
    e->noteOn(48, 1, 1);
    run(*e, 4800);
    e->noteOff(48, 1);
    run(*e, 48000 * 3);
    check(e->activeVoices() == 0, "silent released voice still computed");
    // Jeu rythmique : 3 notes par seconde ne doivent plus remplir les 16 voix.
    auto r = tailRack(7);
    int most = 0;
    for (int hit = 0; hit < 18; ++hit) {
        r->noteOn(48 + hit % 5, 1, 1);
        run(*r, 2400);
        r->noteOff(48 + hit % 5, 1);
        run(*r, 13600);
        most = std::max(most, r->activeVoices());
    }
    check(most <= 6, "rhythmic playing piles up silent voices");
}
// Un echo qui revient apres un silence n'est jamais coupe.
static void echoReturnsAfterSilence() {
    auto e = std::make_unique<anks::Engine>();
    auto& p = e->parameters;
    p.rack.enabled = true;
    p.waveform = 3;
    p.release = .02;
    p.rack.modules[0].type = Module::Delay;
    p.rack.modules[0].time = 1.2;
    p.rack.modules[0].feedback = .5;
    p.rack.modules[0].mix = .8;
    e->prepare(48000);
    e->noteOn(48, 1, 1);
    run(*e, 2400);
    e->noteOff(48, 1);
    run(*e, int(48000 * 1.1));
    check(e->activeVoices() == 1, "voice cut before its echo returned");
    check(run(*e, int(48000 * .3)) > 1e-3, "echo lost after silence");
}
// Les emplacements vides sont sautes sans changer le son.
static void emptySlotsUnchanged() {
    auto render = [](bool sleepingInsteadOfEmpty) {
        auto e = std::make_unique<anks::Engine>();
        auto& p = e->parameters;
        p.rack.enabled = true;
        p.waveform = 3;
        for (int i = 0; i < 8; ++i) {
            p.rack.modules[size_t(i)].type =
                i == 3 || sleepingInsteadOfEmpty ? Module::Filter : Module::Empty;
            p.rack.modules[size_t(i)].on = i == 3;
        }
        e->prepare(48000);
        e->noteOn(52, 1, 1);
        std::vector<double> out;
        for (int n = 0; n < 9600; ++n) {
            if (n % 128 == 0)
                e->beginBlock();
            out.push_back(e->next());
        }
        return out;
    };
    check(render(false) == render(true), "skipping empty slots changed the sound");
}
// 1.12.2 : mode Coupe du sequenceur. Un pad WAV de 4 s joue en entier, une note toutes les 0,25 s.
static void chokeKeepsLineClean() {
    static anks::Sample pad;
    pad.mono.resize(48000 * 4);
    for (size_t i = 0; i < pad.mono.size(); ++i)
        pad.mono[i] = float(.3 * std::sin(2 * anks::pi * 220 * double(i) / 48000));
    auto make = [](bool reverb) {
        auto e = std::make_unique<anks::Engine>();
        auto& p = e->parameters;
        p.rack.enabled = true;
        p.useSample = true;
        p.release = .05;
        p.polyphony = 16;
        if (reverb) {
            p.rack.modules[0].type = Module::FxRack;
            p.rack.modules[0].mix = .8;
            p.rack.modules[0].fx.on[0] = true;
            p.rack.modules[0].fx.kind[0] = 7;
        }
        e->sample = &pad;
        e->prepare(48000);
        if (reverb)
            e->prepareFx(0);
        return e;
    };
    // Sans Coupe : les pads se superposent (comportement inchange).
    auto stacked = make(false);
    for (int k = 0; k < 8; ++k) {
        stacked->noteOn(60, 16, 1, k + 1);
        run(*stacked, 12000);
    }
    check(stacked->activeVoices() >= 6, "without Coupe the line no longer overlaps (old behaviour changed)");
    // Avec Coupe : une seule source a la fois, fondu sans saut.
    auto clean = make(false);
    double previous = 0, jump = 0;
    int most = 0;
    for (int k = 0; k < 8; ++k) {
        clean->chokeLine(16);
        clean->noteOn(60, 16, 1, k + 1);
        for (int n = 0; n < 12000; ++n) {
            if (n % 128 == 0)
                clean->beginBlock();
            double y = clean->next();
            if (n > 300)
                jump = std::max(jump, std::abs(y - previous));
            previous = y;
            most = std::max(most, clean->activeVoices());
        }
    }
    check(most <= 2, "Coupe leaves pads stacked");
    check(jump < .05, "Coupe clicks");
    // Avec Coupe et reverb : la queue de la note coupee continue de sonner.
    auto tail = make(true);
    tail->noteOn(60, 16, 1, 1);
    run(*tail, 24000);
    tail->chokeLine(16);
    run(*tail, 2400);
    check(tail->activeVoices() == 1 && run(*tail, 4800) > 1e-3, "Coupe cut the reverb tail");
    tail->noteOff(60, 16, 1);
    run(*tail, 48000 * 4);
    check(tail->activeVoices() == 0, "choked voice never ends");
    // Le clavier (origine 0) n'est jamais coupe par la sequence.
    auto keys = make(false);
    keys->noteOn(48, 1, 1, 0);
    keys->chokeLine(1);
    run(*keys, 4800);
    check(keys->activeVoices() == 1 && run(*keys, 480) > .05, "Coupe silenced a keyboard note");
}
int main() {
    chokeKeepsLineClean();
    silentVoicesStop();
    echoReturnsAfterSilence();
    emptySlotsUnchanged();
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
        << "PASS: Coupe (sequence line), silent voices stop, echoes kept, empty slots skipped, live spectral equivalence, staggered capture/latency, distributed frame schedule, voice budgets, smooth replacement, sustain and panic.\n";
}
