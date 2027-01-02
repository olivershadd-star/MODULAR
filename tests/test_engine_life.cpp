// MODULAR 1.18 : la Vie du moteur (EngineLife.h).
#include "Engine.h"
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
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
static void check(bool b, const char* s) {
    if (!b)
        throw std::runtime_error(s);
}
static std::unique_ptr<anks::Engine> engineWith(double life, anks::OscType type, double rate = 48000) {
    auto e = std::make_unique<anks::Engine>();
    auto& p = e->parameters;
    p.rack.enabled = true;
    p.morphSource = true;
    p.polyphony = 8;
    p.attack = .002;
    p.release = .1;
    p.chassis[anks::osc_layout] = 1;
    p.setOscType(0, type);
    p.setOscType(1, type);
    p.chassis[anks::ob_level] = -3;
    p.chassis[anks::life_engine] = life;
    e->prepare(rate);
    return e;
}
static std::vector<double> render(anks::Engine& e, int frames) {
    std::vector<double> out;
    out.reserve(size_t(frames));
    for (int n = 0; n < frames; ++n) {
        if (n % 128 == 0)
            e.beginBlock();
        out.push_back(e.next());
    }
    return out;
}
static std::vector<double> note(anks::Engine& e, int key, int frames) {
    e.noteOn(key, 1, .9);
    auto out = render(e, frames);
    e.noteOff(key, 1);
    render(e, 9600);
    return out;
}
static double rms(const std::vector<double>& v, size_t from = 0) {
    double s = 0;
    for (size_t i = from; i < v.size(); ++i)
        s += v[i] * v[i];
    return std::sqrt(s / double(v.size() - from));
}
// A zero, le moteur est propre : deux exemplaires de graines differentes donnent le meme son.
static void testZeroIsClean() {
    auto a = engineWith(0, anks::OscType::Analogique);
    auto b = std::make_unique<anks::Engine>();
    b->parameters = a->parameters;
    b->setLifeSeed(99);
    b->prepare(48000);
    check(note(*a, 45, 24000) == note(*b, 45, 24000), "life at zero still moves something");
}
// Chaque type d'oscillateur : fini, borne, sans tension continue, niveau proche du moteur propre.
static void testEveryOscillator() {
    for (int t = 0; t < anks::oscTypeCount; ++t)
        for (double rate : {44100., 96000.}) {
            auto clean = engineWith(0, anks::OscType(t), rate);
            auto alive = engineWith(1, anks::OscType(t), rate);
            const auto a = note(*clean, 45, 48000);
            const auto b = note(*alive, 45, 48000);
            double mean = 0;
            for (double v : b) {
                check(std::isfinite(v) && std::abs(v) < 1, "life unstable");
                mean += v;
            }
            check(std::abs(mean / double(b.size())) < .01, "life leaves a constant offset");
            const double change = 20 * std::log10((rms(b) + 1e-9) / (rms(a) + 1e-9));
            check(change > -9 && change < 4, "life changes the level too much");
        }
}
// La meme boucle pendant plusieurs minutes : aucun tour n'est la copie d'un autre.
static void testLoopNeverRepeats() {
    auto e = engineWith(.35, anks::OscType::Analogique);
    std::vector<std::vector<double>> turns;
    for (int turn = 0; turn < 90; ++turn) {
        auto v = note(*e, 33, 12000);
        for (int k = 0; k < 4; ++k)
            render(*e, 12000);
        turns.push_back(std::move(v));
    }
    for (size_t i = 0; i < turns.size(); ++i)
        for (size_t j = i + 1; j < turns.size(); ++j) {
            double d = 0;
            for (size_t n = 0; n < turns[i].size(); ++n)
                d += std::abs(turns[i][n] - turns[j][n]);
            check(d / double(turns[i].size()) > .001, "two turns of the loop are copies");
        }
}
// La frappe reste nette : le debut de la note garde son energie.
static void testAttackKept() {
    auto clean = engineWith(0, anks::OscType::Analogique);
    auto alive = engineWith(.35, anks::OscType::Analogique);
    for (int k = 0; k < 12; ++k) {
        auto a = note(*clean, 33, 960);
        auto b = note(*alive, 33, 960);
        const double change = 20 * std::log10(rms(b) / rms(a));
        check(std::abs(change) < 2.5, "life softens the attack");
    }
}
// La vie ne touche jamais aux reglages des briques : sans source, un rack sonne pareil avec ou sans elle.
static void testBricksUntouched() {
    auto make = [](double life) {
        auto e = engineWith(life, anks::OscType::Analogique);
        auto& p = e->parameters;
        p.morphSource = false;
        p.waveform = 1;
        p.rack.modules[0].type = Module::Filter;
        p.rack.modules[0].cutoff = 900;
        p.rack.modules[0].mix = 1;
        e->prepare(48000);
        return e;
    };
    check(note(*make(0), 45, 24000) == note(*make(1), 45, 24000), "life moves the bricks");
}
// La chaleur continue d'une note a l'autre : apres une minute de jeu, la hauteur n'est plus celle du depart.
static void testHeatRemembers() {
    anks::LifeShared idle, busy;
    idle.prepare(48000, 5);
    busy.prepare(48000, 5);
    for (int n = 0; n < 48000 * 60; ++n) {
        idle.push(0);
        busy.push(.4);
    }
    check(busy.heat() > idle.heat() + .3, "the engine does not warm up");
    const double hot = busy.heat() - idle.heat();
    for (int n = 0; n < 48000 * 10; ++n) {
        idle.push(0);
        busy.push(0);
    }
    check(busy.heat() - idle.heat() > hot * .5, "the engine forgets its heat at once");
}
static void testRealtime() {
    auto e = engineWith(1, anks::OscType::Super);
    allocations = 0;
    tracking = true;
    for (int k = 0; k < 12; ++k)
        e->noteOn(36 + 4 * k, 1, 1);
    for (int n = 0; n < 48000; ++n) {
        if (n % 128 == 0) {
            e->parameters.chassis[anks::life_engine] = double(n % 4096) / 4096;
            e->beginBlock();
        }
        check(std::isfinite(e->next()), "turning the knob breaks the sound");
    }
    tracking = false;
    check(allocations == 0, "life allocated during audio");
}
int main() {
    try {
        testZeroIsClean();
        testEveryOscillator();
        testLoopNeverRepeats();
        testAttackKept();
        testBricksUntouched();
        testHeatRemembers();
        testRealtime();
        std::cout
            << "PASS: Vie du moteur (zero propre, 15 types, boucle jamais copiee, attaque gardee, briques "
               "immobiles, chaleur, sans allocation).\n";
        return 0;
    } catch (const std::exception& e) {
        tracking = false;
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
