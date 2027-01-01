// Tests de MODULAR ZCR : les 328 sons, le moteur complet, le multi-FX, les couches, la sauvegarde, la charge.
#include "ZcrProcessor.h"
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

double play(zcr::Processor& p, int note, double seconds, double hold) {
    juce::AudioBuffer<float> audio(2, block);
    double peak = 0;
    const int blocks = int(seconds * rate / block), off = int(hold * rate / block);
    for (int b = 0; b < blocks; ++b) {
        juce::MidiBuffer midi;
        if (note >= 0 && b == 0)
            midi.addEvent(juce::MidiMessage::noteOn(1, note, .8f), 3);
        if (note >= 0 && b == off)
            midi.addEvent(juce::MidiMessage::noteOff(1, note), 5);
        p.processBlock(audio, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < block; ++i)
                check(std::isfinite(audio.getSample(c, i)), "son fini");
        peak = std::max(peak, double(audio.getMagnitude(0, block)));
    }
    return peak;
}

void turn(zcr::Processor& p, const juce::String& id, float value) {
    auto* k = p.knob(id);
    check(k != nullptr, "potard absent : " + id);
    k->setValueNotifyingHost(value);
    play(p, -1, .01, 0);
}

void checkBank() {
    const auto& bank = zcr::Bank::shared();
    int count = 0, longest = 0;
    for (const auto& family : bank.families) {
        std::cout << "  " << family.name << " : " << family.sounds.size() << "\n";
        count += int(family.sounds.size());
        for (int s : family.sounds)
            longest = std::max(longest, bank.names[size_t(s)].length());
    }
    std::cout << count << " sons, " << bank.families.size() << " familles, nom le plus long " << longest
              << "\n";
    check(count == mcr7::numTonePresets() && count == 328, "328 sons");
}

// Chaque son de la banque, joue par les deux potards de la page 1, doit sonner sans deborder.
void checkEverySound() {
    zcr::Processor p;
    p.prepareToPlay(rate, block);
    const auto& bank = zcr::Bank::shared();
    int silent = 0, loud = 0;
    for (int f = 0; f < int(bank.families.size()); ++f) {
        turn(p, "famille", board::place(f, int(bank.families.size())));
        const int size = int(bank.families[size_t(f)].sounds.size());
        for (int s = 0; s < size; ++s) {
            turn(p, "son", board::place(s, size));
            const auto& name = bank.names[size_t(bank.families[size_t(f)].sounds[size_t(s)])];
            check(p.knob("son")->getCurrentValueAsText() == name, "nom affiche : " + name);
            const double peak = play(p, 48, .8, .5);
            silent += peak < .002;
            loud += peak > 2;
            if (peak < .002 || peak > 2)
                std::cout << "  a verifier : " << name << " crete " << peak << "\n";
        }
    }
    check(silent == 0, "aucun son muet");
    check(loud == 0, "aucun son qui deborde");
}

void checkKnobs() {
    zcr::Processor p;
    p.prepareToPlay(rate, block);
    const auto& params = p.getParameters();
    std::cout << params.size() << " potards, " << (params.size() + 7) / 8 << " pages\n";
    juce::StringArray seen;
    for (auto* each : params) {
        const auto name = each->getName(64);
        check(name.length() <= 10, "nom court : " + name);
        for (float v : {0.f, .33f, 1.f})
            check(each->getText(v, 64).isNotEmpty(), "texte : " + name);
        const auto id = dynamic_cast<board::Knob*>(each)->getParameterID();
        check(seen.addIfNotAlreadyThere(id), "identifiant unique : " + id);
    }
    for (int page = 0; page < 6; ++page) {
        juce::StringArray names;
        for (int i = page * 8; i < page * 8 + 8; ++i)
            names.add(params[i]->getName(64) + "=" + params[i]->getCurrentValueAsText());
        std::cout << "  page " << page + 1 << " : " << names.joinIntoString(", ") << "\n";
    }
}

