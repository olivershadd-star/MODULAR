#include "LoopSync.h"
#include <cassert>
#include <iostream>
using namespace anks;
int main() {
    Sample sample;
    sample.rate = 48000;
    sample.mono.resize(4800);
    sample.left.resize(4800);
    sample.right.resize(4800);
    for (size_t i = 0; i < sample.mono.size(); ++i) {
        sample.mono[i] = float(.25 * std::sin(i * .05));
        sample.left[i] = sample.mono[i];
        sample.right[i] = sample.mono[i] * .5f;
    }
    performance::Loops loops;
    loops.prepare(48000);
    loops.set(0, &sample, false, false, .2, 0, true, 1, 0);
    loops.clock(120, 0);
    loops.sequence(0, true, false, false);
    for (int i = 0; i < 1000; ++i)
        assert(loops.next(true).left == 0);
    loops.trigger(0, 127, 20);
    double full = 0;
    for (int i = 0; i < 4800; ++i) {
        auto y = loops.next(true);
        full += std::abs(y.left);
        assert(std::abs(y.right - y.left * .5) < 1e-8);
        if (i == 20)
            loops.release(0, 20); // One-shot ignores note off.
    }
    assert(full > 500);
    for (int i = 0; i < 6000; ++i)
        assert(loops.next(true).left == 0);
    loops.sequence(0, true, false, true);
    loops.trigger(0, 127, 21);
    loops.release(0, 20); // An old gate cannot stop a newer trigger.
    double held = 0;
    for (int i = 0; i < 500; ++i)
        held += std::abs(loops.next(true).left);
    assert(held > 10);
    loops.release(0, 21);
    for (int i = 0; i < 1000; ++i)
        loops.next(true);
    assert(loops.next(true).left == 0);
    loops.sequenceParameter(0, 1, .2);
    loops.sequenceParameter(0, 2, .4);
    loops.trigger(0, 64, 22, 72);
    for (int i = 0; i < 1000; ++i) {
        const auto y = loops.next(true);
        assert(std::isfinite(y.left) && std::abs(y.left) <= .25);
    }
    loops.stopSequence();
    assert(loops.next(true).left == 0);
    std::cout << "KINETAKT uses Modular loop reader: gates/one-shots/regions/stereo OK\n";
}
