// Tests de MODULAR BRIQUE : les 23 briques, leurs potards, le son, les niveaux, la sauvegarde, le repos, le
// changement de brique pendant la lecture, la charge.
#include "BrickProcessor.h"
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr int block = 128;
constexpr double rate = 44100;

void check(bool ok, const juce::String& what) {
    if (!ok)
        throw std::runtime_error(what.toStdString());
}

// Notes repetees : trois dents de scie, a -12 dB environ, comme un synthe joue au sequenceur.
struct Chord {
    double phase[3]{};
    int64_t time = 0;
    void fill(juce::AudioBuffer<float>& audio) {
        const double notes[] = {110, 130.81, 164.81};
        for (int i = 0; i < audio.getNumSamples(); ++i, ++time) {
            const double at = std::fmod(double(time) / rate, .5);
            const double shape =
                std::min(1., at / .005) * (at < .35 ? 1 : std::max(0., 1 - (at - .35) / .05));
            double x = 0;
            for (int n = 0; n < 3; ++n) {
                phase[n] += notes[n] / rate;
                phase[n] -= std::floor(phase[n]);
                x += (2 * phase[n] - 1) * .12;
            }
            audio.setSample(0, i, float(x * shape));
            audio.setSample(1, i, float(x * shape * .8));
        }
    }
};

struct Measure {
    double in = 0, out = 0, difference = 0, peak = 0, jump = 0;
};

Measure play(brick::Processor& p, double seconds, double skip = 1) {
    juce::AudioBuffer<float> audio(2, block), dry(2, block);
    juce::MidiBuffer midi;
    Chord chord;
    Measure m;
    for (int b = 0; b < int((seconds + skip) * rate / block); ++b) {
        chord.fill(audio);
        dry.makeCopyOf(audio);
        p.processBlock(audio, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < block; ++i) {
                const double x = dry.getSample(c, i), y = audio.getSample(c, i);
                check(std::isfinite(y), "son fini");
                m.peak = std::max(m.peak, std::abs(y));
                if (b * block < skip * rate)
                    continue;
                m.in += x * x;
                m.out += y * y;
                m.difference += (x - y) * (x - y);
            }
    }
    return m;
}

double db(double a, double b) {
    return 10 * std::log10(std::max(a, 1e-20) / std::max(b, 1e-20));
}

void turn(brick::Processor& p, const juce::String& id, float value) {
    auto* k = p.knob(id);
    check(k != nullptr, "potard absent : " + id);
    k->setValueNotifyingHost(value);
}

void pick(brick::Processor& p, int index) {
    turn(p, "brique", board::place(index, int(brick::sheets().size())));
}

void checkKnobs(int index) {
    brick::Processor p;
    pick(p, index);
    p.prepareToPlay(rate, block);
    play(p, .05, 0);
    check(p.current() == index, "le potard Brique choisit");
    const auto& sheet = brick::sheets()[size_t(index)];
    check(p.knob("brique")->getCurrentValueAsText() == sheet.name, "nom de la brique affiche");
    for (size_t k = 0; k < sheet.fields.size(); ++k) {
        auto* each = p.getParameters()[int(k < 5 ? k + 1 : k + 3)];
        for (float v : {0.f, .5f, 1.f}) {
            const auto text = each->getText(v, 64);
            check(text.startsWith(sheet.fields[k].name) && text.length() <= 18, "texte : " + text);
        }
    }
}

void checkDry(int index) {
    brick::Processor p;
    pick(p, index);
    turn(p, "mix", 0);
    p.prepareToPlay(rate, block);
    p.choose(index);
    const auto type = brick::sheets()[size_t(index)].type;
    const bool delayed = type == anks::Module::SpectralFreeze || type == anks::Module::FrequencyShifter ||
                         type == anks::Module::SurgeTreemonster || type == anks::Module::Tape ||
                         type == anks::Module::SurgeRotary;
    play(p, .2, 0);
    turn(p, "mix", 0);
    const auto m = play(p, 1, .5);
    check(delayed ? std::abs(db(m.out, m.in)) < .2 : db(m.difference, m.in) < -60,
          "melange a 0 : son intact");
}

// Chaque potard pousse a fond : rien ne doit exploser.
void checkExtremes(int index) {
    brick::Processor p;
    pick(p, index);
    p.prepareToPlay(rate, block);
    play(p, .05, 0);
    for (int i = 1; i < p.getParameters().size(); ++i) {
        auto* each = p.getParameters()[i];
        const float before = each->getValue();
        for (float v : {0.f, 1.f, before}) {
            each->setValueNotifyingHost(v);
            check(play(p, .05, 0).peak <= 16.01, "niveau borne : " + each->getName(64));
        }
    }
}

void checkRest(int index) {
    brick::Processor p;
    pick(p, index);
    p.prepareToPlay(rate, block);
    play(p, .5, 0);
    juce::AudioBuffer<float> audio(2, block);
    juce::MidiBuffer midi;
    for (int b = 0; b < int(40 * rate / block) && !p.resting(); ++b) {
        audio.clear();
        p.processBlock(audio, midi);
    }
    const auto type = brick::sheets()[size_t(index)].type;
    if (type == anks::Module::Tape) // le souffle de la bande ne s'arrete jamais
        return;
    check(p.resting(), "la brique dort apres le silence");
    check(play(p, .5, .5).out > 0 && !p.resting(), "la brique se reveille");
}