void checkLayers() {
    zcr::Processor p;
    p.prepareToPlay(rate, block);
    turn(p, "couche", board::place(2, 4));
    turn(p, "sw", 1);
    turn(p, "oscType", board::place(3, 7)); // FM
    check(p.tone().getP(2, mcr7::PartialP::OscType) == mcr7::Choices::OscFM, "couche 3 en FM");
    check(p.knob("src1")->getCurrentValueAsText().startsWith("Rapport"),
          "les potards Source suivent le type");
    turn(p, "cutoff", .5f);
    const int third = p.tone().getP(2, mcr7::PartialP::Cutoff);
    turn(p, "couche", 0);
    check(p.tone().getP(2, mcr7::PartialP::Cutoff) == third, "changer de couche ne change pas le son");
    turn(p, "mfx", board::place(mcr7::Mfx::Delay, mcr7::Mfx::NumTypes));
    check(p.knob("fx1")->getCurrentValueAsText().startsWith("Sync"), "les potards FX suivent l'effet");
    check(play(p, 48, 1, .5) > .002, "son avec effet");
}

void checkState() {
    zcr::Processor a, b;
    a.prepareToPlay(rate, block);
    b.prepareToPlay(rate, block);
    a.loadSound(3, 7);
    play(a, -1, .01, 0);
    turn(a, "cutOfs", .8f);
    turn(a, "couche", board::place(1, 4));
    turn(a, "reso", .6f);
    turn(a, "mfx", board::place(mcr7::Mfx::TapeEcho, mcr7::Mfx::NumTypes));
    turn(a, "fx2", .9f);
    juce::MemoryBlock data;
    a.getStateInformation(data);
    b.setStateInformation(data.getData(), int(data.getSize()));
    play(b, -1, .05, 0);
    for (int i = 0; i < a.getParameters().size(); ++i)
        check(a.getParameters()[i]->getCurrentValueAsText() == b.getParameters()[i]->getCurrentValueAsText(),
              "reglage retrouve : " + a.getParameters()[i]->getName(64));
}

// Chaque potard a fond pendant une note, sur un son a deux couches.
void checkExtremes() {
    zcr::Processor p;
    p.prepareToPlay(rate, block);
    for (int i = 2; i < p.getParameters().size(); ++i) {
        auto* each = p.getParameters()[i];
        const float before = each->getValue();
        for (float v : {0.f, 1.f, before}) {
            each->setValueNotifyingHost(v);
            check(play(p, 50, .06, .03) < 16, "niveau borne : " + each->getName(64));
        }
    }
}

void checkLoad() {
    zcr::Processor p;
    p.prepareToPlay(rate, block);
    juce::AudioBuffer<float> audio(2, block);
    const auto start = std::chrono::steady_clock::now();
    for (int b = 0; b < int(4 * rate / block); ++b) {
        juce::MidiBuffer midi;
        if (b == 0)
            for (int note : {48, 51, 55, 58})
                midi.addEvent(juce::MidiMessage::noteOn(1, note, .8f), 0);
        p.processBlock(audio, midi);
    }
    const double spent = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    std::cout << "charge, 4 notes : " << 100 * spent / 4 << " % d'un coeur\n";
}
} // namespace

int main() {
    juce::ScopedJuceInitialiser_GUI juceReady;
    int failures = 0;
    const auto attempt = [&](const char* name, void (*test)()) {
        try {
            test();
        } catch (const std::exception& error) {
            ++failures;
            std::cout << "  ECHEC " << name << " : " << error.what() << "\n";
        }
    };
    attempt("banque", checkBank);
    attempt("potards", checkKnobs);
    attempt("couches", checkLayers);
    attempt("sauvegarde", checkState);
    attempt("extremes", checkExtremes);
    attempt("chaque son", checkEverySound);
    attempt("charge", checkLoad);
    std::cout << (failures ? "MODULAR ZCR : a corriger\n" : "MODULAR ZCR : tout est bon\n");
    return failures;
}
