#include "AudioPostRack.h"
#include "LoopSync.h"
#include <iostream>
#include <new>
#include <stdexcept>
using namespace anks;
static bool tracking = false;
static int allocations = 0;
void* operator new(size_t size) {
    if (tracking)
        ++allocations;
    if (auto* p = std::malloc(size ? size : 1))
        return p;
    throw std::bad_alloc();
}
void* operator new[](size_t size) { return ::operator new(size); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }
void operator delete[](void* p, size_t) noexcept { std::free(p); }
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void checkBypass() {
    AudioPostRack rack;
    rack.prepare(48000);
    PostRackSettings p;
    rack.configure(p, 120, 0);
    for (int i = 0; i < 2048; ++i) {
        const Stereo x{.2 * std::sin(i * .05), -.1 * std::cos(i * .07)};
        const auto y = rack.next(x);
        check(x.left == y.left && x.right == y.right, "disabled post rack changed audio");
    }
    check(!rack.active(), "disabled post rack remains active");
}
void checkFilterAndOrder() {
    AudioPostRack rack, reverse;
    rack.prepare(48000);
    reverse.prepare(48000);
    PostRackSettings p;
    p.enabled = true;
    p.tone.type = Module::Filter;
    p.tone.cutoff = 300;
    p.tone.q = .707;
    p.tone.lfoDepth = 0;
    p.tone.mix = 1;
    p.fx.type = Module::FxRack;
    p.fx.fx.kind = {1, 0};
    p.fx.fx.value[0][0] = .9;
    p.fx.mix = 1;
    rack.configure(p, 120, 0);
    p.reverse = true;
    reverse.configure(p, 120, 0);
    double difference = 0, energy = 0;
    for (int i = 0; i < 20000; ++i) {
        const Stereo input{.15 * std::sin(i * .01) + .1 * std::sin(i * 2), 0};
        const auto a = rack.next(input), b = reverse.next(input);
        if (i > 10000)
            difference += std::abs(a.left - b.left);
        energy += std::abs(a.left);
        // The reused Airwindows engine retains its existing denormal-prevention noise.
        check(std::isfinite(a.left) && std::abs(a.right) < 1e-6,
              "post rack lost stereo or became unstable");
    }
    check(energy > 1 && difference > .01, "post modules do not process or cannot reorder");
}
struct InsertCounter {
    int calls = 0;
    static Stereo process(void* context, Stereo x) {
        ++static_cast<InsertCounter*>(context)->calls;
        return {x.left * .5, x.right * .5};
    }
};
void checkSingleInsertRoute() {
    Sample sample;
    sample.rate = 48000;
    sample.mono.assign(48000, .1f);
    performance::Loops loops, reference;
    loops.prepare(48000);
    reference.prepare(48000);
    loops.set(0, &sample, false, false, 2);
    reference.set(0, &sample, false, false, 2);
    loops.clock(120, 0);
    reference.clock(120, 0);
    InsertCounter counter;
    loops.setInsert(0, &counter, InsertCounter::process);
    for (int i = 0; i < 6000; ++i) {
        const auto a = loops.next(true), b = reference.next(true);
        check(a.left == b.left * .5, "insert is not between source and console");
    }
    for (int i = 0; i < 128; ++i) {
        const auto a = loops.next(true, 0, {.2, .4}), b = reference.next(true);
        check(std::abs(a.left - b.left / double(.1f) * .1) < 1e-10,
              "live audition doubled the file or applied insert twice");
    }
    check(counter.calls == 6128, "insert was called more than once per frame");
}
void checkEchoTailAndAllocations() {
    AudioPostRack rack;
    rack.prepare(48000);
    PostRackSettings p;
    p.enabled = true;
    p.tone.type = Module::Empty;
    p.fx.type = Module::FxRack;
    p.fx.fx.kind = {6, 0};
    p.fx.fx.value[0] = {.3, .8, 0, 0, 0};
    p.fx.mix = 1;
    double tail = 0;
    tracking = true;
    rack.configure(p, 125, 0);
    for (int i = 0; i < 16000; ++i) {
        const auto y = rack.next(i == 1000 ? Stereo{.3, .15} : Stereo{});
        if (i > 1001)
            tail += std::abs(y.left);
    }
    p.enabled = false;
    rack.configure(p, 125, 1);
    for (int i = 0; i < 6000; ++i)
        rack.next({});
    tracking = false;
    const auto y = rack.next({.2, -.1});
    check(tail > .01, "downstream delay did not retain its tail after source silence");
    check(!rack.active() && y.left == .2 && y.right == -.1, "disabled rack failed to settle to bypass");
    check(allocations == 0, "post rack allocated in audio processing");
}
void checkInsertTailAfterGate() {
    Sample sample;
    sample.rate = 48000;
    sample.mono.assign(48000, 0);
    sample.mono[100] = .3f;
    AudioPostRack rack;
    rack.prepare(48000);
    PostRackSettings p;
    p.enabled = true;
    p.fx.fx.kind = {6, 0};
    p.fx.fx.value[0] = {.3, .8, 0, 0, 0};
    p.fx.mix = 1;
    rack.configure(p, 120, 0);
    performance::Loops loops;
    loops.prepare(48000);
    loops.set(0, &sample, false, false, 2);
    loops.sequence(0, true, false, true, true);
    loops.clock(120, 0);
    loops.setInsert(0, &rack, [](void* context, Stereo x) {
        return static_cast<AudioPostRack*>(context)->next(x);
    });
    loops.trigger(0, 127, 1);
    double tail = 0;
    for (int i = 0; i < 2500; ++i) {
        if (i == 128)
            loops.release(0, 1);
        const auto y = loops.next(true);
        if (i > 500)
            tail += std::abs(y.left);
    }
    check(tail > .01, "sampler gate cut the downstream delay tail");
}
void checkTransparentInsertKeepsGate() {
    Sample sample;
    sample.rate = 48000;
    sample.mono.assign(48000, .2f);
    performance::Loops loops, reference;
    loops.prepare(48000);
    reference.prepare(48000);
    for (auto* reader : {&loops, &reference}) {
        reader->set(0, &sample, false, false, 2);
        reader->sequence(0, true, false, true, true);
        reader->clock(120, 0);
    }
    loops.setInsert(0, nullptr, [](void*, Stereo x) { return x; });
    for (int i = 0; i < 6000; ++i) {
        if (i == 2000 || i == 4000)
            for (auto* reader : {&loops, &reference})
                reader->trigger(0, 100, i);
        if (i == 2500 || i == 4500)
            for (auto* reader : {&loops, &reference})
                reader->release(0, i - 500);
        const auto a = loops.next(true), b = reference.next(true);
        check(std::abs(a.left - b.left) < 1e-10,
              "transparent insert changed the sampler gate or attack envelope");
    }
}
int main() {
    try {
        checkBypass();
        checkFilterAndOrder();
        checkSingleInsertRoute();
        checkEchoTailAndAllocations();
        checkInsertTailAfterGate();
        checkTransparentInsertKeepsGate();
        std::cout << "PASS post rack: exact bypass, filter, FX and serial reordering\n";
        return 0;
    } catch (const std::exception& e) {
        tracking = false;
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
