#include "KinetaktCodec.h"
#include <cassert>
#include <iostream>
#include <cstdlib>
#include <new>
#include <thread>
static bool measureAllocations = false;
static size_t allocationCount = 0;
void* operator new(size_t size) {
    if (measureAllocations)
        ++allocationCount;
    if (void* data = std::malloc(size))
        return data;
    throw std::bad_alloc();
}
void operator delete(void* data) noexcept { std::free(data); }
void operator delete(void* data, size_t) noexcept { std::free(data); }
using namespace anks::kinetakt;
struct Captured {
    int64_t frame;
    Event event;
};
std::vector<Captured> render(Project& p, int total, int block = 256) {
    auto player = std::make_unique<Player>();
    std::vector<Captured> result;
    for (int at = 0; at < total; at += block)
        player->process(p, std::min(block, total - at), 48000, 120, true, 62,
                        [&](Event e) { result.push_back({at + e.offset, e}); });
    return result;
}
auto hits(const std::vector<Captured>& events) {
    std::vector<Captured> result;
    for (const auto& e : events)
        if (e.event.kind == Kind::On)
            result.push_back(e);
    return result;
}
void timingAndRouting() {
    auto p = std::make_unique<Project>();
    p->enabled = true;
    p->patterns[0].tracks[0].steps[0].trig = true;
    auto& synth = p->patterns[0].tracks[15];
    synth.steps[0].trig = true;
    synth.steps[1].trig = true;
    synth.steps[1].micro = -12;
    synth.steps[1].retrig = 2;
    auto a = hits(render(*p, 24000, 64));
    auto b = hits(render(*p, 24000, 1024));
    assert(a.size() == b.size() && a.size() == 4);
    for (size_t i = 0; i < a.size(); ++i) {
        assert(a[i].frame == b[i].frame);
        assert(a[i].event.track == b[i].event.track);
    }
    assert(a[0].event.track == 0 && a[0].event.note == 60);
    assert(a[1].event.track == 15 && a[1].event.note == 62);
    assert(a[2].frame == 3000 && a[3].frame == 6000);
}
void conditionsAndLocks() {
    auto p = std::make_unique<Project>();
    p->enabled = true;
    auto& tr = p->patterns[0].tracks[15];
    tr.length = 4;
    tr.steps[0].trig = true;
    tr.steps[0].condition = lab::TrigCondFirst;
    tr.steps[1].trig = true;
    tr.steps[1].condition = lab::TrigCondPre;
    tr.steps[2].trig = true;
    tr.steps[2].condition = lab::TrigCondNotFill;
    tr.steps[2].probability = 0;
    tr.steps[3].lockCount = 1;
    tr.steps[3].locks[0] = {lab::TrigCcFirst, 752};
    auto events = render(*p, 48000);
    auto notes = hits(events);
    assert(notes.size() == 2 && notes[0].frame == 0 && notes[1].frame == 6000);
    bool found = false;
    for (const auto& e : events)
        found |= e.frame == 18000 && e.event.parameter == lab::TrigCcFirst && e.event.value == .752;
    assert(found);
}
void polyAndSong() {
    auto p = std::make_unique<Project>();
    p->enabled = true;
    p->songPlaying = true;
    p->songLength = 2;
    p->song[0] = {0, 1};
    p->song[1] = {1, 1};
    for (int i = 0; i < 2; ++i) {
        p->patterns[size_t(i)].masterLength = 4;
        auto& tr = p->patterns[size_t(i)].tracks[15];
        tr.steps[0].trig = true;
        tr.steps[0].note = 60 + i;
        tr.extra[size_t(lab::TrigNote2 - lab::TrigExtraFirst)] = int16_t(32 * 1000 / 49. + .5);
    }
    const auto events = render(*p, 96000);
    const auto notes = hits(events);
    assert(notes.size() == 4);
    assert(notes[2].frame == 24000 && notes[2].event.note == 61);
    int stops = 0;
    for (const auto& e : events)
        stops += e.event.kind == Kind::Stop;
    assert(stops == 1);
}
void persistenceAndExchange() {
    auto p = std::make_unique<Project>();
    p->enabled = true;
    p->patterns[5].tracks[8].steps[63].trig = true;
    p->patterns[5].tracks[8].steps[63].micro = -17;
    p->patterns[5].tracks[8].steps[63].note = -1;
    p->patterns[5].tracks[8].steps[63].locks[0] = {lab::TrigPan, 987};
    p->patterns[5].tracks[8].steps[63].lockCount = 1;
    auto bytes = encode(*p);
    auto decoded = std::make_unique<Project>();
    assert(decode(bytes.data(), bytes.size(), *decoded));
    assert(decoded->patterns[5].tracks[8].steps[63].micro == -17);
    assert(decoded->patterns[5].tracks[8].steps[63].locks[0].value == 987);
    assert(!decode(bytes.data(), bytes.size() - 1, *decoded));
    bytes[0] = 'X';
    assert(!decode(bytes.data(), bytes.size(), *decoded));
    auto exchange = std::make_unique<Exchange>();
    exchange->publish(*p);
    const auto& front = exchange->read();
    p->patterns[5].tracks[8].steps[63].micro = 0;
    exchange->publish(*p);
    exchange->publish(*p);
    assert(front.patterns[5].tracks[8].steps[63].micro == -17);
    assert(exchange->read().patterns[5].tracks[8].steps[63].micro == 0);
}
void realtime() {
    auto p = std::make_unique<Project>();
    auto player = std::make_unique<Player>();
    p->enabled = true;
    for (auto& tr : p->patterns[0].tracks) {
        tr.length = 4;
        tr.steps[0].trig = true;
        tr.steps[0].retrig = 8;
        tr.lfo.destination = lab::TrigLevel;
        tr.lfo.depth = 50;
    }
    p->patterns[0].tracks[15].lfo.destination = lab::TrigCcFirst;
    int events = 0;
    measureAllocations = true;
    for (int i = 0; i < 2000; ++i)
        player->process(*p, 128, 48000, 120, true, 60, [&](const Event&) { ++events; });
    measureAllocations = false;
    assert(allocationCount == 0 && events > 10000 && !player->overflow);
}
void concurrentExchange() {
    auto exchange = std::make_unique<Exchange>();
    auto p = std::make_unique<Project>();
    std::atomic<bool> done{false};
    std::thread producer([&] {
        for (int i = 1; i <= 500; ++i) {
            p->selection = uint64_t(i);
            p->patterns[5].tracks[4].defaultVelocity = i % 127 + 1;
            exchange->publish(*p);
        }
        done.store(true);
    });
    while (!done.load()) {
        const auto& snapshot = exchange->read();
        if (snapshot.selection)
            assert(snapshot.patterns[5].tracks[4].defaultVelocity == snapshot.selection % 127 + 1);
    }
    producer.join();
}
void checkSynthRecallIsolation() {
    auto p = std::make_unique<Project>();
    p->enabled = true;
    p->patterns[0].tracks[0].steps[0].trig = true;
    p->patterns[0].tracks[15].steps[0].trig = true;
    p->patterns[0].scenes[0].count = 1;
    p->patterns[0].scenes[0].locks[0] = {0, lab::TrigPan, 100};
    p->crossfader = 0;
    p->solo[0] = true;
    p->synthRecall.enabled = true;
    p->synthRecall.fill = true;
    p->patterns[0].tracks[15].steps[0].condition = lab::TrigCondFill;
    p->synthRecall.sceneA = 13;
    p->synthRecall.sceneB = 14;
    p->synthRecall.scenes[13].count = 1;
    p->synthRecall.scenes[13].locks[0] = {15, lab::TrigCcFirst, 800};
    auto events = render(*p, 1024);
    bool synth = false, audio = false, note = false;
    for (const auto& e : events) {
        if (e.event.kind == Kind::On && e.event.track == 15)
            note = true;
        if (e.event.kind != Kind::Parameter)
            continue;
        if (e.event.track == 15 && e.event.parameter == lab::TrigCcFirst)
            synth |= std::abs(e.event.value - .8) < 1e-8;
        if (e.event.track == 0 && e.event.parameter == lab::TrigPan)
            audio |= std::abs(e.event.value - .1) < 1e-8;
    }
    assert(synth && audio && note);
    Writer writer;
    writer.one(p->synthRecall);
    auto bytes = writer.take();
    SynthRecall restored;
    Reader reader(bytes.data(), bytes.size());
    reader.one(restored);
    assert(reader.finished() && restored.sceneA == 13 && restored.scenes[13].count == 1);
}
#include "test_variant_track_sequence.h"
int main() {
    checkVariantTrackSequence();
    checkVariantTrackCapacity();
    checkSynthRecallIsolation();
    timingAndRouting();
    conditionsAndLocks();
    polyAndSong();
    persistenceAndExchange();
    realtime();
    concurrentExchange();
    std::cout << "KINETAKT timing/routing/conditions/song/state OK\n";
}
