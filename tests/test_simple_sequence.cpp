#include "SimpleSequencer.h"
#include "Engine.h"
#include <iostream>
#include <memory>
#include <new>
#include <cstdlib>
#include <stdexcept>
#include <vector>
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
using namespace anks::simple;
struct Timed {
    int at, note, velocity, origin;
    bool operator==(const Timed&) const = default;
};
std::vector<Timed> render(int block, double sourceSeconds = 0) {
    Pattern p;
    for (int i = 0; i < 16; ++i)
        p.steps[size_t(i)] = {i % 3 != 1, i % 7 - 3, 60 + i};
    Player player;
    std::vector<Timed> out;
    for (int base = 0; base < 192000; base += block)
        player.process(p, std::min(block, 192000 - base), 48000, 120, true, 60, sourceSeconds,
                       [&](Event e) { out.push_back({base + e.offset, e.note, e.velocity, e.origin}); });
    return out;
}
int main() {
    try {
        Player aligned;
        Pattern alignedPattern;
        for (auto& step : alignedPattern.steps)
            step.on = true;
        aligned.alignStart(1.125, 48000, 120);
        std::vector<Event> alignedEvents;
        aligned.process(alignedPattern, 6000, 48000, 120, true, 60, 0,
                        [&](Event e) { alignedEvents.push_back(e); });
        check(!alignedEvents.empty() && alignedEvents[0].offset == 3000,
              "second rack did not join shared sixteenth grid");
        check(aligned.currentStep() == 5, "second rack started at step zero instead of shared phase");
        auto reference = render(128);
        for (int block : {1, 7, 64, 127, 1024, 8192})
            check(render(block) == reference, "sequence depends on host block size");
        auto longWav = render(128, .7);
        for (int block : {1, 511, 8192})
            check(render(block, .7) == longWav, "one-shot release depends on block size");
        Pattern p;
        Player seq;
        std::vector<Timed> notes;
        seq.process(p, 48000, 48000, 120, true, 72, .5,
                    [&](Event e) { notes.push_back({e.offset, e.note, e.velocity, e.origin}); });
        check(notes.size() == 2 && notes[0].at == 0 && notes[0].note == 72 && notes[0].velocity == 127 &&
                  notes[1].at == 24000,
              "root/default velocity/full WAV duration failed");
        seq.reset();
        p.steps[0].transpose = 12;
        notes.clear();
        seq.process(p, 48000, 48000, 120, true, 60, .5,
                    [&](Event e) { notes.push_back({e.offset, e.note, e.velocity, e.origin}); });
        check(notes.size() == 2 && notes[0].note == 72 && notes[1].at == 12000,
              "one-shot pitch duration wrong");
        seq.reset();
        for (auto& s : p.steps)
            s = {true, 0, 127};
        allocations = 0;
        tracking = true;
        int on = 0, off = 0;
        for (int i = 0; i < 1000; ++i)
            seq.process(p, 128, 48000, 120, true, 60, 10, [&](Event e) { e.velocity ? ++on : ++off; });
        seq.process(p, 128, 48000, 120, false, 60, 10, [&](Event e) { e.velocity ? ++on : ++off; });
        tracking = false;
        check(allocations == 0 && on == off && seq.currentStep() == -1,
              "bounded voice cleanup/stop/allocations");
        // Actual source audio at root: full-length stereo WAV including peaks above .98.
        auto engine = std::make_unique<anks::Engine>();
        anks::Sample wave;
        wave.rate = 48000;
        for (int i = 0; i < 20000; ++i) {
            wave.left.push_back(float(std::sin(i * .023) * .999));
            wave.right.push_back(float(std::cos(i * .017) * .997));
            wave.mono.push_back((wave.left.back() + wave.right.back()) * .5f);
        }
        engine->sample = &wave;
        auto& par = engine->parameters;
        par.rack.enabled = par.useSample = par.stereoSource = true;
        par.polyphony = 8;
        for (auto& m : par.rack.modules) {
            m.on = false;
            m.type = 0;
        }
        engine->prepare(48000);
        seq.reset();
        p = Pattern{};
        double error = 0;
        int sample = 0;
        for (int base = 0; base < 23040; base += 128) {
            std::array<Event, 64> events{};
            int used = 0;
            seq.process(p, 128, 48000, 120, true, 60, 20000. / 48000,
                        [&](Event e) { events[size_t(used++)] = e; });
            engine->beginBlock();
            int event = 0;
            for (int j = 0; j < 128; ++j, ++sample) {
                while (event < used && events[size_t(event)].offset == j) {
                    auto e = events[size_t(event++)];
                    if (e.velocity)
                        engine->noteOn(e.note, 16, e.velocity / 127., e.origin);
                    else
                        engine->noteOff(e.note, 16, e.origin);
                }
                auto out = engine->nextStereo();
                error += std::abs(out.left - (sample < 20000 ? wave.left[size_t(sample)] : 0));
                error += std::abs(out.right - (sample < 20000 ? wave.right[size_t(sample)] : 0));
            }
        }
        check(error == 0, "dry sequenced WAV altered or cut at sixteenth boundary");
        // Internal stop cannot release an externally played same-note/channel voice.
        engine->panic();
        engine->noteOn(60, 16, .2, 0);
        engine->noteOn(60, 16, .2, 42);
        engine->noteOff(60, 16, 42);
        for (int i = 0; i < 100000; ++i)
            engine->nextStereo();
        check(engine->activeVoices() == 1, "sequencer note off released external voice");
        std::cout
            << "PASS: fixed 16 steps, root-relative semitones, velocities, block invariance, complete one-shot WAV, bounded overlapping notes, stop, zero allocations and exact stereo dry playback.\n";
        return 0;
    } catch (const std::exception& e) {
        tracking = false;
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
