// MODULAR M+ : voir MPlusProcessor.h.
#include "MPlusProcessor.h"

namespace mplus {

Processor::Processor(const Edition& chosen)
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      edition(chosen), knobs(size_t(chosen.count)), sent(size_t(chosen.count)) {
    setupDna();
    addKnobs();
}

// L'ADN : oscillateurs (Analogique) -> Double corps (A) -> Granulaire (B), rack actif, 6 voix, sequenceur
// arrete.
void Processor::setupDna() {
    inner.chooseOscillatorSource();
    if (edition.rack) {
        inner.setModuleType(0, Module::Resonator);
        inner.setModuleType(1, Module::Granular);
    }
    // Rack allume mais vide : les oscillateurs sortent nus. (Rack eteint, le moteur reprend son ancien
    // circuit a resonateurs, qui colore et sature.)
    if (!edition.rack)
        for (int i = 0; i < ModularProcessor::slotCount; ++i)
            inner.setModuleType(i, Module::Empty);
    auto put = [&](const char* id, float value) {
        if (auto* p = inner.state.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(value));
    };
    put("rack_on", 1);
    put("polyphony", float(edition.voices));
    put("seq_on", 0);
    put("line_play", 0);
}

void Processor::addKnobs() {
    for (int i = 0; i < edition.count; ++i) {
        const auto& link = linkAt(i);
        auto* t = target(i);
        const float start = t != nullptr ? t->getValue() : 0.f;
        auto attributes = juce::AudioParameterFloatAttributes().withStringFromValueFunction(
            [this, i](float v, int) { return describe(i, v); });
        auto id = "k" + juce::String(i + 1).paddedLeft('0', 2);
        auto knob = std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{id, 1}, link.name, juce::NormalisableRange<float>(0, 1), start, attributes);
        knobs[size_t(i)] = knob.get();
        sent[size_t(i)] = start;
        addParameter(knob.release());
    }
    for (int slot = 0; slot < 2; ++slot)
        types[size_t(slot)] = typeOf(slot);
}

int Processor::typeOf(int slot) const {
    auto* raw = inner.state.getRawParameterValue(slot == 0 ? "oa_type" : "ob_type");
    return raw != nullptr ? int(raw->load() + .5f) : 0;
}

// Le reglage MODULAR que pilote un potard. Pour les pages Osc A / Osc B, il depend du type choisi ;
// le type Historique n'a pas de reglages de type (le potard n'agit pas).
juce::RangedAudioParameter* Processor::target(int link) const {
    const auto& l = linkAt(link);
    if (l.slot < 0)
        return inner.state.getParameter(l.id);
    const int type = typeOf(l.slot);
    if (type <= 0 || type >= anks::oscTypeCount)
        return nullptr;
    return inner.state.getParameter(ModularProcessor::oscKnobId(l.slot, anks::OscType(type), l.knob));
}

static juce::String unaccented(const char* utf8) {
    static const auto from = juce::String::fromUTF8("éèêëàâäîïôöûüùçÉÈÊÀÂÎÔÛÙÇ’");
    return juce::String::fromUTF8(utf8).replaceCharacters(from, "eeeeaaaiioouuucEEEAAIOUUC'");
}

// « Dérive de la largeur » devient « Deriv larg » : on retire les petits mots, puis on raccourcit les autres.
static juce::String shortLabel(const char* label) {
    auto words =
        juce::StringArray::fromTokens(unaccented(label).replace("l'", "").replace("d'", ""), " ", "");
    for (const char* small : {"de", "la", "le", "les", "des", "du", "a", "et", "par", "en", "au"})
        words.removeString(small);
    words.removeEmptyStrings();
    for (int length = 9; length >= 3; --length) {
        auto cut = words;
        for (auto& word : cut)
            word = word.substring(0, length);
        if (cut.joinIntoString(" ").length() <= 11)
            return cut.joinIntoString(" ");
    }
    return words.joinIntoString(" ").substring(0, 11).trim();
}

