#include "Engine.h"
#include <memory>
#include <iostream>
#include <stdexcept>
void check(bool v, const char* m) {
    if (!v)
        throw std::runtime_error(m);
}
int main() {
    // The same input-connected module never starts an autonomous voice on silence.
    for (int type : {14, 15})
        for (double sr : {44100., 48000., 96000.}) {
            auto m = std::make_unique<anks::StereoRackModule>();
            m->prepare(sr);
            anks::RackParameters p;
            p.type = type;
            p.mix = 1;
            p.inputConnected = true;
            p.wtPosition = .7;
            p.genIndex = 4;
            m->configure(p, 220, 120, 0, true);
            double energy = 0, change = 0;
            for (int i = 0; i < 8192; ++i) {
                m->setSourceEnvelope(1);
                auto y = m->next({0, 0});
                check(y.left == 0 && y.right == 0, "silent input invented a source");
            }
            for (int i = 0; i < 16384; ++i) {
                double x = .1 * std::sin(2 * anks::pi * 233 * i / sr);
                auto y = m->next({x, 0});
                check(std::isfinite(y.left) && std::abs(y.left) <= 16, "generator unsafe");
                check(y.right == 0, "generator stereo leak");
                energy += y.left * y.left;
                change += std::abs(y.left - x);
            }
            check(energy > .01 && change > 1, "input processing inactive");
            for (int i = 0; i < 32768; ++i)
                m->next({0, 0});
            auto silent = m->next({0, 0});
            check(std::abs(silent.left) < 1e-8, "silent input did not settle");
            p.inputConnected = false;
            m->reset();
            m->configure(p, 220, 120, 0, true);
            energy = 0;
            for (int i = 0; i < 8192; ++i) {
                m->setSourceEnvelope(1);
                auto y = m->next({});
                energy += y.left * y.left;
                check(std::abs(y.left - y.right) < 1e-12, "mono source stereo differs");
            }
            check(energy > 1, "source mode silent");
            p.on = false;
            m->configure(p, 220, 120, 0);
            for (int i = 0; i < 16384; ++i)
                m->next({});
            auto bypass = m->next({.123, -.25});
            check(bypass.left == .123 && bypass.right == -.25, "generator bypass not transparent");
        }
    // Connectivity follows enabled generators in rack order, independent of audio samples.
    anks::RackConfig rack;
    rack.enabled = true;
    rack.modules[0].type = 14;
    rack.modules[1].type = 15;
    check(!anks::generatorHasInput(rack, 0, false), "first source misrouted");
    check(anks::generatorHasInput(rack, 1, false), "second generator ignores upstream");
    check(anks::generatorHasInput(rack, 0, true), "external source ignored");
    rack.modules[0].on = false;
    check(!anks::generatorHasInput(rack, 1, false), "OFF generator establishes input");
    // Real engine, two source types, all eight slots, release and reorder.
    for (int type : {14, 15}) {
        auto e = std::make_unique<anks::Engine>();
        auto& p = e->parameters;
        p.noSource = true;
        p.polyphony = 8;
        p.rack.enabled = true;
        p.release = .02;
        const int types[] = {type, 3, 4, 2, 10, 6, 13, 15};
        for (int i = 0; i < 8; ++i) {
            p.rack.modules[size_t(i)].type = types[i];
            p.rack.modules[size_t(i)].mix = .35;
        }
        e->prepare(48000);
        for (int i = 0; i < 8; ++i)
            e->noteOn(48 + i, 1, .3);
        double power = 0;
        for (int i = 0; i < 24000; ++i) {
            if (i % 128 == 0) {
                if (i == 12800)
                    p.rack.order = 40319;
                e->beginBlock();
            }
            auto y = e->nextStereo();
            check(std::isfinite(y.left) && std::abs(y.left) <= .98, "eight-module chain unsafe");
            power += y.left * y.left;
        }
        check(power > .01, "eight-module source chain silent");
        for (int i = 0; i < 8; ++i)
            e->noteOff(48 + i, 1);
        for (int i = 0; i < 48000 * 36; ++i) {
            if (i % 128 == 0)
                e->beginBlock();
            e->nextStereo();
        }
        check(e->activeVoices() == 0, "generator voices do not release");
    }
    std::cout
        << "PASS: FM/wavetable source and input modes at 3 rates, silent input, stereo, bypass, structural routing, eight voices/eight slots/reorder/release.\n";
}
