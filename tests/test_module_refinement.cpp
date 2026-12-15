#include "Engine.h"
#include "SemiModularReference.h"
#include <iostream>
#include <memory>
#include <stdexcept>
void check(bool v, const char* m) {
    if (!v)
        throw std::runtime_error(m);
}
double referenceDelay(double sr, double hz, const anks::BodyParameters& p) {
    hz = std::clamp(hz, 20., sr / 8);
    double w = 2 * anks::pi * hz / sr, q = 1 - std::clamp(p.brightness, .05, 1.),
           phase = std::atan2(q * std::sin(w), 1 - q * std::cos(w)), lo = 1,
           hi = std::min(double(anks::Resonator::capacity - 2), sr / hz + 2);
    for (int i = 0; i < 36; ++i) {
        double d = (lo + hi) * .5, n = std::floor(d), f = d - n;
        double lag = n * w + std::atan2(f * std::sin(w), 1 - f + f * std::cos(w)) + phase;
        if (lag < (p.odd ? anks::pi : 2 * anks::pi))
            lo = d;
        else
            hi = d;
    }
    return (lo + hi) * .5;
}
int main() {
    double error = 0;
    auto r = std::make_unique<anks::Resonator>();
    for (double sr : {22050., 44100., 48000., 96000., 192000.}) {
        r->prepare(sr);
        for (int i = 0; i < 250; ++i)
            for (double bright : {.05, .1, .55, .8, 1.})
                for (bool odd : {false, true}) {
                    double hz = 10 * std::exp2(i / 22.);
                    anks::BodyParameters p;
                    p.brightness = bright;
                    p.odd = odd;
                    r->tune(hz, p);
                    error = std::max(error, std::abs(r->delaySamples() - referenceDelay(sr, hz, p)));
                }
    }
    check(error < 1e-7, "analytical tuning differs from reference");
    for (double sr : {44100., 48000., 96000.})
        for (int type : {1, 4, 9}) {
            auto m = std::make_unique<anks::StereoRackModule>();
            m->prepare(sr);
            anks::RackParameters p;
            p.type = type;
            p.mix = 1;
            p.smDrone = true;
            m->configure(p, 110, 120, 0, true);
            m->setGate(true);
            double energy = 0;
            for (int i = 0; i < int(sr); ++i) {
                if (i % 128 == 0) {
                    double t = double(i) / sr;
                    p.grainSize = .01 + .24 * t;
                    p.density = 1 + 63 * t;
                    p.position = t;
                    p.scatter = t;
                    p.smCutoff = 30 + 17970 * t;
                    p.smResonance = t;
                    p.body[0].decay = .05 + 7.95 * t;
                    p.body[0].brightness = .05 + .95 * t;
                    m->configure(p, 110, 120, 0);
                }
                double x = .1 * std::sin(2 * anks::pi * 220 * i / sr);
                auto y = m->next({x, .7 * x});
                check(std::isfinite(y.left) && std::isfinite(y.right), "swept module nonfinite");
                check(std::abs(y.left) <= 16 && std::abs(y.right) <= 16, "swept module unbounded");
                energy += y.left * y.left;
            }
            check(energy > 1e-5, "swept module silent");
        }
    double semiError = 0;
    for (double sr : {44100., 48000., 96000.})
        for (bool triangle : {false, true}) {
            anks::SemiModular now;
            reference::SemiModular old;
            now.prepare(sr);
            old.prepare(sr);
            anks::RackParameters p;
            p.smLfoShape = triangle;
            p.smDrone = true;
            now.configure(p);
            old.configure(p);
            now.setGate(true);
            old.setGate(true);
            for (int i = 0; i < int(sr); ++i) {
                if (i % 128 == 0) {
                    p.smLfoRate = .02 + 29.98 * i / sr;
                    p.smResonance = .95 * i / sr;
                    now.configure(p);
                    old.configure(p);
                }
                double x = .2 * std::sin(2 * anks::pi * 220 * i / sr);
                semiError = std::max(semiError, std::abs(now.next(x, p) - old.next(x, p)));
            }
        }
    check(semiError < 1e-8, "semi oscillator changed filter sound");
    std::cout << "Semi-modular reference maximum error: " << semiError << '\n';
    // Normalisation must keep sixteen overlapping grains bounded by the source.
    auto m = std::make_unique<anks::StereoRackModule>();
    m->prepare(48000);
    anks::RackParameters p;
    p.type = 4;
    p.mix = 1;
    p.grainSize = .25;
    p.density = 64;
    p.position = 0;
    p.scatter = 1;
    m->configure(p, 110, 120, 0, true);
    for (int i = 0; i < 96000; ++i) {
        auto y = m->next({.2, .1});
        check(y.left >= 0 && y.left <= .200001 && y.right <= .100001, "grain overlap amplified input");
    }
    std::cout << "PASS: analytical resonance tuning reference (maximum sample error " << error
              << "), parameter sweeps and granular overlap bound.\n";
}
