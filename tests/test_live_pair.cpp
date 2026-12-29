#include "Engine.h"
#include "LiveAlignment.h"
#include <memory>
#include <iostream>
#include <stdexcept>
void check(bool good, const char* message) {
    if (!good)
        throw std::runtime_error(message);
}
void setup(anks::Engine& engine) {
    engine.parameters.morphSource = true;
    engine.parameters.polyphony = 8;
    engine.parameters.rack.enabled = true;
    engine.parameters.rack.modules[0].type = anks::Module::Filter;
    engine.prepare(48000);
    engine.noteOn(60, 1, .4);
}
void checkIndependentEngines() {
    auto a = std::make_unique<anks::Engine>();
    auto reference = std::make_unique<anks::Engine>();
    auto b = std::make_unique<anks::Engine>();
    setup(*a);
    setup(*reference);
    setup(*b);
    for (int n = 0; n < 24000; ++n) {
        if (n % 128 == 0) {
            a->beginBlock();
            reference->beginBlock();
            b->beginBlock();
        }
        if (n == 4096)
            b->panic();
        if (n == 8192)
            b->prepare(44100);
        const auto y = a->nextStereo();
        const auto expected = reference->nextStereo();
        if (n < 4096)
            b->nextStereo();
        check(y.left == expected.left && y.right == expected.right,
              "resetting or freezing B altered A samples");
    }
    check(a->activeVoices() == 1, "A note was killed by B reset");
}
void checkParallelLatency() {
    auto delay = std::make_unique<anks::LiveAlignment>();
    for (int n = 0; n < 256; ++n) {
        delay->next(0, {}, 63);
        delay->next(1, {}, 0);
    }
    for (int n = 0; n < 200; ++n) {
        const auto a = delay->next(0, {n == 0 ? 1. : 0., 0}, 63);
        const auto b = delay->next(1, {n == 63 ? 1. : 0., 0}, 0);
        check(a.left == b.left && a.right == b.right, "parallel paths are not sample aligned");
    }
}
int main() {
    try {
        checkIndependentEngines();
        checkParallelLatency();
        std::cout << "PASS: independent voices, freeze/reset isolation and parallel latency.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
