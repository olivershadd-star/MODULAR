#include "MixerCore.h"
#include "LoopSync.h"
#include <iostream>
#include <stdexcept>
void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
#include "test_console_tone.h"
int main() {
    checkConsoleTone();
    checkConsoleAutomation();
    anks::performance::StereoGain gain;
    gain.prepare(48000, 0, 0);
    auto y = gain.next({.25, -.125});
    require(y.left == .25 && y.right == -.125, "neutral mixer changed samples");
    gain.target(-6.020599913279624, 0);
    for (int i = 0; i < 10000; ++i)
        y = gain.next({1, 1});
    require(std::abs(y.left - .5) < 1e-6 && std::abs(y.right - .5) < 1e-6, "dB gain");
    gain.target(0, -1);
    for (int i = 0; i < 10000; ++i)
        y = gain.next({1, 1});
    require(y.left > .99999 && y.right < 1e-6, "left balance");
    gain.target(0, 1);
    auto first = gain.next({1, 1});
    require(first.left > .9 && first.right < .1, "pan jumped instead of smoothing");
    for (int i = 0; i < 10000; ++i)
        y = gain.next({1, 1});
    require(y.left < 1e-6 && y.right > .99999, "right balance");
    anks::Sample wave;
    wave.rate = 48000;
    wave.mono.assign(96000, .2f);
    anks::performance::Loops loops;
    loops.prepare(48000);
    loops.set(0, &wave, false, false, 4, 0, true, 1, -1);
    loops.clock(120, 0);
    for (int i = 0; i < 16000; ++i)
        y = loops.next(true);
    require(y.left > .19 && std::abs(y.right) < 1e-7, "loop balance");
    require(loops.peak(0) > .19 && loops.peak(1) == 0, "per-loop meters");
    loops.set(0, &wave, true, false, 4, 0, true, 1, -1);
    for (int i = 0; i < 16000; ++i)
        y = loops.next(true);
    loops.clock(120, 1);
    y = loops.next(true);
    require(std::abs(y.left) < 1e-8 && loops.peak(0) == 0, "mute meter");
    std::cout << "PASS mixer: neutral samples, gain, balance, smoothing, loop meters and mute\n";
}
