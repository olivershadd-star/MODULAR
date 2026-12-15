#include "Engine.h"
#include "LightweightReference.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
#include <functional>
void check(bool v, const char* m) {
    if (!v)
        throw std::runtime_error(m);
}
using Audio = std::vector<anks::Stereo>;
Audio render(anks::RackParameters p, double sr = 48000, int count = 24000, bool silence = false) {
    auto m = std::make_unique<anks::StereoRackModule>();
    m->prepare(sr);
    p.mix = 1;
    p.smDrone = true;
    m->configure(p, 110, 120, 0, true);
    m->setGate(true);
    Audio out;
    out.reserve(size_t(count));
    uint32_t rng = 17;
    for (int i = 0; i < count; ++i) {
        if (i % 128 == 0) {
            if (p.type == 8)
                p.freezeHold = i >= 4096 && i < 12032;
            m->configure(p, 110, 120, double(i) / sr * 2);
        }
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        double x = silence
                       ? 0
                       : .07 * std::sin(2 * anks::pi * 220 * i / sr) +
                             .03 * std::sin(2 * anks::pi * 1757 * i / sr) + .01 * (rng / 4294967295. - .5);
        auto y = m->next({x, silence ? 0 : .6 * x + .03 * std::sin(2 * anks::pi * 71 * i / sr)});
        check(std::isfinite(y.left) && std::isfinite(y.right) && std::abs(y.left) <= 16 &&
                  std::abs(y.right) <= 16,
              "enriched module nonfinite/unbounded");
        out.push_back(y);
    }
    return out;
}
double difference(const Audio& a, const Audio& b) {
    double result = 0;
    for (size_t i = 0; i < a.size(); ++i)
        result += std::abs(a[i].left - b[i].left) + std::abs(a[i].right - b[i].right);
    return result;
}
int main() {
    double maxError = 0;
    for (double sr : {44100., 48000., 96000.})
        for (int type = 1; type <= 13; ++type) {
            auto now = std::make_unique<anks::RackModule>();
            auto old = std::make_unique<reference::RackModule>();
            now->prepare(sr);
            old->prepare(sr);
            anks::RackParameters p;
            p.type = type;
            p.mix = 1;
            p.smDrone = true;
            p.density = 64;
            p.grainSize = .25;
            now->configure(p, 110, 120, 0, true);
            old->configure(p, 110, 120, 0, true);
            now->setGate(true);
            old->setGate(true);
            double error = 0;
            for (int i = 0; i < int(sr * .5); ++i) {
                if (i % 128 == 0) {
                    p.body[0].brightness = .2 + .6 * i / sr;
                    p.rate = .2 + 2 * i / sr;
                    now->configure(p, 110, 120, 0);
                    old->configure(p, 110, 120, 0);
                }
                double x = .07 * std::sin(2 * anks::pi * 220 * i / sr) +
                           .03 * std::sin(2 * anks::pi * 1757 * i / sr);
                double a = now->next(x), b = old->next(x);
                error = std::max(error, std::abs(a - b));
            }
            if (error > 1e-7)
                std::cerr << "type " << type << " sr " << sr << " error " << error << '\n';
            check(error < 1e-7, "neutral controls changed existing module sound");
            maxError = std::max(maxError, error);
        }
    std::cout << "Neutral reference maximum error: " << maxError << '\n';
    struct Control {
        int type;
        const char* name;
        std::function<void(anks::RackParameters&)> change;
    };
    const Control controls[] = {{13, "fine",
                                 [](auto& p) {
                                     p.fineHz = 7;
                                 }},
                                {13, "damping",
                                 [](auto& p) {
                                     p.color = 300;
                                 }},
                                {13, "motion",
                                 [](auto& p) {
                                     p.motionDepth = .9;
                                 }},
                                {10, "shape",
                                 [](auto& p) {
                                     p.ringShape = 1;
                                 }},
                                {10, "AM",
                                 [](auto& p) {
                                     p.ringOffset = 1;
                                 }},
                                {10, "ring motion",
                                 [](auto& p) {
                                     p.motionDepth = .9;
                                 }},
                                {11, "jitter",
                                 [](auto& p) {
                                     p.crushJitter = 1;
                                 }},
                                {11, "dither",
                                 [](auto& p) {
                                     p.crushDither = 1;
                                 }},
                                {11, "crusher gain",
                                 [](auto& p) {
                                     p.crushDrive = 12;
                                 }},
                                {11, "crusher tone",
                                 [](auto& p) {
                                     p.color = 300;
                                 }},
                                {2, "morph",
                                 [](auto& p) {
                                     p.filterMorph = .8;
                                 }},
                                {2, "follow",
                                 [](auto& p) {
                                     p.filterFollow = 4;
                                 }},
                                {2, "EQ shift",
                                 [](auto& p) {
                                     p.eqShift = 12;
                                 }},
                                {2, "EQ width",
                                 [](auto& p) {
                                     p.eqWidth = 3;
                                 }},
                                {3, "bias",
                                 [](auto& p) {
                                     p.distoBias = .6;
                                 }},
                                {3, "asymmetry",
                                 [](auto& p) {
                                     p.distoAsym = .6;
                                 }},
                                {3, "pre highpass",
                                 [](auto& p) {
                                     p.inputHighpass = 700;
                                 }},
                                {4, "grain window",
                                 [](auto& p) {
                                     p.grainSoftness = 0;
                                 }},
                                {5, "delay spread",
                                 [](auto& p) {
                                     p.delaySpread = .2;
                                 }},
                                {5, "loop saturation",
                                 [](auto& p) {
                                     p.delaySaturation = 0;
                                 }},
                                {5, "loop highpass",
                                 [](auto& p) {
                                     p.inputHighpass = 600;
                                 }},
                                {6, "chorus delay",
                                 [](auto& p) {
                                     p.chorusDelay = .03;
                                 }},
                                {6, "chorus width",
                                 [](auto& p) {
                                     p.chorusWidth = 0;
                                 }},
                                {6, "chorus balance",
                                 [](auto& p) {
                                     p.chorusBalance = 1;
                                 }},
                                {6, "chorus feedback",
                                 [](auto& p) {
                                     p.chorusFeedback = .5;
                                 }},
                                {7, "shifter fine",
                                 [](auto& p) {
                                     p.fineHz = 5;
                                 }},
                                {7, "shifter feedback",
                                 [](auto& p) {
                                     p.shiftFeedback = .5;
                                 }},
                                {7, "shifter movement",
                                 [](auto& p) {
                                     p.motionDepth = .8;
                                 }},
                                {8, "capture fade",
                                 [](auto& p) {
                                     p.freezeAttack = .15;
                                 }},
                                {8, "release fade",
                                 [](auto& p) {
                                     p.freezeRelease = .2;
                                 }},
                                {8, "freeze highpass",
                                 [](auto& p) {
                                     p.freezeHighpass = 700;
                                 }},
                                {8, "freeze lowpass",
                                 [](auto& p) {
                                     p.color = 300;
                                 }},
                                {12, "phaser spread",
                                 [](auto& p) {
                                     p.phaserSpread = .8;
                                 }},
                                {12, "phaser stereo", [](auto& p) {
                                     p.phaserStereo = 1;
                                 }}};
    for (auto& c : controls) {
        anks::RackParameters p;
        p.type = c.type;
        p.time = .03;
        p.feedback = .8;
        p.drive = 18;
        p.cutoff = 700;
        p.depth = .8;
        if (std::string(c.name).find("EQ") != std::string::npos) {
            p.filterMode = 4;
            p.eqGain[1] = 12;
        }
        auto before = render(p);
        c.change(p);
        double delta = difference(before, render(p));
        if (delta < 1e-4)
            std::cerr << "inactive control " << c.name << " difference " << delta << '\n';
        check(delta > 1e-4, "new control has no audible effect");
    }
    for (int type : {7, 10, 13}) {
        anks::RackParameters p;
        p.type = type;
        p.motionDepth = .8;
        auto a = render(p);
        p.motionRate = 7;
        check(difference(a, render(p)) > .01, "motion speed has no effect");
    }
    for (double sr : {44100., 48000., 96000.})
        for (int type = 1; type <= 13; ++type) {
            anks::RackParameters p;
            p.type = type;
            p.fineHz = -20;
            p.motionDepth = 1;
            p.motionRate = 20;
            p.ringShape = 2;
            p.ringOffset = 1;
            p.crushJitter = p.crushDither = 1;
            p.crushDrive = 24;
            p.color = 30;
            p.filterMorph = -1;
            p.filterFollow = 4;
            p.q = 12;
            p.eqShift = 24;
            p.eqWidth = 4;
            p.eqGain.fill(18);
            p.distoBias = .8;
            p.distoAsym = .8;
            p.inputHighpass = 2000;
            p.drive = 36;
            p.grainSoftness = 0;
            p.grainSize = .25;
            p.density = 64;
            p.delaySpread = .3;
            p.delaySaturation = 0;
            p.chorusDelay = .005;
            p.chorusBalance = 1;
            p.chorusFeedback = -.8;
            p.phaserSpread = p.phaserStereo = 1;
            p.fxFeedback = -.95;
            p.freezeAttack = .25;
            p.freezeRelease = 1;
            p.freezeHighpass = 2000;
            p.shiftFeedback = -.8;
            render(p, sr, 16000);
        }
    for (int type : {7, 10, 11, 13}) {
        anks::RackParameters p;
        p.type = type;
        auto silent = render(p, 48000, 5000, true);
        for (auto y : silent)
            check(y.left == 0 && y.right == 0, "neutral module injects sound");
    }
    // Strong feedback must not contaminate the shifter's dry path.
    {
        auto m = std::make_unique<anks::RackModule>();
        m->prepare(48000);
        anks::RackParameters p;
        p.type = 7;
        p.mix = 0;
        p.shiftFeedback = .7;
        m->configure(p, 110, 120, 0, true);
        for (int i = 0; i < 12000; ++i) {
            double x = .1 * std::sin(2 * anks::pi * 440 * i / 48000);
            double expected = i < 63 ? 0 : .1 * std::sin(2 * anks::pi * 440 * (i - 63) / 48000);
            check(std::abs(m->next(x) - expected) < 1e-8, "shifter feedback leaked into dry path");
        }
    }
    std::cout
        << "PASS: all new controls affect audio; motion rate; 39 extreme module/rate cases; neutral silence; independent dry path.\n";

    // Leaving EQ starts from its last contribution rather than reviving stale filter states.
    {
        auto m = std::make_unique<anks::RackModule>();
        m->prepare(48000);
        anks::RackParameters p;
        p.type = 2;
        p.filterMode = 4;
        p.eqGain[0] = 12;
        p.mix = 1;
        m->configure(p, 220, 120, 0, true);
        double previous = 0;
        for (int i = 0; i < 2048; ++i)
            previous = m->next(.1 * std::sin(2 * anks::pi * 220 * i / 48000));
        p.filterMode = 0;
        p.cutoff = 500;
        p.q = 12;
        m->configure(p, 220, 120, 0);
        check(std::abs(m->next(.123) - previous) < 1e-12, "EQ/filter transition discontinuity");
        for (int i = 0; i < 4096; ++i)
            check(std::isfinite(m->next(.1)), "filter transition unstable");
    }

    {
        auto m = std::make_unique<anks::RackModule>();
        m->prepare(48000);
        anks::RackParameters p;
        p.type = 7;
        p.mix = 0;
        m->configure(p, 110, 120, 0, true);
        for (int i = 0; i < 12000; ++i) {
            if (i == 2048 || i == 4096 || i == 4128) {
                p.shiftFeedback = i == 2048 ? .7 : i == 4096 ? 0 : .5;
                m->configure(p, 110, 120, 0);
            }
            double expected = i < 63 ? 0 : .1 * std::sin(2 * anks::pi * 440 * (i - 63) / 48000);
            check(std::abs(m->next(.1 * std::sin(2 * anks::pi * 440 * i / 48000)) - expected) < 1e-8,
                  "feedback transition changed shifter dry path");
        }
    }
    {
        auto m = std::make_unique<anks::StereoRackModule>();
        m->prepare(48000);
        anks::RackParameters p;
        p.type = 5;
        p.time = 2;
        p.delaySpread = .3;
        p.feedback = .95;
        p.delaySaturation = 0;
        p.mix = 1;
        m->configure(p, 110, 120, 0, true);
        double energy = 0;
        for (int i = 0; i < 192000; ++i) {
            auto y = m->next({i < 32 ? .2 : 0, i < 32 ? .2 : 0});
            check(std::isfinite(y.left) && std::isfinite(y.right) && std::abs(y.left) < 16 &&
                      std::abs(y.right) < 16,
                  "long stereo delay unstable");
            if (i > 96000)
                energy += y.left * y.left + y.right * y.right;
        }
        check(energy > .01, "long stereo delay lost echoes");
    }
    {
        auto m = std::make_unique<anks::RackModule>();
        m->prepare(48000);
        anks::RackParameters p;
        p.type = 8;
        p.mix = 1;
        p.freezeAttack = .02;
        p.freezeRelease = .05;
        m->configure(p, 110, 120, 0, true);
        double tail = 0, end = 0;
        for (int i = 0; i < 72000; ++i) {
            if (i == 4096 || i == 12032) {
                p.freezeHold = i == 4096;
                m->configure(p, 110, 120, 0);
            }
            double y = m->next(i < 8192 ? .1 * std::sin(2 * anks::pi * 750 * i / 48000) : 0);
            check(std::isfinite(y), "freeze release nonfinite");
            if (i > 12032 && i < 20000)
                tail += y * y;
            if (i > 60000)
                end += y * y;
        }
        check(tail > .01 && end < 1e-8, "freeze fade did not release captured tail");
    }
}
