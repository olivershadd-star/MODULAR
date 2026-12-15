#include "Engine.h"
#include <iostream>
#include <memory>
#include <stdexcept>
void check(bool b, const char* s) {
    if (!b)
        throw std::runtime_error(s);
}
int main() {
    try {
        anks::MorphSource osc;
        osc.prepare(48000);
        double variation = 0;
        for (int note : {12, 60, 96, 120}) {
            double frequency = anks::midiHz(note);
            osc.reset(0, 0);
            osc.configure(frequency, 0);
            double previous = 0;
            for (int n = 0; n < 96000; ++n) {
                osc.configure(frequency, double(n) / 96000);
                double y = osc.next();
                check(std::isfinite(y) && std::abs(y) < .4, "morph runaway");
                variation += std::abs(y);
                previous = y;
            }
        }
        check(variation > 100, "morph silent");
        const auto& table = anks::NativeWavetable::shared();
        double last = table.read(.137, 0, 261.6, 48000);
        for (int i = 1; i <= 10000; ++i) {
            double value = table.read(.137, i / 10000., 261.6, 48000);
            check(std::abs(value - last) < .001, "morph jumps between frames");
            last = value;
        }
        anks::MorphSource smooth, still;
        smooth.prepare(48000);
        still.prepare(48000);
        smooth.configure(261.6, 0);
        still.configure(261.6, 0);
        for (int i = 0; i < 5000; ++i) {
            smooth.next();
            still.next();
        }
        smooth.configure(261.6, 1);
        check(std::abs(smooth.next() - still.next()) < .002, "abrupt morph knob change clicks");
        auto e = std::make_unique<anks::Engine>();
        anks::Sample wave;
        wave.mono.assign(50000, .7f);
        e->sample = &wave;
        auto& p = e->parameters;
        p.morphSource = true;
        p.useSample = true;
        p.rack.enabled = true;
        p.noSource = true;
        p.oscMorph = 0;
        p.fm.enabled = true;
        for (auto& m : p.rack.modules)
            m.type = 0;
        e->prepare(48000);
        e->noteOn(60, 1, 1);
        anks::MorphSource reference;
        reference.prepare(48000);
        reference.reset(0, 0);
        reference.configure(anks::midiHz(60), 0);
        for (int n = 0; n < 24000; ++n) {
            if (n % 128 == 0)
                e->beginBlock();
            auto y = e->nextStereo();
            check(std::abs(y.left - reference.next()) < 1e-12 && y.left == y.right,
                  "morph layered WAV/FM or changed envelope");
        }
        std::cout << "PASS: continuous band-limited morph, pitch range and exclusive source chain.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
