// MODULAR 1.16.0 / 1.16.1 : emplacements d'oscillateur a types (15 types : Historique, Analogique, Table
// d'onde, FM, Formant, Bruit, Numerique sale, Excitation, Super, Replieur, Distorsion de phase, Additif,
// Corde, Metal, Machine a cordes), page Melange (sync dosable corrigee, FM de B vers A, anneau,
// Poly Mod, B en mode lent), sous-oscillateur (formes, octaves), anciens projets intacts.
#include "Engine.h"
#include <complex>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#include <vector>
static thread_local bool track = false;
static thread_local size_t allocations = 0;
void* operator new(std::size_t n) {
    if (track)
        ++allocations;
    if (auto* p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t n) {
    return ::operator new(n);
}
void operator delete(void* p) noexcept {
    std::free(p);
}
void operator delete[](void* p) noexcept {
    std::free(p);
}
void operator delete(void* p, std::size_t) noexcept {
    std::free(p);
}
void operator delete[](void* p, std::size_t) noexcept {
    std::free(p);
}
using anks::Engine;
using anks::OscType;
static void check(bool b, const char* s) {
    if (!b)
        throw std::runtime_error(s);
}
static std::unique_ptr<Engine> oscillators() {
    auto e = std::make_unique<Engine>();
    e->parameters.morphSource = true;
    e->parameters.oscMorph = 2. / 3; // scie
    e->parameters.release = .01;
    e->parameters.bodiesOn = false;
    e->prepare(48000);
    return e;
}
static std::vector<double> render(Engine& e, int frames, int note = 57, int off = -1) {
    const bool was = track;
    track = false;
    std::vector<double> out;
    out.reserve(size_t(frames));
    e.beginBlock();
    e.noteOn(note, 1, 1);
    track = was;
    for (int n = 0; n < frames; ++n) {
        if (n > 0 && n % 128 == 0)
            e.beginBlock();
        if (n == off)
            e.noteOff(note, 1);
        out.push_back(e.next());
    }
    return out;
}
static double difference(const std::vector<double>& a, const std::vector<double>& b) {
    double d = 0;
    for (size_t i = 0; i < a.size(); ++i)
        d = std::max(d, std::abs(a[i] - b[i]));
    return d;
}
static double rms(const std::vector<double>& x, size_t from, size_t to) {
    double s = 0;
    for (size_t i = from; i < to; ++i)
        s += x[i] * x[i];
    return std::sqrt(s / double(to - from));
}
static double peak(const std::vector<double>& x) {
    double p = 0;
    for (double v : x) {
        check(std::isfinite(v), "oscillator produced a broken value");
        p = std::max(p, std::abs(v));
    }
    return p;
}
// Anciens projets : tant qu'aucun reglage 1.16 n'est touche, le melange d'avant reste en place, et les
// reglages des nouveaux types n'y changent rien.
static void testLegacyUntouched() {
    auto a = oscillators(), b = oscillators();
    for (auto* e : {a.get(), b.get()}) {
        auto& c = e->parameters.chassis;
        c[anks::ob_level] = -6;
        c[anks::osc_sync] = 1;
        c[anks::sync_amount] = 1;
        c[anks::sub_level] = -12;
        c[anks::osc_thick] = 10;
    }
    b->parameters.oscKnobs[0] = anks::oscDefaults(OscType::Fm);
    b->parameters.chassis[anks::menv_decay] = 3;
    b->parameters.chassis[anks::fz_note] = 72;
    check(difference(render(*a, 9600), render(*b, 9600)) == 0, "1.16 settings changed an old project");
}
// Chaque type sonne, reste dans les limites, ne reserve aucune memoire, rend deux fois le meme son.
static void testEveryType() {
    for (int t = 1; t < anks::oscTypeCount; ++t)
        for (int note : {36, 60, 84}) {
            auto e = oscillators(), again = oscillators();
            for (auto* x : {e.get(), again.get()}) {
                x->parameters.chassis[anks::osc_layout] = 1;
                x->parameters.setOscType(0, OscType(t));
            }
            e->beginBlock();
            track = true;
            allocations = 0;
            auto y = render(*e, 24000, note);
            track = false;
            check(allocations == 0, "an oscillator type allocated memory while rendering");
            const double p = peak(y);
            check(p < 1.2, "an oscillator type is far too loud");
            const double level = rms(y, 0, y.size());
            check(level > (t == int(OscType::Excitation) ? 1e-4 : .01), "an oscillator type is silent");
            check(difference(y, render(*again, 24000, note)) == 0, "an oscillator type is not repeatable");
        }
}
// Chaque reglage de chaque type, pousse au minimum puis au maximum, garde un son fini.
static void testEveryKnob() {
    auto e = oscillators();
    for (int t = 1; t < anks::oscTypeCount; ++t)
        for (int k = 0; k < anks::oscKnobCount; ++k)
            for (int end = 0; end < 2; ++end) {
                e->panic();
                e->parameters.chassis[anks::osc_layout] = 1;
                e->parameters.setOscType(0, OscType(t));
                const auto& info = (*anks::oscKnobs(OscType(t)))[size_t(k)];
                e->parameters.oscKnobs[0][size_t(k)] = end ? info.max : info.min;
                auto y = render(*e, 6000, 72);
                check(peak(y) < 4, "an oscillator setting blows up");
            }
}
// Les reglages de la page Forme changent le son (Analogique, Table d'onde, FM).
static void testKnobsMatter() {
    const std::pair<OscType, int> cases[] = {{OscType::Analogique, 0},
                                             {OscType::Analogique, 1},
                                             {OscType::TableOnde, 0},
                                             {OscType::TableOnde, 1},
                                             {OscType::Fm, 2},
                                             {OscType::Formant, 3},
                                             {OscType::Bruit, 2},
                                             {OscType::NumeriqueSale, 1},
                                             {OscType::Super, 2},
                                             {OscType::Replieur, 2},
                                             {OscType::DistorsionPhase, 1},
                                             {OscType::Additif, 1},
                                             {OscType::Corde, 2},
                                             {OscType::Metal, 0},
                                             {OscType::MachineCordes, 0}};
    for (auto [type, knob] : cases) {
        auto a = oscillators(), b = oscillators();
        for (auto* e : {a.get(), b.get()}) {
            e->parameters.chassis[anks::osc_layout] = 1;
            e->parameters.setOscType(0, type);
        }
        const auto& info = (*anks::oscKnobs(type))[size_t(knob)];
        b->parameters.oscKnobs[0][size_t(knob)] = info.initial == info.max ? info.min : info.max;
        const double d = difference(render(*a, 9600), render(*b, 9600));
        if (d <= .01)
            std::cerr << "type " << int(type) << " setting " << knob + 1 << " : " << d << '\n';
        check(d > .01, "a main oscillator setting does nothing");
    }
}
// Puissance hors des harmoniques de la note de A (repliement) d'un son periodique de fondamentale f0.
static double aliasing(const std::vector<double>& x, double f0) {
    const size_t n = 32768;
    std::vector<std::complex<double>> a(n);
    for (size_t i = 0; i < n; ++i)
        a[i] = x[x.size() - n + i] * (.5 - .5 * std::cos(anks::osc::tau * double(i) / double(n)));
    anks::osc::fft(a, false);
    double inside = 0, outside = 0;
    for (size_t k = 1; k < n / 2; ++k) {
        const double hz = double(k) * 48000 / double(n);
        const double harmonic = hz / f0;
        const double power = std::norm(a[k]);
        if (std::abs(harmonic - std::round(harmonic)) * f0 < 8)
            inside += power;
        else
            outside += power;
    }
    return outside / std::max(1e-30, inside);
}
// Sync corrigee : moins de repliement que la sync d'avant, a reglage egal (B scie, 4,7 fois A).
static void testSyncCorrected() {
    auto old = oscillators(), fresh = oscillators();
    for (auto* e : {old.get(), fresh.get()}) {
        auto& c = e->parameters.chassis;
        c[anks::oa_level] = -60;
        c[anks::ob_level] = 0;
        c[anks::ob_morph] = 2. / 3;
        c[anks::ob_octave] = 2;
        c[anks::ob_tune] = 12 * std::log2(4.7) - 24;
        c[anks::osc_sync] = 1;
        c[anks::sync_amount] = 1;
    }
    fresh->parameters.chassis[anks::osc_layout] = 1;
    const double before = aliasing(render(*old, 48000, 59), anks::midiHz(59));
    const double after = aliasing(render(*fresh, 48000, 59), anks::midiHz(59));
    std::cout << "sync aliasing before " << before << " after " << after << '\n';
    check(after < before * .7, "corrected sync does not reduce aliasing");
    fresh->parameters.chassis[anks::sync_amount] = 0;
    check(aliasing(render(*fresh, 48000, 59), anks::midiHz(59)) > .1, "B is not really synced to A");
}
// Melange : FM de B vers A, anneau, Poly Mod, B en mode lent, sync dosable a moitie.
static void testMix() {
    auto plain = [] {
        auto e = oscillators();
        e->parameters.chassis[anks::osc_layout] = 1;
        e->parameters.chassis[anks::ob_level] = -60;
        return e;
    };
    const auto base = render(*plain(), 9600);
    auto fm = plain();
    fm->parameters.chassis[anks::fm_amount] = .5;
    check(difference(base, render(*fm, 9600)) > .01, "FM from B to A does nothing");
    auto ring = plain();
    ring->parameters.chassis[anks::ring_level] = 0;
    check(difference(base, render(*ring, 9600)) > .01, "ring modulation does nothing");
    auto poly = plain();
    poly->parameters.chassis[anks::pm_amount] = .5;
    poly->parameters.chassis[anks::pm_dest] = 0;
    check(difference(base, render(*poly, 9600)) > .01, "Poly Mod to the pitch of A does nothing");
    auto slow = plain();
    slow->parameters.chassis[anks::b_lfo] = 1;
    slow->parameters.chassis[anks::ob_level] = 0;
    slow->parameters.chassis[anks::pm_amount] = .3;
    slow->parameters.chassis[anks::pm_source] = 1;
    slow->parameters.chassis[anks::pm_dest] = 0;
    auto y = render(*slow, 48000);
    check(peak(y) < .5, "B in slow mode is heard instead of modulating");
    check(difference(base, std::vector<double>(y.begin(), y.begin() + 9600)) > .001,
          "slow B does not modulate");
    auto half = plain();
    half->parameters.chassis[anks::ob_level] = 0;
    half->parameters.chassis[anks::ob_tune] = 7;
    auto full = plain();
    full->parameters.chassis[anks::ob_level] = 0;
    full->parameters.chassis[anks::ob_tune] = 7;
    half->parameters.chassis[anks::sync_amount] = .5;
    full->parameters.chassis[anks::sync_amount] = 1;
    check(difference(render(*half, 9600), render(*full, 9600)) > .01, "sync amount is not progressive");
}
// Sous-oscillateur : sinus, carre, impulsion ; une ou deux octaves sous A, ou sous B.
static void testSub() {
    auto make = [](double shape, double octave) {
        auto e = oscillators();
        auto& c = e->parameters.chassis;
        c[anks::osc_layout] = 1;
        c[anks::oa_level] = -60;
        c[anks::sub_level] = 0;
        c[anks::sub_shape] = shape;
        c[anks::sub_octave] = octave;
        return render(*e, 48000, 57);
    };
    auto crossings = [](const std::vector<double>& x) {
        int count = 0;
        for (size_t i = 9601; i < x.size(); ++i)
            if (x[i - 1] < 0 && x[i] >= 0)
                ++count;
        return 48000. * count / double(x.size() - 9601);
    };
    const auto sine = make(0, 0), square = make(1, 0), deep = make(0, 1);
    check(std::abs(crossings(sine) - 110) < 3, "sine sub is not one octave below A");
    check(std::abs(crossings(deep) - 55) < 3, "sub two octaves below is wrong");
    check(difference(sine, square) > .05, "sub shape does nothing");
}
// Depart libre : la phase continue d'une note a l'autre ; depart fixe : elle repart.
static void testStart() {
    auto fixed = oscillators(), free = oscillators();
    for (auto* e : {fixed.get(), free.get()})
        e->parameters.chassis[anks::osc_layout] = 1;
    free->parameters.chassis[anks::oa_start] = 2;
    check(difference(render(*fixed, 4800), render(*free, 4800)) > .01, "random start does nothing");
}
int main() {
    try {
        testLegacyUntouched();
        testEveryType();
        testEveryKnob();
        testKnobsMatter();
        testSyncCorrected();
        testMix();
        testSub();
        testStart();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    std::cout << "oscillator types ok\n";
    return 0;
}
