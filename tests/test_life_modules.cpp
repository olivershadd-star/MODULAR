// MODULAR 1.12 : modules de vie DERIVE et BANDE.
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
static anks::Stereo input(int n) {
    double e = (n % 12000 < 6000 ? 1. : .15);
    return {e * (.3 * std::sin(n * .064) + .1 * std::sin(n * .0057)),
            e * (.25 * std::cos(n * .071) + .12 * std::cos(n * .0083))};
}
static anks::RackParameters tapeParameters() {
    anks::RackParameters p;
    p.type = Module::Tape;
    p.mix = 1;
    return p;
}
static std::vector<anks::Stereo> renderTape(anks::RackParameters p, int frames, double rate = 48000) {
    auto d = std::make_unique<anks::StereoRackModule>();
    d->prepare(rate);
    d->configure(p, 220, 120, 0, true);
    std::vector<anks::Stereo> out;
    out.reserve(size_t(frames));
    for (int i = 0; i < frames; ++i)
        out.push_back(d->next(input(i)));
    return out;
}
// Moteur complet : source sinus, un filtre, eventuellement DERIVE en dernier emplacement.
static std::unique_ptr<anks::Engine> engineWith(bool drift, bool driftOn = true) {
    auto e = std::make_unique<anks::Engine>();
    auto& p = e->parameters;
    p.rack.enabled = true;
    p.waveform = 1;
    p.attack = .005;
    p.release = .2;
    p.rack.modules[0].type = Module::Filter;
    p.rack.modules[0].cutoff = 1200;
    p.rack.modules[0].q = 2;
    p.rack.modules[0].mix = 1;
    p.rack.modules[1].type = Module::Saturation;
    p.rack.modules[1].drive = 9;
    p.rack.modules[1].mix = .6;
    if (drift) {
        p.rack.modules[7].type = Module::Drift;
        p.rack.modules[7].on = driftOn;
        p.rack.modules[7].life[anks::dr_amount] = 1;
        p.rack.modules[7].life[anks::dr_pitch] = 30;
        p.rack.modules[7].life[anks::dr_modules] = 1;
        p.rack.modules[7].life[anks::dr_speed] = .5;
    }
    e->prepare(48000);
    return e;
}
static std::vector<double> playNote(anks::Engine& e, int frames, int note = 57) {
    e.noteOn(note, 1, 1);
    std::vector<double> out;
    out.reserve(size_t(frames));
    for (int n = 0; n < frames; ++n) {
        if (n % 128 == 0)
            e.beginBlock();
        out.push_back(e.next());
    }
    e.noteOff(note, 1);
    for (int n = 0; n < 24000; ++n) {
        if (n % 128 == 0)
            e.beginBlock();
        e.next();
    }
    return out;
}
static double distance(const std::vector<double>& a, const std::vector<double>& b) {
    double d = 0;
    for (size_t i = 0; i < std::min(a.size(), b.size()); ++i)
        d += std::abs(a[i] - b[i]);
    return d;
}
static void testDriftMotion() {
    anks::LifeParameters l;
    l[anks::dr_amount] = 1;
    l[anks::dr_pitch] = 20;
    for (int character = 0; character < 3; ++character) {
        l[anks::dr_character] = character;
        auto a = anks::driftSeed(1, 60, 1, 0);
        auto b = anks::driftSeed(2, 60, 1, 0);
        double low = 1, high = -1, jump = 0, apart = 0,
               previous = anks::driftSemitones(l, a, a.voiceOffset, 0);
        for (int k = 1; k < 20000; ++k) {
            const double t = k * 128. / 48000;
            const double s = anks::driftSemitones(l, a, a.voiceOffset + t, t);
            check(std::abs(s) <= .2 + 1e-9, "pitch drift outside Hauteur");
            low = std::min(low, s);
            high = std::max(high, s);
            jump = std::max(jump, std::abs(s - previous));
            apart += std::abs(s - anks::driftSemitones(l, b, b.voiceOffset + t, t));
            previous = s;
        }
        check(high - low > .05, "pitch drift does not move");
        check(jump < .01, "pitch drift jumps (must glide)");
        check(apart > 1, "two voices drift together despite Ecart entre voix");
    }
    // Ecart entre voix a zero : toutes les voix bougent ensemble.
    l[anks::dr_spread] = 0;
    auto a = anks::driftSeed(1, 60, 1, 0), b = anks::driftSeed(9, 64, 1, 0);
    for (int k = 0; k < 500; ++k) {
        const double t = k * .01;
        check(std::abs(anks::driftSemitones(l, a, a.voiceOffset + t, t) -
                       anks::driftSemitones(l, b, b.voiceOffset + t, t)) < 1e-12,
              "shared drift differs between voices");
    }
    l[anks::dr_amount] = 0;
    check(anks::driftSemitones(l, a, 3, 3) == 0, "Quantite zero still drifts");
}
static void testDriftTargets() {
    anks::LifeParameters l;
    l[anks::dr_amount] = 1;
    l[anks::dr_modules] = 1;
    auto s = anks::driftSeed(3, 60, 1, 0);
    for (int type = 1; type <= Module::Last; ++type) {
        anks::RackParameters m;
        m.type = type;
        auto original = m;
        bool moved = false;
        for (int k = 0; k < 200; ++k) {
            auto copy = original;
            anks::applyDrift(copy, 0, l, s, s.voiceOffset + k * .37, k * .37);
            auto before = anks::mainTargets(original), after = anks::mainTargets(copy);
            for (size_t n = 0; n < 8; ++n) {
                if (!after[n].field)
                    continue;
                const auto& f = *after[n].field;
                const double v = after[n].get(), o = before[n].get();
                check(v >= f.min - 1e-9 && v <= f.max + 1e-9, "drift outside parameter range");
                if (anks::driftWeight(f) == 0 || o <= f.min || n == 6)
                    check(v == o, "stepped, switched-off or Mix control moved");
                if (v != o)
                    moved = true;
            }
            check(copy.mix == original.mix && copy.on == original.on, "drift changed Mix or ON");
        }
        const bool still = type == Module::Drift || type == Module::EnvelopeFollower || anks::isControl(type);
        check(still ? !moved : moved, "drift moved a still module or ignored a module");
    }
    // Ce qui est eteint reste eteint : profondeur LFO a zero, usure de bande a zero.
    anks::RackParameters filter;
    filter.type = Module::Filter;
    filter.lfoDepth = 0;
    anks::applyDrift(filter, 0, l, s, 12, 12);
    check(filter.lfoDepth == 0, "drift switched an LFO on");
    auto tape = tapeParameters();
    anks::applyDrift(tape, 0, l, s, 12, 12);
    check(tape.life[anks::tp_worn] == 0, "drift switched Abime on");
}
static void testDriftEngine() {
    auto reference = engineWith(false);
    auto plain = playNote(*reference, 24000);
    auto off = engineWith(true, false);
    check(distance(plain, playNote(*off, 24000)) == 0, "Derive OFF changed the sound");
    auto alive = engineWith(true);
    auto first = playNote(*alive, 24000);
    auto second = playNote(*alive, 24000);
    for (double v : first)
        check(std::isfinite(v) && std::abs(v) <= 1, "drift engine unstable");
    check(distance(plain, first) > 1, "Derive has no effect on the motor");
    check(distance(first, second) > 1, "two identical notes stay identical with Derive");
    // Quantite et Depart a zero : le moteur reste tel quel.
    auto zero = engineWith(true);
    zero->parameters.rack.modules[7].life[anks::dr_amount] = 0;
    zero->parameters.rack.modules[7].life[anks::dr_start] = 0;
    check(distance(plain, playNote(*zero, 24000)) < 1e-6, "Quantite zero changed the sound");
    // Aucune allocation pendant le son.
    auto e = engineWith(true);
    e->parameters.rack.modules[2].type = Module::Tape;
    e->parameters.rack.modules[2].mix = 1;
    e->prepare(48000);
    tracking = true;
    for (int note : {48, 55, 60})
        e->noteOn(note, 1, 1);
    for (int n = 0; n < 48000; ++n) {
        if (n % 128 == 0)
            e->beginBlock();
        check(std::isfinite(e->next()), "drift + tape produced NaN");
    }
    tracking = false;
    check(allocations == 0, "drift or tape allocated during audio");
}
static void testTapeBypassAndLevel() {
    for (double rate : {44100., 48000., 96000., 192000.}) {
        auto p = tapeParameters();
        auto out = renderTape(p, 48000, rate);
        double in = 0, wet = 0;
        for (int n = 0; n < 48000; ++n) {
            auto y = out[size_t(n)];
            check(std::isfinite(y.left) && std::isfinite(y.right), "tape unstable");
            in += input(n).left * input(n).left;
            wet += y.left * y.left;
        }
        const double db = 10 * std::log10(wet / in);
        check(std::abs(db) < 1.5, "tape defaults change the level too much");
        p.on = false;
        auto bypass = renderTape(p, 4800, rate);
        for (int n = 0; n < 4800; ++n)
            check(bypass[size_t(n)].left == input(n).left && bypass[size_t(n)].right == input(n).right,
                  "BANDE OFF not exact dry");
    }
}
static void testTapeAlignment() {
    // Reglages neutres : le son sort intact, simplement retarde de 5 ms (direct et traite alignes).
    auto p = tapeParameters();
    p.mix = .5;
    p.life[anks::tp_warmth] = 0;
    p.life[anks::tp_wow] = 0;
    p.life[anks::tp_flutter] = 0;
    p.life[anks::tp_hiss] = 0;
    p.life[anks::tp_speed] = 3;
    auto out = renderTape(p, 9600);
    const int delay = int(48000 * anks::TapeDsp::centerSeconds);
    double error = 0, energy = 0;
    for (int n = 2000; n < 9600; ++n) {
        const double x = input(n - delay).left;
        error += std::pow(out[size_t(n)].left - x, 2);
        energy += x * x;
    }
    check(error / energy < .01, "tape mix creates combing or loses the signal");
}
static void testTapeControls() {
    auto base = tapeParameters();
    base.life[anks::tp_hiss] = 0;
    auto plain = renderTape(base, 24000);
    auto measure = [&](anks::RackParameters p) {
        auto out = renderTape(p, 24000);
        double d = 0;
        for (size_t n = 0; n < out.size(); ++n)
            d += std::abs(out[n].left - plain[n].left);
        return d;
    };
    for (int field : {anks::tp_push, anks::tp_warmth, anks::tp_wow, anks::tp_flutter, anks::tp_worn}) {
        auto p = base;
        p.life[field] = anks::lifeFields[size_t(field)].max;
        check(measure(p) > 1, "tape control has no audible action");
    }
    auto slow = base;
    slow.life[anks::tp_speed] = 0;
    check(measure(slow) > 1, "tape speed does not round the highs");
    // Souffle : suit le volume, donc silence en entree = silence en sortie.
    auto noisy = base;
    noisy.life[anks::tp_hiss] = 1;
    auto d = std::make_unique<anks::StereoRackModule>();
    d->prepare(48000);
    d->configure(noisy, 220, 120, 0, true);
    double tail = 0;
    for (int n = 0; n < 96000; ++n) {
        auto y = d->next(n < 4800 ? input(n) : anks::Stereo{});
        if (n > 90000)
            tail = std::max(tail, std::abs(y.left));
    }
    check(tail < 1e-4, "hiss keeps playing in silence");
    // Grave intact : un 50 Hz pousse fort garde sa forme.
    auto heavy = base;
    heavy.life[anks::tp_push] = 18;
    heavy.life[anks::tp_warmth] = 1;
    auto peak = [&](bool keep) {
        heavy.life[anks::tp_bass] = keep ? 1 : 0;
        auto m = std::make_unique<anks::StereoRackModule>();
        m->prepare(48000);
        m->configure(heavy, 220, 120, 0, true);
        double top = 0;
        for (int n = 0; n < 48000; ++n) {
            double x = .8 * std::sin(2 * 3.14159265358979323846 * 50 * n / 48000);
            auto y = m->next({x, x});
            if (n > 24000)
                top = std::max(top, std::abs(y.left));
        }
        return top;
    };
    check(peak(true) > peak(false) + .05, "Grave intact does not protect the sub");
}
static void testTapeToggleWithoutClick() {
    auto p = tapeParameters();
    auto d = std::make_unique<anks::StereoRackModule>();
    d->prepare(48000);
    p.on = false;
    d->configure(p, 220, 120, 0, true);
    double previous = 0, jump = 0;
    for (int n = 0; n < 48000; ++n) {
        if (n == 12000 || n == 36000) {
            p.on = n == 12000;
            d->configure(p, 220, 120, 0);
        }
        double x = .5 * std::sin(n * .01);
        double y = d->next({x, x}).left;
        if (n > 0)
            jump = std::max(jump, std::abs(y - previous));
        previous = y;
    }
    check(jump < .05, "switching BANDE on/off clicks");
}
// 1.15.0 : la vie du rack (page Vie) a les memes plages que la DERIVE et le meme son.
static void testChassisLifeMatchesDrift() {
    for (int n = 0; n < 7; ++n) {
        const auto& c = anks::chassisFields[size_t(anks::lr_amount + n)];
        const auto& d = anks::lifeFields[size_t(anks::dr_amount + n)];
        check(c.min == d.min && c.max == d.max && c.step == d.step && c.initial == d.initial &&
                  c.skew == d.skew,
              "page Vie range differs from Derive");
    }
    // 1.18.0 : la vie du chassis ne deplace plus les reglages des briques (Modules sans effet).
    auto slot = engineWith(true);
    slot->parameters.rack.modules[7].life[anks::dr_modules] = 0;
    auto old = playNote(*slot, 24000);
    auto page = engineWith(false);
    auto& c = page->parameters.chassis;
    c[anks::life_on] = 1;
    for (int n = 0; n < 7; ++n)
        c[size_t(anks::lr_amount + n)] = slot->parameters.rack.modules[7].life[anks::dr_amount + n];
    c[anks::lr_modules] = 1;
    check(distance(old, playNote(*page, 24000)) == 0, "page Vie does not sound like the old Derive");
    // Interrupteur Vie eteint : rien ne bouge, meme avec des reglages.
    auto plain = playNote(*engineWith(false), 24000);
    auto off = engineWith(false);
    off->parameters.chassis = c;
    off->parameters.chassis[anks::life_on] = 0;
    off->parameters.chassis[anks::ls_drift] = 20;
    off->parameters.chassis[anks::ls_level] = 1;
    check(distance(plain, playNote(*off, 24000)) == 0, "Vie OFF changed the sound");
}
static void testSourceLife() {
    std::array<double, anks::chassisFieldCount> c = anks::chassisDefaults();
    c[anks::life_on] = 1;
    c[anks::ls_drift] = 8;
    c[anks::ls_speed] = 2;
    auto s = anks::driftSeed(4, 60, 1, 0);
    double low = 1e9, high = -1e9, apart = 0;
    for (int k = 0; k < 20000; ++k) {
        const double t = k * 128. / 48000;
        const double a = anks::sourceDriftCents(c, s, 0, t), b = anks::sourceDriftCents(c, s, 1, t);
        check(std::abs(a) <= 8 + 1e-9 && std::abs(b) <= 8 + 1e-9, "source drift beyond its cents");
        low = std::min(low, a);
        high = std::max(high, a);
        apart += std::abs(a - b);
    }
    check(high - low > 2, "source drift does not move");
    check(apart > 100, "oscillators A and B drift together");
    // Dans le moteur : deux notes identiques ne sonnent plus pareil, sans allocation.
    auto e = engineWith(false);
    e->parameters.chassis = c;
    e->parameters.chassis[anks::ls_level] = 1;
    e->parameters.chassis[anks::ls_env] = 1;
    e->parameters.chassis[anks::ls_phase] = 1;
    auto first = playNote(*e, 24000);
    auto second = playNote(*e, 24000);
    allocations = 0;
    tracking = true;
    for (int note : {48, 55, 60})
        e->noteOn(note, 1, 1);
    for (int n = 0; n < 24000; ++n) {
        if (n % 128 == 0)
            e->beginBlock();
        e->next();
    }
    tracking = false;
    check(allocations == 0, "source life allocated during audio");
    check(distance(first, second) > 1, "source life leaves two notes identical");
    for (double v : first)
        check(std::isfinite(v) && std::abs(v) <= 1, "source life unstable");
}
// 1.15.0 : Transposition +12 = la meme note jouee une octave plus haut.
static void testTranspose() {
    auto up = engineWith(false);
    up->parameters.chassis[anks::transpose] = 12;
    auto octave = engineWith(false);
    check(distance(playNote(*up, 24000, 57), playNote(*octave, 24000, 69)) < 1e-9, "Transposition +12");
    auto plain = engineWith(false);
    check(distance(playNote(*up, 24000, 57), playNote(*plain, 24000, 57)) > 1, "Transposition silent");
}
int main() {
    try {
        testChassisLifeMatchesDrift();
        testSourceLife();
        testTranspose();
        testDriftMotion();
        testDriftTargets();
        testDriftEngine();
        testTapeBypassAndLevel();
        testTapeAlignment();
        testTapeControls();
        testTapeToggleWithoutClick();
        std::cout << "PASS: page Vie (= DERIVE, OFF exact, vie de la source), Transposition, "
                     "DERIVE (hauteur, modules, voix, crans fixes, OFF exact) et BANDE (OFF exact, niveau, "
                     "alignement, reglages, souffle, grave intact, sans clic), sans allocation.\n";
        return 0;
    } catch (const std::exception& e) {
        tracking = false;
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
