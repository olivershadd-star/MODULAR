// MODULAR M+ : voir MPlusProcessor.h.
#include "MPlusProcessor.h"

namespace mplus {

Processor::Processor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)) {
    setupDna();
    addKnobs();
}

// L'ADN : oscillateurs (Analogique) -> Double corps (A) -> Granulaire (B), rack actif, 6 voix, sequenceur
// arrete.
void Processor::setupDna() {
    inner.chooseOscillatorSource();
    inner.setModuleType(0, Module::Resonator);
    inner.setModuleType(1, Module::Granular);
    auto put = [&](const char* id, float value) {
        if (auto* p = inner.state.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(value));
    };
    put("rack_on", 1);
    put("polyphony", 6);
    put("seq_on", 0);
    put("line_play", 0);
}

void Processor::addKnobs() {
    for (int i = 0; i < linkCount; ++i) {
        const auto& link = links()[size_t(i)];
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
    const auto& l = links()[size_t(link)];
    if (l.slot < 0)
        return inner.state.getParameter(l.id);
    const int type = typeOf(l.slot);
    if (type <= 0 || type >= anks::oscTypeCount)
        return nullptr;
    return inner.state.getParameter(ModularProcessor::oscKnobId(l.slot, anks::OscType(type), l.knob));
}

juce::String Processor::describe(int link, float value) const {
    auto* t = target(link);
    if (t == nullptr)
        return "-";
    const auto& l = links()[size_t(link)];
    if (juce::String(l.id) == "zcr_source")
        return value > .5f ? "ZCR" : "Oscillateurs";
    auto text = (t->getText(value, 8) + " " + t->getLabel()).trim();
    if (l.slot < 0)
        return text;
    const auto* knobs = anks::oscKnobs(anks::OscType(typeOf(l.slot)));
    return knobs != nullptr ? juce::String((*knobs)[size_t(l.knob)].label) + " " + text : text;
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
        for (int i = 0; i < linkCount; ++i)
            if (links()[size_t(i)].slot == slot)
                pull(i);
    }
}

// Chaque potard tourne par la Maschine recopie sa valeur sur son reglage MODULAR.
void Processor::forward() {
    for (int i = 0; i < linkCount; ++i) {
        const float v = knobs[size_t(i)]->getValue();
        if (v == sent[size_t(i)])
            continue;
        sent[size_t(i)] = v;
        if (auto* t = target(i); t != nullptr && t->getValue() != v)
            t->setValueNotifyingHost(v);
    }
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
    follow(true);
    for (int i = 0; i < linkCount; ++i)
        if (links()[size_t(i)].slot < 0)
            pull(i);
}

} // namespace mplus

#ifdef ANKS_MPLUS
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new mplus::Processor;
}
#endif
