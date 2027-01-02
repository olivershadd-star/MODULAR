#pragma once
// MODULAR M+ (1.16.9) : l'edition pour la Maschine+ (systeme 2.4.0 et plus, plugins Linux x86-64 depuis la
// carte SD).
// La Maschine+ n'ouvre jamais la fenetre d'un plugin : elle montre ses parametres sur les potards, dans leur
// ordre,
// huit par page. Cette enveloppe contient un moteur MODULAR complet (ModularProcessor, invisible pour l'hote)
// et ne
// montre que 64 potards nommes, en 8 pages. Chaque potard recopie sa valeur sur le reglage MODULAR qu'il
// pilote.
// Etat de depart (l'ADN) : oscillateurs -> Double corps (A) -> Granulaire (B), macros vides, 6 voix.
#include "PluginProcessor.h"

namespace mplus {

// Un potard de la Maschine : le reglage MODULAR qu'il pilote. slot >= 0 : un des 8 premiers reglages du type
// d'oscillateur choisi (A = 0, B = 1), qui change avec le type.
struct Link {
    const char* name;
    const char* id;
    int slot = -1, knob = 0;
};
inline constexpr int pageCount = 8, knobsPerPage = 8, linkCount = pageCount * knobsPerPage;
inline const char* pageNames[pageCount] = {"Source",  "Osc A",     "Osc B",   "Double corps",
                                           "Granul.", "Env & Vie", "Melange", "Sortie"};
// L'ordre est celui des pages de la Maschine (8 par page). Ne jamais changer l'ordre : les sons Maschine
// enregistres
// retrouvent leurs potards par leur rang.
inline const std::array<Link, linkCount>& links() {
    static const std::array<Link, linkCount> l{{
        // 1 Source
        {"Source", "zcr_source"},
        {"Type A", "oa_type"},
        {"Type B", "ob_type"},
        {"Niveau A", "oa_level"},
        {"Niveau B", "ob_level"},
        {"Accord B", "ob_tune"},
        {"Bruit", "noise_level"},
        {"Sub", "sub_level"},
        // 2 Osc A : les 8 premiers reglages du type de A
        {"A 1", "", 0, 0},
        {"A 2", "", 0, 1},
        {"A 3", "", 0, 2},
        {"A 4", "", 0, 3},
        {"A 5", "", 0, 4},
        {"A 6", "", 0, 5},
        {"A 7", "", 0, 6},
        {"A 8", "", 0, 7},
        // 3 Osc B
        {"B 1", "", 1, 0},
        {"B 2", "", 1, 1},
        {"B 3", "", 1, 2},
        {"B 4", "", 1, 3},
        {"B 5", "", 1, 4},
        {"B 6", "", 1, 5},
        {"B 7", "", 1, 6},
        {"B 8", "", 1, 7},
        // 4 Double corps (emplacement A)
        {"Resonance", "m1_b1_decay"},
        {"Brillance", "m1_b1_brightness"},
        {"Position", "m1_b1_position"},
        {"Accord 1", "m1_b1_detune"},
        {"Reson. 2", "m1_b2_decay"},
        {"Accord 2", "m1_b2_detune"},
        {"Balance", "m1_balance"},
        {"Mix DC", "m1_mix"},
        // 5 Granulaire (emplacement B)
        {"Grain", "m2_grain_size"},
        {"Densite", "m2_density"},
        {"Recul", "m2_position"},
        {"Dispers.", "m2_scatter"},
        {"Hauteur", "m2_pitch"},
        {"Douceur", "m2_grain_softness"},
        {"Mode", "m2_grain_mode"},
        {"Mix Gran", "m2_mix"},
        // 6 Enveloppe et Vie
        {"Attaque", "attack"},
        {"Decay", "env_decay"},
        {"Sustain", "env_sustain"},
        {"Relach.", "release"},
        {"Glisse", "glide"},
        {"Vie", "lr_amount"},
        {"Derive", "ls_drift"},
        {"Transpo", "transpose"},
        // 7 Melange des oscillateurs
        {"Octave A", "oa_octave"},
        {"Octave B", "ob_octave"},
        {"Epaiss.", "osc_thick"},
        {"Sync", "sync_amount"},
        {"FM B>A", "fm_amount"},
        {"Anneau", "ring_level"},
        {"Couleur", "noise_color"},
        {"Oct. sub", "sub_octave"},
        // 8 Sortie
        {"Sortie", "output"},
        {"ZCR", "zcr_preset"},
        {"Voix", "polyphony"},
        {"DC on", "m1_on"},
        {"Gran on", "m2_on"},
        {"Bend", "bend_range"},
        {"Vit. vie", "lr_speed"},
        {"Vit. der", "ls_speed"},
    }};
    return l;
}

// 1.17.6 : la meme enveloppe sert a deux editions. M+ garde son rack fixe ; OSC ne contient que les
// oscillateurs, avec leurs 16 reglages, et laisse les briques a MODULAR BRIQUE.
struct Edition {
    const char* name;
    const Link* links;
    int count;
    bool rack;
    int voices;
};
inline const Edition& original() {
    static const Edition e{"MODULAR M+", links().data(), linkCount, true, 6};
    return e;
}
const Edition& oscillators();

class Processor final : public juce::AudioProcessor {
public:
    explicit Processor(const Edition& chosen = original());
    const juce::String getName() const override { return edition.name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return inner.getTailLengthSeconds(); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "ADN"; }
    void changeProgramName(int, const juce::String&) override {}
    // Pas de fenetre : la Maschine+ ne l'ouvrirait pas.
    bool hasEditor() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override {
        return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }
    // Deux MODULAR OSC dans un meme projet ne vivent pas au meme rythme.
    void giveOwnLife() { inner.giveOwnLife(); }
    void prepareToPlay(double rate, int block) override;
    void releaseResources() override { inner.releaseResources(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void getStateInformation(juce::MemoryBlock& data) override { inner.getStateInformation(data); }
    void setStateInformation(const void* data, int size) override;

    // Pour les tests : le moteur MODULAR et le reglage MODULAR qu'un potard pilote en ce moment.
    ModularProcessor& engine() { return inner; }
    juce::RangedAudioParameter* target(int link) const;
    juce::RangedAudioParameter* knob(int link) const { return knobs[size_t(link)]; }

private:
    const Edition& edition;
    const Link& linkAt(int i) const { return edition.links[i]; }
    ModularProcessor inner;
    std::vector<juce::RangedAudioParameter*> knobs;
    std::vector<float> sent;
    std::array<int, 2> types{{-1, -1}};
    void setupDna();
    void addKnobs();
    juce::String describe(int link, float value) const;
    int typeOf(int slot) const;
    void pull(int link);
    void reviveOldSound();
    void follow(bool forced);
    void forward();
};

} // namespace mplus