// Le texte d'un reglage de type d'oscillateur : nom court puis valeur, la case est etroite.
static juce::String oscText(const anks::OscKnob& k, float v) {
    const auto name = shortLabel(k.label);
    juce::String value(v, 2);
    if (k.unit == anks::OscUnit::Choice && k.names != nullptr)
        value = unaccented(k.names[juce::jlimit(int(k.min), int(k.max), juce::roundToInt(v)) - int(k.min)]);
    else if (k.unit == anks::OscUnit::Percent || k.unit == anks::OscUnit::Bipolar)
        value = juce::String(juce::roundToInt(v * 100)) + "%";
    else if (k.unit == anks::OscUnit::Hz)
        value = v >= 1000 ? juce::String(v / 1000, 1) + "k" : juce::String(v, v < 10 ? 2 : 0) + "Hz";
    else if (k.unit == anks::OscUnit::Cents)
        value = juce::String(juce::roundToInt(v)) + "ct";
    else if (k.unit == anks::OscUnit::Ms)
        value = juce::String(v, v < 10 ? 1 : 0) + "ms";
    else if (k.unit == anks::OscUnit::Seconds)
        value = juce::String(v, 2) + "s";
    else if (k.unit == anks::OscUnit::Count)
        value = juce::String(juce::roundToInt(v));
    else if (k.unit == anks::OscUnit::Semis)
        value = juce::String(v, 1) + "dt";
    else if (k.unit == anks::OscUnit::Db)
        value = juce::String(v, 1) + "dB";
    return name + " " + value;
}

static juce::String linkText(const juce::String& id, float v, const juce::String& fallback) {
    if (id == "oa_type" || id == "ob_type")
        return unaccented(anks::oscInfo(anks::OscType(juce::roundToInt(v))).name);
    if (id == "zcr_source")
        return v > .5f ? "ZCR" : "Oscillateurs";
    if (id == "ls_level")
        return juce::String(juce::roundToInt(v * 100)) + " %";
    if (id.endsWith("_level") || id == "output")
        return v <= anks::offDb ? juce::String("Coupe") : juce::String(v, 1) + " dB";
    if (id == "attack" || id == "release" || id == "env_decay" || id == "glide")
        return v < 1 ? juce::String(juce::roundToInt(v * 1000)) + " ms" : juce::String(v, 2) + " s";
    if (id == "env_sustain" || id == "sync_amount" || id == "fm_amount" || id == "noise_color" ||
        id == "ls_env")
        return juce::String(juce::roundToInt(v * 100)) + " %";
    if (id == "sub_shape")
        return juce::StringArray{"Sinus", "Carre", "Impulsion"}[juce::roundToInt(v)];
    if (id == "sub_octave")
        return v > .5f ? "-2" : "-1";
    if (id == "life_engine")
        return v <= 0 ? juce::String("Coupee") : juce::String(juce::roundToInt(v * 100)) + " %";
    if (id == "oa_start" || id == "ob_start")
        return juce::StringArray{"Fixe", "Libre", "Hasard"}[juce::roundToInt(v)];
    if (id == "pm_amount")
        return juce::String(juce::roundToInt(v * 24)) + " dt";
    return fallback;
}

juce::String Processor::describe(int link, float value) const {
    auto* t = target(link);
    if (t == nullptr)
        return "-";
    const auto& l = linkAt(link);
    const float real = t->convertFrom0to1(value);
    if (l.slot < 0)
        return linkText(l.id, real, (t->getText(value, 8) + " " + t->getLabel()).trim());
    const auto* page = anks::oscKnobs(anks::OscType(typeOf(l.slot)));
    return page != nullptr ? oscText((*page)[size_t(l.knob)], real) : t->getText(value, 8);
}

// Le potard reprend la valeur de son reglage MODULAR (apres un changement de type ou un rechargement).
void Processor::pull(int link) {
    auto* t = target(link);
    const float v = t != nullptr ? t->getValue() : 0.f;
    sent[size_t(link)] = v;
    if (knobs[size_t(link)]->getValue() != v)
        knobs[size_t(link)]->setValueNotifyingHost(v);
}

// Quand le type d'un oscillateur change, ses 8 potards pilotent d'autres reglages : ils reprennent leurs
// valeurs.
void Processor::follow(bool forced) {
    for (int slot = 0; slot < 2; ++slot) {
        const int type = typeOf(slot);
        if (!forced && type == types[size_t(slot)])
            continue;
        types[size_t(slot)] = type;
        for (int i = 0; i < edition.count; ++i)
            if (linkAt(i).slot == slot)
                pull(i);
    }
}

// Chaque potard tourne par la Maschine recopie sa valeur sur son reglage MODULAR.
void Processor::forward() {
    for (int i = 0; i < edition.count; ++i) {
        const float v = knobs[size_t(i)]->getValue();
        if (v == sent[size_t(i)])
            continue;
        sent[size_t(i)] = v;
        if (auto* t = target(i); t != nullptr && t->getValue() != v)
            t->setValueNotifyingHost(v);
    }
}