void report(int index) {
    brick::Processor p;
    pick(p, index);
    p.prepareToPlay(rate, block);
    if (brick::sheets()[size_t(index)].type == anks::Module::SpectralFreeze) {
        play(p, .3, 0);
        turn(p, "r01", 1);
    }
    const auto start = std::chrono::steady_clock::now();
    const auto m = play(p, 4);
    const double spent = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::cout << juce::String(brick::sheets()[size_t(index)].name).paddedRight(' ', 13) << " niveau "
              << juce::String(db(m.out, m.in), 1).paddedLeft(' ', 6) << " dB, effet "
              << juce::String(db(m.difference, m.in), 1).paddedLeft(' ', 6) << " dB, crete "
              << juce::String(m.peak, 2) << ", charge " << juce::String(100 * spent / 5, 2) << " %\n";
    check(m.out > 0 && db(m.difference, m.in) > -30, "la brique change le son");
    check(std::abs(db(m.out, m.in)) < 7, "niveau de depart proche de l'entree");
    check(m.peak < 1, "pas de depassement au depart");
}

// Chaque brique garde ses reglages quand on en choisit une autre, et tout revient avec le projet.
void checkMemory() {
    brick::Processor a;
    a.prepareToPlay(rate, block);
    const int count = int(brick::sheets().size());
    for (int i = 0; i < count; ++i) {
        pick(a, i);
        play(a, .02, 0);
        turn(a, "r01", .25f + .02f * float(i));
        turn(a, "mix", .5f);
        play(a, .02, 0);
    }
    pick(a, 9);
    play(a, .02, 0);
    const auto wanted = a.knob("r01")->getCurrentValueAsText();
    check(std::abs(a.knob("mix")->getValue() - .5f) < .01f, "la brique retrouve son melange");
    juce::MemoryBlock data;
    a.getStateInformation(data);
    brick::Processor b;
    b.setStateInformation(data.getData(), int(data.getSize()));
    b.prepareToPlay(rate, block);
    play(b, .05, 0);
    check(b.current() == 9, "rechargement : la brique");
    for (int i = 0; i < count; ++i) {
        pick(a, i);
        pick(b, i);
        play(a, .02, 0);
        play(b, .02, 0);
        for (int k = 0; k < a.getParameters().size(); ++k)
            check(std::abs(a.getParameters()[k]->getValue() - b.getParameters()[k]->getValue()) < 1e-3f,
                  "rechargement : " + juce::String(brick::sheets()[size_t(i)].name));
    }
    check(wanted.startsWith("Grain"), "rechargement : texte");
}

// Passer d'une brique a l'autre pendant la lecture : pas de saut brutal dans le son.
void checkSwitch() {
    brick::Processor p;
    p.prepareToPlay(rate, block);
    juce::AudioBuffer<float> audio(2, block);
    juce::MidiBuffer midi;
    double phase = 0, last = 0, worst = 0;
    const int count = int(brick::sheets().size());
    const int distos[] = {0, 3, 8, 15}; // briques douces : un claquement viendrait du changement seul
    for (int b = 0; b < 800; ++b) {
        if (b % 40 == 20)
            pick(p, distos[(b / 40) % 4] % count);
        for (int i = 0; i < block; ++i) {
            phase += 110 / rate;
            const float x = float(.25 * std::sin(6.283185307 * phase));
            audio.setSample(0, i, x);
            audio.setSample(1, i, x);
        }
        p.processBlock(audio, midi);
        for (int i = 0; i < block; ++i) {
            const double jump = std::abs(audio.getSample(0, i) - last);
            if (jump > .05)
                std::cout << "  saut " << jump << " bloc " << b << " ech " << i << " brique " << p.current()
                          << "\n";
            worst = std::max(worst, jump);
            last = audio.getSample(0, i);
        }
    }
    std::cout << "changement de brique : plus grand saut " << worst << "\n";
    check(worst < .05, "changement de brique sans claquement");
}
} // namespace

int main() {
    juce::ScopedJuceInitialiser_GUI juceReady;
    int failures = 0;
    const auto attempt = [&](const juce::String& name, const std::function<void()>& test) {
        try {
            test();
        } catch (const std::exception& error) {
            ++failures;
            std::cout << "  ECHEC " << name << " : " << error.what() << "\n";
        }
    };
    check(brick::sheets().size() == 23, "23 briques");
    for (int i = 0; i < int(brick::sheets().size()); ++i) {
        const juce::String name = brick::sheets()[size_t(i)].name;
        attempt(name, [i] { report(i); });
        attempt(name, [i] { checkKnobs(i); });
        attempt(name, [i] { checkDry(i); });
        attempt(name, [i] { checkExtremes(i); });
        attempt(name, [i] { checkRest(i); });
    }
    attempt("memoire", checkMemory);
    attempt("changement", checkSwitch);
    std::cout << (failures ? "MODULAR BRIQUE : a corriger\n" : "MODULAR BRIQUE : tout est bon\n");
    return failures;
}
