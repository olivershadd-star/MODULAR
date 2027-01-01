// Tests des briques MODULAR pour la Maschine+ : potards, son, niveau, sauvegarde, repos, charge.
#include "BrickProcessor.h"
#include "RackSchema.h"
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr int block = 128;
constexpr double rate = 44100;
const int types[] = {anks::Module::Resonator, anks::Module::Granular, anks::Module::Filter,
                     anks::Module::Saturation, anks::Module::BitCrusher};

void check(bool ok, const juce::String& what) {
    if (!ok)
        throw std::runtime_error(what.toStdString());
}

juce::RangedAudioParameter* knob(brick::Processor& p, const juce::String& id) {
    for (auto* each : p.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(each); ranged && ranged->paramID == id)
            return ranged;
    throw std::runtime_error(("potard absent : " + id).toStdString());
}

void turn(brick::Processor& p, const juce::String& id, float value) {
    auto* k = knob(p, id);
    k->setValueNotifyingHost(k->convertTo0to1(value));
}

// Un accord de trois dents de scie, a -12 dB environ : le genre de son que donne un synthe charge.
struct Chord {
    double phase[3]{};
    void fill(juce::AudioBuffer<float>& audio) {
        const double notes[] = {110, 130.81, 164.81};
        for (int i = 0; i < audio.getNumSamples(); ++i) {
            double x = 0;
            for (int n = 0; n < 3; ++n) {
                phase[n] += notes[n] / rate;
                phase[n] -= std::floor(phase[n]);
                x += (2 * phase[n] - 1) * .12;
            }
            audio.setSample(0, i, float(x));
            audio.setSample(1, i, float(x * .8));
        }
    }
};

struct Measure {
    double in = 0, out = 0, difference = 0, peak = 0;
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

void checkKnobs(brick::Processor& p) {
    check(!p.hasEditor(), "pas de fenetre");
    const auto& params = p.getParameters();
    check(params.size() >= 8, "une page pleine");
    check(params[6]->getName(64) == "Melange" && params[7]->getName(64) == "Sortie", "fin de page 1");
    for (auto* each : params) {
        check(each->getName(64).length() <= 10, "nom court : " + each->getName(64));
        for (float v : {0.f, .5f, 1.f}) {
            const auto text = each->getText(v, 16);
            check(text.isNotEmpty() && text.length() <= 12, "valeur lisible : " + text);
        }
    }
}

void checkState(int type) {
    brick::Processor a(type), b(type);
    for (auto* each : a.getParameters())
        each->setValueNotifyingHost(.37f);
    juce::MemoryBlock data;
    a.getStateInformation(data);
    b.setStateInformation(data.getData(), int(data.getSize()));
    for (int i = 0; i < a.getParameters().size(); ++i)
        check(std::abs(a.getParameters()[i]->getValue() - b.getParameters()[i]->getValue()) < 1e-3f,
              "reglage retrouve : " + a.getParameters()[i]->getName(64));
}

void checkDry(int type) {
    brick::Processor p(type);
    turn(p, "mix", 0);
    p.prepareToPlay(rate, block);
    const auto m = play(p, 1);
    check(db(m.difference, m.in) < -80, "melange a 0 : son intact");
}

// Chaque potard pousse a fond, l'un apres l'autre : rien ne doit exploser.
void checkExtremes(int type) {
    brick::Processor p(type);
    p.prepareToPlay(rate, block);
    for (auto* each : p.getParameters())
        for (float v : {0.f, 1.f, each->getDefaultValue()}) {
            each->setValueNotifyingHost(v);
            const auto m = play(p, .05, 0);
            check(m.peak <= 16.01, "niveau borne : " + each->getName(64));
        }
}

void checkRest(int type) {
    brick::Processor p(type);
    p.prepareToPlay(rate, block);
    play(p, .5, 0);
    juce::AudioBuffer<float> audio(2, block);
    juce::MidiBuffer midi;
    for (int b = 0; b < int(40 * rate / block) && !p.resting(); ++b) {
        audio.clear();
        p.processBlock(audio, midi);
    }
    check(p.resting(), "la brique dort apres le silence");
    const auto m = play(p, .5, .5);
    check(m.out > 0 && !p.resting(), "la brique se reveille");
}

void report(int type) {
    brick::Processor p(type);
    p.prepareToPlay(rate, block);
    const auto start = std::chrono::steady_clock::now();
    const auto m = play(p, 4);
    const double spent = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::cout << p.getName() << " : niveau " << juce::String(db(m.out, m.in), 1) << " dB, effet "
              << juce::String(db(m.difference, m.in), 1) << " dB, crete " << juce::String(m.peak, 2)
              << ", charge " << juce::String(100 * spent / 5, 2) << " %\n";
    check(m.out > 0 && db(m.difference, m.in) > -40, "la brique change le son");
    check(std::abs(db(m.out, m.in)) < 9, "niveau de depart proche de l'entree");
    check(m.peak < 1, "pas de depassement au reglage de depart");
}

// Le meme module dans MODULAR et en brique : meme calcul, meme son.
void checkSameAsRack() {
    brick::Processor p(anks::Module::Saturation);
    p.prepareToPlay(rate, block);
    anks::StereoRackModule rack;
    rack.prepare(rate);
    rack.setGate(true);
    anks::RackParameters r;
    r.type = anks::Module::Saturation;
    r.mix = 1;
    rack.configure(r, 110, 120, 0, true, true);
    juce::AudioBuffer<float> audio(2, block), dry(2, block);
    juce::MidiBuffer midi;
    Chord chord;
    for (int b = 0; b < 200; ++b) {
        chord.fill(audio);
        dry.makeCopyOf(audio);
        p.processBlock(audio, midi);
        for (int i = 0; i < block; ++i) {
            const auto y = rack.next({dry.getSample(0, i), dry.getSample(1, i)});
            check(std::abs(y.left - audio.getSample(0, i)) < 1e-5, "meme son que le rack");
        }
    }
}
} // namespace

int main() {
    juce::ScopedJuceInitialiser_GUI juceReady;
    int failures = 0;
    for (const int type : types) {
        try {
            report(type);
            brick::Processor p(type);
            checkKnobs(p);
            checkState(type);
            checkDry(type);
            checkExtremes(type);
            checkRest(type);
        } catch (const std::exception& error) {
            ++failures;
            std::cout << "  ECHEC " << brick::sheetOf(type).name << " : " << error.what() << "\n";
        }
    }
    try {
        checkSameAsRack();
    } catch (const std::exception& error) {
        ++failures;
        std::cout << "  ECHEC : " << error.what() << "\n";
    }
    std::cout << (failures ? "Briques : a corriger\n" : "Briques : tout est bon\n");
    return failures;
}