// 1.18.0 : un son OSC enregistre en 1.17 avec la Vie allumee passe a la vie du moteur (il n'a plus de potard
// pour l'ancienne).
void Processor::reviveOldSound() {
    auto* old = inner.state.getParameter("life_on");
    auto* now = inner.state.getParameter("life_engine");
    if (edition.rack || old->getValue() < .5f)
        return;
    old->setValueNotifyingHost(0);
    if (now->getValue() <= 0)
        now->setValueNotifyingHost(now->getDefaultValue());
}

void Processor::prepareToPlay(double rate, int block) {
    inner.setPlayConfigDetails(0, 2, rate, block);
    inner.prepareToPlay(rate, block);
    follow(true);
}

void Processor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    forward();
    follow(false);
    inner.setPlayHead(getPlayHead());
    inner.processBlock(buffer, midi);
}

void Processor::setStateInformation(const void* data, int size) {
    inner.setStateInformation(data, size);
    reviveOldSound();
    follow(true);
    for (int i = 0; i < edition.count; ++i)
        if (linkAt(i).slot < 0)
            pull(i);
}

// MODULAR OSC : types et niveaux, 16 reglages de A, 16 reglages de B, melange, enveloppe, vie et sortie.
const Edition& oscillators() {
    static const Link list[] = {
        // 1 Sources
        {"Type A", "oa_type"},
        {"Type B", "ob_type"},
        {"Niveau A", "oa_level"},
        {"Niveau B", "ob_level"},
        {"Accord A", "osc_tune"},
        {"Accord B", "ob_tune"},
        {"Bruit", "noise_level"},
        {"Sub", "sub_level"},
        // 2 et 3 Oscillateur A
        {"A 1", "", 0, 0},
        {"A 2", "", 0, 1},
        {"A 3", "", 0, 2},
        {"A 4", "", 0, 3},
        {"A 5", "", 0, 4},
        {"A 6", "", 0, 5},
        {"A 7", "", 0, 6},
        {"A 8", "", 0, 7},
        {"A 9", "", 0, 8},
        {"A 10", "", 0, 9},
        {"A 11", "", 0, 10},
        {"A 12", "", 0, 11},
        {"A 13", "", 0, 12},
        {"A 14", "", 0, 13},
        {"A 15", "", 0, 14},
        {"A 16", "", 0, 15},
        // 4 et 5 Oscillateur B
        {"B 1", "", 1, 0},
        {"B 2", "", 1, 1},
        {"B 3", "", 1, 2},
        {"B 4", "", 1, 3},
        {"B 5", "", 1, 4},
        {"B 6", "", 1, 5},
        {"B 7", "", 1, 6},
        {"B 8", "", 1, 7},
        {"B 9", "", 1, 8},
        {"B 10", "", 1, 9},
        {"B 11", "", 1, 10},
        {"B 12", "", 1, 11},
        {"B 13", "", 1, 12},
        {"B 14", "", 1, 13},
        {"B 15", "", 1, 14},
        {"B 16", "", 1, 15},
        // 6 Melange
        {"Octave A", "oa_octave"},
        {"Octave B", "ob_octave"},
        {"Epaiss.", "osc_thick"},
        {"Sync", "sync_amount"},
        {"FM B>A", "fm_amount"},
        {"Anneau", "ring_level"},
        {"Couleur", "noise_color"},
        {"Oct. sub", "sub_octave"},
        // 7 Enveloppe et hauteur
        {"Attaque", "attack"},
        {"Declin", "env_decay"},
        {"Maintien", "env_sustain"},
        {"Relache", "release"},
        {"Glisse", "glide"},
        {"Transpo", "transpose"},
        {"Molette", "bend_range"},
        {"Forme sub", "sub_shape"},
        // 8 Vie et sortie
        // 1.18.0 : un seul potard dose la vie ; les quatre suivants pilotaient l'ancienne vie.
        {"Vie", "life_engine"},
        {"Fin A", "oa_fine"},
        {"Depart A", "oa_start"},
        {"Depart B", "ob_start"},
        {"Env>haut.", "pm_amount"},
        {"Fin B", "ob_fine"},
        {"Voix", "polyphony"},
        {"Sortie", "output"},
    };
    static const Edition e{"MODULAR OSC", list, int(std::size(list)), false, 8};
    return e;
}

} // namespace mplus

#ifdef ANKS_MPLUS
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
#ifdef ANKS_OSC
    auto* osc = new mplus::Processor(mplus::oscillators());
    osc->giveOwnLife();
    return osc;
#else
    return new mplus::Processor;
#endif
}
#endif
