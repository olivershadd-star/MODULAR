// Tests de l'edition MODULAR M+ (Maschine+) : 64 potards nommes, ADN, recopie vers MODULAR, changement de
// type,
// sauvegarde et rechargement, son a la note, pas de fenetre.
#include "MPlusProcessor.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
void check(bool ok, const char* what) {
    if (!ok)
        throw std::runtime_error(what);
}

float raw(mplus::Processor& p, const char* id) {
    return p.engine().state.getRawParameterValue(id)->load();
}

void render(mplus::Processor& p, int blocks, bool note, float& peak) {
    juce::AudioBuffer<float> buffer(2, 256);
    for (int b = 0; b < blocks; ++b) {
        juce::MidiBuffer midi;
        if (note && b == 0)
            midi.addEvent(juce::MidiMessage::noteOn(1, 48, 0.9f), 0);
        buffer.clear();
        p.processBlock(buffer, midi);
        peak = std::max(peak, buffer.getMagnitude(0, 256));
    }
}

void checkKnobs(mplus::Processor& p) {
    auto params = p.getParameters();
    check(params.size() == mplus::linkCount, "64 potards");
    check(!p.hasEditor() && p.createEditor() == nullptr, "pas de fenetre");
    for (int i = 0; i < mplus::linkCount; ++i) {
        check(params[i]->getName(64) == mplus::links()[size_t(i)].name, "nom du potard");
        const auto& l = mplus::links()[size_t(i)];
        if (l.slot < 0)
            check(p.target(i) != nullptr, l.id);
    }
    check(p.getName() == "MODULAR M+", "nom du plugin");
}

void checkDna(mplus::Processor& p) {
    check(p.engine().moduleType(0) == Module::Resonator, "ADN : Double corps en A");
    check(p.engine().moduleType(1) == Module::Granular, "ADN : Granulaire en B");
    check(raw(p, "rack_on") > .5f, "ADN : rack actif");
    check(std::lround(raw(p, "polyphony")) == 6, "ADN : 6 voix");
    check(raw(p, "zcr_source") < .5f && raw(p, "source_mode") > .5f, "ADN : oscillateurs");
    check(std::lround(raw(p, "oa_type")) == 1, "ADN : Analogique");
}

void checkForward(mplus::Processor& p) {
    float peak = 0;
    p.knob(24)->setValueNotifyingHost(0.25f); // Resonance du Double corps
    render(p, 1, false, peak);
    auto* t = p.target(24);
    const float snapped = t->convertTo0to1(t->convertFrom0to1(0.25f));
    check(std::abs(t->getValue() - snapped) < 1e-4f, "le potard pilote son reglage");
    auto* before = p.target(8);
    p.knob(1)->setValueNotifyingHost(p.target(1)->convertTo0to1(2)); // Type A : un autre type
    render(p, 1, false, peak);
    check(std::lround(raw(p, "oa_type")) == 2, "type A change");
    check(p.target(8) != nullptr && p.target(8) != before, "page Osc A suit le type");
    check(std::abs(p.knob(8)->getValue() - p.target(8)->getValue()) < 1e-4f, "potard repris du type");
    check(p.knob(8)->getCurrentValueAsText().isNotEmpty(), "texte du potard");
}

void checkState(mplus::Processor& p) {
    juce::MemoryBlock data;
    p.getStateInformation(data);
    auto owned = std::make_unique<mplus::Processor>();
    auto& q = *owned;
    q.prepareToPlay(44100, 256);
    q.setStateInformation(data.getData(), int(data.getSize()));
    check(std::abs(q.knob(24)->getValue() - p.target(24)->getValue()) < 1e-4f, "rechargement : potard");
    check(std::lround(raw(q, "oa_type")) == 2, "rechargement : type A");
    check(q.engine().moduleType(1) == Module::Granular, "rechargement : Granulaire");
}

// MODULAR OSC (1.17.6) : 16 reglages par oscillateur, pas de rack, chaque type sonne et s'affiche.
void checkOsc() {
    auto owned = std::make_unique<mplus::Processor>(mplus::oscillators());
    auto& p = *owned;
    p.prepareToPlay(44100, 256);
    check(p.getName() == "MODULAR OSC" && p.getParameters().size() == 64, "OSC : 8 pages");
    check(raw(p, "rack_on") > .5f && p.engine().moduleType(0) == Module::Empty, "OSC : rack vide");
    for (int i = 0; i < 64; ++i) {
        check(p.getParameters()[i]->getName(64).length() <= 10, "OSC : nom court");
        check(p.target(i) != nullptr, "OSC : potard relie");
    }
    for (int type = 1; type < anks::oscTypeCount; ++type) {
        auto fresh = std::make_unique<mplus::Processor>(mplus::oscillators());
        auto& q = *fresh;
        q.prepareToPlay(44100, 256);
        for (int slot = 0; slot < 2; ++slot)
            q.knob(slot)->setValueNotifyingHost(q.target(slot)->convertTo0to1(float(type)));
        float ignored = 0, peak = 0;
        render(q, 2, false, ignored);
        render(q, 120, true, peak);
        check(peak > .001f && peak < 1.5f && std::isfinite(peak), "OSC : le type sonne");
        juce::StringArray texts;
        for (int i = 8; i < 24; ++i) {
            texts.add(q.knob(i)->getCurrentValueAsText());
            check(q.target(i) != nullptr && texts[i - 8].length() <= 32, "OSC : texte");
        }
        std::cout << "  " << q.knob(0)->getCurrentValueAsText() << " (crete " << peak
                  << ") : " << texts.joinIntoString(", ") << std::endl;
    }
    juce::MemoryBlock data;
    p.knob(23)->setValueNotifyingHost(.75f); // A 16
    float peak = 0;
    render(p, 1, false, peak);
    p.getStateInformation(data);
    auto second = std::make_unique<mplus::Processor>(mplus::oscillators());
    second->prepareToPlay(44100, 256);
    second->setStateInformation(data.getData(), int(data.getSize()));
    for (int i = 0; i < 64; ++i)
        check(std::abs(second->knob(i)->getValue() - p.target(i)->getValue()) < 1e-3f, "OSC : rechargement");
    // 1.18.0 : la Vie du moteur sur un potard ; un son 1.17 avec l'ancienne Vie allumee y passe.
    check(p.knob(56)->getCurrentValueAsText() == "35 %" && std::abs(raw(p, "life_engine") - .35f) < .002f,
          "OSC : Vie au depart");
    auto set = [](mplus::Processor& x, const char* id, float v) {
        x.engine().state.getParameter(id)->setValueNotifyingHost(v);
    };
    set(p, "life_on", 1);
    set(p, "life_engine", 0);
    juce::MemoryBlock old;
    p.getStateInformation(old);
    second->setStateInformation(old.getData(), int(old.getSize()));
    check(raw(*second, "life_on") < .5f && std::abs(second->knob(56)->getValue() - .35f) < .002f,
          "OSC : ancien son avec la Vie");
}

int runTests() {
    juce::ScopedJuceInitialiser_GUI gui;
    auto p = std::make_unique<mplus::Processor>();
    p->prepareToPlay(44100, 256);
    checkKnobs(*p);
    checkDna(*p);
    float peak = 0;
    render(*p, 80, true, peak);
    check(peak > 0.001f && std::isfinite(peak), "son a la note");
    checkForward(*p);
    checkState(*p);
    checkOsc();
    std::cout << "MODULAR M+ et MODULAR OSC : tous les tests passent" << std::endl;
    return 0;
}
} // namespace

int main() {
    try {
        return runTests();
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << std::endl;
        return 1;
    }
}
