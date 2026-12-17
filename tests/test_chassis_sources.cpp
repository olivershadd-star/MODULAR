// MODULAR 1.14.0 : sources du chassis (deux oscillateurs, bruit, sous-oscillateur, sync, glisse,
// enveloppe complete, lecture du WAV, detection de la racine) et cout processeur.
#include "Engine.h"
#include "PitchDetect.h"
#include <chrono>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
using anks::Engine;
static void check(bool b, const char* s) {
    if (!b)
        throw std::runtime_error(s);
}
static std::unique_ptr<Engine> oscillator() {
    auto e = std::make_unique<Engine>();
    e->parameters.morphSource = true;
    e->parameters.oscMorph = 1; // carre
    e->parameters.release = .01;
    e->parameters.bodiesOn = false;
    e->prepare(48000);
    return e;
}
static std::vector<double> render(Engine& e, int frames, int note = 57, int second = -1, int at = 0) {
    std::vector<double> out;
    out.reserve(size_t(frames));
    for (int n = 0; n < frames; ++n) {
        if (n % 128 == 0)
            e.beginBlock();
        if (n == 0)
            e.noteOn(note, 1, 1);
        if (second >= 0 && n == at) {
            e.noteOff(note, 1);
            e.noteOn(second, 1, 1);
        }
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
static double crossings(const std::vector<double>& x, size_t from, size_t to) {
    int count = 0;
    for (size_t i = from + 1; i < to; ++i)
        if (x[i - 1] < 0 && x[i] >= 0)
            ++count;
    return 48000. * count / double(to - from);
}
static double rms(const std::vector<double>& x, size_t from, size_t to) {
    double s = 0;
    for (size_t i = from; i < to; ++i)
        s += x[i] * x[i];
    return std::sqrt(s / double(to - from));
}
// Reglages de depart : B, bruit et sous-oscillateur coupes ne changent rien, meme si on touche leurs reglages.
static void testNeutral() {
    auto a = oscillator(), b = oscillator();
    auto& c = b->parameters.chassis;
    c[anks::ob_morph] = .2;
    c[anks::ob_tune] = 7;
    c[anks::noise_color] = 1;
    c[anks::env_decay] = 4; // sustain a 100 % : le decay n'agit pas
    c[anks::wv_tune] = 5;   // reglage du WAV : sans effet sur les oscillateurs
    check(difference(render(*a, 9600), render(*b, 9600)) == 0, "neutral chassis settings changed the sound");
}
// Largeur : 50 % = carre d'origine ; 20 % = autre forme, meme hauteur.
static void testWidth() {
    auto a = oscillator(), b = oscillator();
    b->parameters.chassis[anks::oa_width] = 20;
    auto x = render(*a, 9600), y = render(*b, 9600);
    check(difference(x, y) > .05, "pulse width does nothing");
    check(std::abs(crossings(x, 2400, 9600) - crossings(y, 2400, 9600)) < 8, "pulse width changed the pitch");
}
// Oscillateur B, sync, sous-oscillateur, bruit.
static void testLayers() {
    auto a = oscillator(), b = oscillator(), s = oscillator(), sub = oscillator(), n = oscillator();
    for (auto* e : {b.get(), s.get()}) {
        e->parameters.chassis[anks::ob_level] = 0;
        e->parameters.chassis[anks::ob_tune] = 7;
    }
    s->parameters.chassis[anks::osc_sync] = 1;
    sub->parameters.chassis[anks::oa_level] = anks::offDb;
    sub->parameters.chassis[anks::sub_level] = 0;
    n->parameters.chassis[anks::oa_level] = anks::offDb;
    n->parameters.chassis[anks::noise_level] = 0;
    auto x = render(*a, 9600), yb = render(*b, 9600), ys = render(*s, 9600);
    check(difference(x, yb) > .05, "oscillator B silent");
    check(difference(yb, ys) > .05, "sync does nothing");
    auto ysub = render(*sub, 9600);
    check(std::abs(crossings(ysub, 2400, 9600) - 110) < 4, "sub oscillator not one octave below A (220 Hz)");
    auto yn = render(*n, 9600);
    check(crossings(yn, 2400, 9600) > 3000 && rms(yn, 2400, 9600) > .02, "noise missing");
    n->parameters.chassis[anks::noise_color] = 1;
    check(crossings(render(*n, 9600), 2400, 9600) < crossings(yn, 2400, 9600) * .8, "pink noise not softer");
}
// Glisse : la deuxieme note part de la premiere et arrive a la sienne.
static void testGlide() {
    auto e = oscillator();
    e->parameters.oscMorph = 0; // sinus
    e->parameters.chassis[anks::glide] = .3;
    auto x = render(*e, 48000, 45, 57, 4800); // 110 Hz puis 220 Hz
    check(crossings(x, 4900, 6000) < 160, "glide did not start from the previous note");
    check(std::abs(crossings(x, 30000, 48000) - 220) < 4, "glide did not reach the note");
}
// Enveloppe complete : apres le decay, le niveau tient au sustain.
static void testEnvelope() {
    auto a = oscillator(), b = oscillator();
    b->parameters.chassis[anks::env_sustain] = .3;
    b->parameters.chassis[anks::env_decay] = .05;
    auto x = render(*a, 24000), y = render(*b, 24000);
    const double ratio = rms(y, 12000, 24000) / rms(x, 12000, 24000);
    check(std::abs(ratio - .3) < .03, "sustain level wrong");
}
// Lecture du WAV : envers, debut / fin, gain, fondu, accord.
static void testWave() {
    static anks::Sample s;
    s.rate = 48000;
    s.mono.resize(48000);
    for (size_t i = 0; i < s.mono.size(); ++i)
        s.mono[i] = float(double(i) / 48000 * .5); // rampe montante
    auto make = [&] {
        auto e = std::make_unique<Engine>();
        e->sample = &s;
        e->parameters.useSample = true;
        e->parameters.root = 60;
        e->parameters.release = .01;
        e->parameters.bodiesOn = false;
        e->prepare(48000);
        return e;
    };
    auto plain = make(), reverse = make(), region = make(), loud = make(), fade = make();
    reverse->parameters.chassis[anks::wv_reverse] = 1;
    region->parameters.chassis[anks::wv_start] = .5;
    loud->parameters.chassis[anks::wv_gain] = 6.0206;
    fade->parameters.chassis[anks::wv_fade_in] = 200;
    auto x = render(*plain, 4800, 60), r = render(*reverse, 4800, 60), g = render(*region, 4800, 60);
    check(r[2400] > x[2400] + .3, "reverse does not start from the end");
    check(g[2400] > x[2400] + .2, "start point ignored");
    check(std::abs(render(*loud, 4800, 60)[2400] / x[2400] - 2) < .01, "gain wrong");
    check(render(*fade, 4800, 60)[2400] < x[2400] * .5, "fade in missing");
    auto up = make();
    up->parameters.chassis[anks::wv_tune] = 12;
    check(render(*up, 4800, 60)[2400] > x[2400] * 1.9, "wave tune does not speed the reading");
}
// Racine : note detectee d'un son tonal, aucune note pour du bruit.
static void testPitch() {
    std::vector<float> sine(48000), noise(48000), saw(48000);
    uint32_t r = 1;
    for (size_t i = 0; i < sine.size(); ++i) {
        sine[i] = float(.5 * std::sin(2 * anks::pi * 220 * double(i) / 48000));
        saw[i] = float(.4 * (std::fmod(110 * double(i) / 48000, 1.) * 2 - 1));
        r ^= r << 13;
        r ^= r >> 17;
        r ^= r << 5;
        noise[i] = float(double(r) / 4294967295.0 - .5);
    }
    check(anks::detectPitch(sine, 48000).note == 57, "sine 220 Hz not detected as A3");
    check(anks::detectPitch(saw, 48000).note == 45, "saw 110 Hz not detected as A2");
    check(anks::detectPitch(noise, 48000).note < 0, "noise given a note");
}
// Cout processeur : 16 voix, rack charge, oscillateur A seul puis A + B + bruit + sous-oscillateur.
static double cost(bool rich) {
    auto e = std::make_unique<Engine>();
    auto& p = e->parameters;
    p.morphSource = true;
    p.oscMorph = .8;
    p.polyphony = 16;
    p.rack.enabled = true;
    const int types[] = {Module::Filter, Module::Saturation, Module::Delay, Module::Phaser};
    for (int i = 0; i < 4; ++i)
        p.rack.modules[size_t(i)].type = types[i];
    if (rich) {
        p.chassis[anks::ob_level] = -3;
        p.chassis[anks::noise_level] = -12;
        p.chassis[anks::sub_level] = -6;
        p.chassis[anks::oa_width] = 30;
    }
    e->prepare(48000);
    for (int n = 0; n < 16; ++n)
        e->noteOn(40 + n * 2, 1, .8);
    const auto start = std::chrono::steady_clock::now();
    double sink = 0;
    for (int n = 0; n < 48000; ++n) {
        if (n % 128 == 0)
            e->beginBlock();
        sink += e->next();
    }
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    check(std::isfinite(sink), "cpu render invalid");
    return seconds; // temps de calcul pour 1 seconde de son
}
int main() {
    try {
        testNeutral();
        testWidth();
        testLayers();
        testGlide();
        testEnvelope();
        testWave();
        testPitch();
        cost(false);
        const double before = cost(false), after = cost(true);
        std::cout << "Processeur, 16 voix + rack de 4 modules, 1 s de son : oscillateur A seul "
                  << before * 100 << " %, A + B + bruit + sous-osc. " << after * 100 << " % d'un coeur.\n";
        check(after < before * 1.6, "chassis sources too expensive");
        std::cout
            << "PASS: sources du chassis (neutres au depart, largeur, B, sync, sous-osc., bruit, glisse, "
               "enveloppe, wave, racine, processeur).\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
