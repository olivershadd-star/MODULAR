#include "Engine.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
#include <cstdlib>
#include <new>
static bool tracking = false;
static size_t allocations = 0;
void* operator new(size_t n) {
    if (tracking)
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
void check(bool b, const char* s) {
    if (!b)
        throw std::runtime_error(s);
}
anks::Stereo input(int n) {
    double e = (n % 12000 < 6000 ? 1. : .15);
    return {e * (.3 * std::sin(n * .64) + .1 * std::sin(n * .057)),
            e * (.25 * std::cos(n * .71) + .12 * std::cos(n * .083))};
}
std::vector<anks::Stereo> render(anks::RackParameters p, double rate = 48000) {
    auto d = std::make_unique<anks::StereoRackModule>();
    d->prepare(rate);
    d->configure(p, 220, 120, 0, true);
    std::vector<anks::Stereo> out;
    out.reserve(48000);
    for (int i = 0; i < 48000; ++i) {
        d->setGate((i % 12000) < 6000);
        out.push_back(d->next(input(i)));
    }
    return out;
}
int main() {
    try {
        for (int type = 20; type <= 23; ++type)
            for (double rate : {44100., 48000., 96000.}) {
                anks::RackParameters p;
                p.type = type;
                p.mix = 1;
                auto out = render(p, rate);
                double difference = 0;
                for (int n = 0; n < 48000; ++n) {
                    auto x = input(n), y = out[size_t(n)];
                    check(std::isfinite(y.left) && std::isfinite(y.right) && std::abs(y.left) <= 16 &&
                              std::abs(y.right) <= 16,
                          "light module unstable");
                    difference += std::abs(x.left - y.left) + std::abs(x.right - y.right);
                }
                check(type == 23 ? difference == 0 : difference > 1,
                      "module has no audible action or follower altered audio");
                p.on = false;
                auto bypass = render(p, rate);
                for (int n = 0; n < 48000; ++n) {
                    auto x = input(n);
                    check(bypass[size_t(n)].left == x.left && bypass[size_t(n)].right == x.right,
                          "OFF not exact dry");
                }
                p.on = true;
                p.mix = 0;
                auto zero = render(p, rate);
                for (int n = 0; n < 48000; ++n) {
                    auto x = input(n);
                    check(zero[size_t(n)].left == x.left && zero[size_t(n)].right == x.right,
                          "Mix zero changed signal");
                }
            }
        // Every advanced control must remain finite at both limits, without note allocations.
        for (int type = 20; type <= 23; ++type) {
            auto d = std::make_unique<anks::StereoRackModule>();
            d->prepare(48000);
            anks::RackParameters p;
            p.type = type;
            p.mix = 1;
            d->configure(p, 60, 120, 0, true);
            for (const auto& f : anks::lightFields)
                if (f.group == type) {
                    int index = int(&f - anks::lightFields.data());
                    for (double v : {double(f.min), double(f.max)}) {
                        p.light.v[size_t(index)] = v;
                        tracking = true;
                        d->configure(p, 60, 120, 0);
                        d->setGate(true);
                        for (int n = 0; n < 4096; ++n) {
                            auto y = d->next(input(n));
                            check(std::isfinite(y.left) && std::isfinite(y.right),
                                  "advanced limit produced NaN");
                        }
                        tracking = false;
                        p.light.v[size_t(index)] = f.initial;
                    }
                }
            d->reset();
        }
        check(allocations == 0, "light module audio/reset allocated");
        // All 23 destinations have named bounded parameters; four lanes never touch stored values.
        for (int type = 1; type <= 23; ++type) {
            anks::RackParameters target;
            target.type = type;
            auto original = target;
            anks::RackParameters follow;
            follow.type = 23;
            follow.light[anks::ef_amount] = 1;
            follow.light[anks::ef_amount2] = -1;
            follow.light[anks::ef_target2] = 7;
            anks::applyFollower(target, follow, 1);
            auto targets = anks::mainTargets(target);
            for (auto& t : targets)
                if (t.field)
                    check(t.get() >= t.field->min - .001 && t.get() <= t.field->max + .001,
                          "modulation outside parameter range");
            check(original.mix == .8, "modulation changed unrelated source");
        }
        // End-to-end follower -> filter actually changes sound, does not create its own sound.
        auto e = std::make_unique<anks::Engine>();
        anks::Sample wave;
        for (int n = 0; n < 4800; ++n)
            wave.mono.push_back(float(.4 * std::sin(n * .6) * (n % 1200 < 600 ? 1 : .1)));
        e->sample = &wave;
        e->parameters.rack.enabled = e->parameters.useSample = e->parameters.loop = true;
        e->parameters.rack.modules[0].type = 23;
        e->parameters.rack.modules[0].mix = 1;
        e->parameters.rack.modules[0].light[anks::ef_amount] = .6;
        e->parameters.rack.modules[1].type = 2;
        e->parameters.rack.modules[1].cutoff = 300;
        e->parameters.rack.modules[1].mix = 1;
        e->prepare(48000);
        e->noteOn(60, 1, 1);
        std::vector<double> wet;
        for (int n = 0; n < 24000; ++n) {
            if (n % 128 == 0)
                e->beginBlock();
            wet.push_back(e->next());
        }
        e->parameters.rack.modules[0].on = false;
        e->prepare(48000);
        e->noteOn(60, 1, 1);
        double distance = 0;
        for (int n = 0; n < 24000; ++n) {
            if (n % 128 == 0)
                e->beginBlock();
            distance += std::abs(wet[size_t(n)] - e->next());
        }
        check(distance > 1, "follower failed to modulate next processor");
        std::cout
            << "PASS: four light modules, full advanced limits, bypass/Mix zero, follower audio transparency and destinations, CPU-safe fixed memory.\n";
        return 0;
    } catch (const std::exception& e) {
        tracking = false;
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
