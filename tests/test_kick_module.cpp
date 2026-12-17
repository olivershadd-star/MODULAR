// MODULAR 1.12.3 : module KICK (corps de kick a chaque note).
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
static anks::RackParameters kick() {
    anks::RackParameters p;
    p.type = Module::Kick;
    p.mix = 1;
    p.life[anks::kk_click] = 0;
    return p;
}
static std::vector<double> render(const anks::RackParameters& p, int frames, double in = 0) {
    auto d = std::make_unique<anks::StereoRackModule>();
    d->prepare(48000);
    d->reset();
    d->configure(p, 261.6255653005986, 120, 0, true);
    std::vector<double> out;
    out.reserve(size_t(frames));
    tracking = true;
    for (int i = 0; i < frames; ++i)
        out.push_back(d->next({in * std::sin(i * .3), in * std::sin(i * .3)}).left);
    tracking = false;
    return out;
}
// Frequence moyenne entre deux instants, par les passages a zero montants.
static double frequency(const std::vector<double>& x, int from, int to) {
    int count = 0, first = -1, last = -1;
    for (int i = std::max(1, from); i < to; ++i)
        if (x[size_t(i - 1)] < 0 && x[size_t(i)] >= 0) {
            if (first < 0)
                first = i;
            last = i;
            ++count;
        }
    return count < 2 ? 0 : 48000. * (count - 1) / (last - first);
}
static double peak(const std::vector<double>& x, int from, int to) {
    double m = 0;
    for (int i = from; i < to; ++i)
        m = std::max(m, std::abs(x[size_t(i)]));
    return m;
}
// La note part haut et retombe exactement deux octaves sous la note jouee (Do4 -> Do2).
static void testPitchFalls() {
    auto p = kick();
    p.life[anks::kk_sweep] = 36;
    p.life[anks::kk_time] = 60;
    p.life[anks::kk_decay] = 1500;
    auto x = render(p, 24000);
    const double early = frequency(x, 0, 480), late = frequency(x, 9600, 19200);
    check(early > 200, "kick does not start high");
    check(std::abs(late - 65.406) < 1.5, "kick does not land two octaves below the note");
    p.life[anks::kk_sweep] = 0;
    check(std::abs(frequency(render(p, 9600), 0, 9600) - 65.406) < 1.5, "no sweep is not a steady body");
    p.life[anks::kk_tune] = -5;
    check(std::abs(frequency(render(p, 9600), 0, 9600) - 49.0) < 1.5, "Accord does not tune the body");
}
// Longueur : le coup s'eteint ; Courbe seche tombe plus vite que ronde.
static void testLengthAndCurve() {
    auto p = kick();
    p.life[anks::kk_decay] = 200;
    auto x = render(p, 24000);
    check(peak(x, 0, 2400) > .3, "kick too quiet");
    check(peak(x, 12000, 24000) < 1e-3, "kick does not die after its length");
    auto round = kick(), dry = kick();
    round.life[anks::kk_curve] = 0;
    dry.life[anks::kk_curve] = 1;
    round.life[anks::kk_time] = dry.life[anks::kk_time] = 100;
    check(frequency(render(dry, 2400), 900, 1500) < frequency(render(round, 2400), 900, 1500),
          "dry curve does not fall faster");
}
// OFF = son qui arrive intact ; Mix 0 = corps + source entiere.
static void testBypassAndMix() {
    auto p = kick();
    p.on = false;
    auto x = render(p, 2000, .5);
    for (int i = 0; i < 2000; ++i)
        check(std::abs(x[size_t(i)] - .5 * std::sin(i * .3)) < 1e-12, "OFF kick changes the sound");
    p.on = true;
    p.mix = 0;
    p.life[anks::kk_decay] = 50;
    auto y = render(p, 24000, .5);
    for (int i = 20000; i < 24000; ++i)
        check(std::abs(y[size_t(i)] - .5 * std::sin(i * .3)) < 1e-6, "Mix 0 loses the source");
    check(allocations == 0, "kick allocates while playing");
}
// Dans le moteur : sonne sans source, vit apres le relachement, et la note suivante repart du haut.
static void testEngine() {
    auto e = std::make_unique<anks::Engine>();
    auto& p = e->parameters;
    p.rack.enabled = true;
    p.noSource = true;
    p.release = .01;
    p.rack.modules[0] = kick();
    p.rack.modules[0].life[anks::kk_decay] = 800;
    e->prepare(48000);
    e->noteOn(60, 1, 1);
    std::vector<double> out;
    for (int n = 0; n < 48000; ++n) {
        if (n % 128 == 0)
            e->beginBlock();
        if (n == 480)
            e->noteOff(60, 1);
        out.push_back(e->next());
    }
    check(peak(out, 0, 2400) > .2, "engine kick silent without source");
    check(peak(out, 14400, 19200) > 1e-3, "kick cut by a short gate");
    check(peak(out, 43200, 48000) < 1e-3, "kick voice rings forever");
}
// 1.13.0 : un module place dans l'emplacement J (le dixieme) sonne bien.
static void testSlotJ() {
    auto e = std::make_unique<anks::Engine>();
    auto& p = e->parameters;
    p.rack.enabled = true;
    p.noSource = true;
    p.rack.modules[9] = kick();
    e->prepare(48000);
    e->noteOn(60, 1, 1);
    std::vector<double> out;
    for (int n = 0; n < 4800; ++n) {
        if (n % 128 == 0)
            e->beginBlock();
        out.push_back(e->next());
    }
    check(anks::rackSlotCount == 10 && peak(out, 0, 2400) > .2, "slot J does not play");
}
int main() {
    try {
        testPitchFalls();
        testLengthAndCurve();
        testBypassAndMix();
        testEngine();
        testSlotJ();
        std::cout << "PASS: KICK (chute de hauteur, accord, longueur, courbe, OFF exact, Mix, moteur, "
                     "sans allocation).\n";
        return 0;
    } catch (const std::exception& e) {
        tracking = false;
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
