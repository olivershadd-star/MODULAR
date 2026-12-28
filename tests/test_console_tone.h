#pragma once
#include "MixerTone.h"
double consoleMagnitude(anks::performance::ChannelTone& tone, double hz) {
    double energy = 0;
    for (int i = 0; i < 16000; ++i) {
        const double x = .1 * std::sin(i * hz * 2 * anks::pi / 48000.);
        const auto y = tone.next({x, -x * .5});
        if (i > 8000)
            energy += y.left * y.left;
        require(std::isfinite(y.left) && std::abs(y.left + y.right * 2) < 1e-10,
                "console tone broke stereo or produced nonfinite samples");
    }
    return std::sqrt(energy);
}
void checkConsoleTone() {
    using anks::performance::ChannelTone;
    ChannelTone neutral;
    neutral.prepare(48000);
    neutral.beginBlock(0, 0, 0, 0);
    for (double x : {0., .123456789, -.8, 1.5}) {
        const auto y = neutral.next({x, -x * .37});
        require(y.left == x && y.right == -x * .37, "neutral console changed samples");
    }
    for (int band = 0; band < 3; ++band) {
        const double hz = band == 0 ? 50 : band == 1 ? 1000 : 14000;
        ChannelTone dry, wet;
        dry.prepare(48000);
        wet.prepare(48000);
        wet.beginBlock(0, band == 0 ? 9 : 0, band == 1 ? 9 : 0, band == 2 ? 9 : 0);
        require(consoleMagnitude(wet, hz) > consoleMagnitude(dry, hz) * 1.8,
                "console EQ band does not affect its range");
    }
    ChannelTone trim;
    trim.prepare(48000);
    trim.beginBlock(-6.020599913, 0, 0, 0);
    anks::Stereo y;
    for (int i = 0; i < 2000; ++i)
        y = trim.next({.2, -.1});
    require(std::abs(y.left - .1) < 1e-8, "input trim is not independent dB gain");
}

void checkConsoleAutomation() {
    for (double rate : {8000., 44100., 48000., 96000., 384000.}) {
        anks::performance::ChannelTone tone;
        tone.prepare(rate);
        for (int i = 0; i < 24000; ++i) {
            if (i % 128 == 0)
                tone.beginBlock(12 * std::sin(i * .001), 12 * std::sin(i * .002),
                                12 * std::cos(i * .003), 12 * std::sin(i * .004));
            const auto y = tone.next({.1 * std::sin(i * .1), .07 * std::cos(i * .07)});
            require(std::isfinite(y.left) && std::isfinite(y.right)
                        && std::abs(y.left) < 100 && std::abs(y.right) < 100,
                    "console EQ unstable under automation");
        }
        tone.beginBlock(0, 0, 0, 0);
        for (int i = 0; i < 12000; ++i)
            tone.next({.123456789, -.34});
        const auto dry = tone.next({.123456789, -.34});
        require(dry.left == .123456789 && dry.right == -.34, "console did not return to exact neutral");
    }
}
