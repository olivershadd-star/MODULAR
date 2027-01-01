// Brique MODULAR en effet separe : voir BrickProcessor.h.
#include "BrickProcessor.h"
#include "RackSchema.h"

namespace brick {

static const anks::RackField* fieldOf(const char* id) {
    for (const auto& field : anks::rackFields)
        if (juce::String(field.id) == id)
            return &field;
    return nullptr;
}

static juce::String noteName(int note) {
    static const char* names[] = {"Do",  "Do#", "Re",   "Re#", "Mi",  "Fa",
                                  "Fa#", "Sol", "Sol#", "La",  "La#", "Si"};
    return juce::String(names[note % 12]) + " " + juce::String(note / 12 - 2);
}

juce::String describe(Unit unit, float v) {
    switch (unit) {
        case Unit::Percent:
            return juce::String(juce::roundToInt(v * 100)) + " %";
        case Unit::Hertz:
            return v >= 1000 ? juce::String(v / 1000, 2) + " kHz" : juce::String(v, v < 20 ? 2 : 0) + " Hz";
        case Unit::Decibel:
            return juce::String(v, 1) + " dB";
        case Unit::Seconds:
            return v < 1 ? juce::String(juce::roundToInt(v * 1000)) + " ms" : juce::String(v, 2) + " s";
        case Unit::Cents:
            return juce::String(juce::roundToInt(v)) + " ct";
        case Unit::Semitones:
            return juce::String(v, 1) + " dt";
        case Unit::Note:
            return noteName(juce::roundToInt(v));
        case Unit::Plain:
        case Unit::List:
            break;
    }
    return juce::String(v, 2);
}

Processor::Processor(int moduleType)
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      type(moduleType), sheet(sheetOf(moduleType)) {
    for (const auto& knob : sheet.knobs)
        addKnob(knob);
}

void Processor::addKnob(const Knob& knob) {
    const juce::ParameterID id{knob.id, 1};
    std::unique_ptr<juce::RangedAudioParameter> made;
    if (knob.unit == Unit::Note) {
        auto words = juce::AudioParameterIntAttributes().withStringFromValueFunction(
            [](int v, int) { return noteName(v); });
        made = std::make_unique<juce::AudioParameterInt>(id, knob.name, lowestNote, highestNote, startNote,
                                                         words);
    } else {
        const auto* field = fieldOf(knob.id);
        jassert(field != nullptr);
        float start = field->initial;
        for (const auto& own : sheet.starts)
            if (juce::String(own.id) == knob.id)
                start = own.value;
        if (knob.unit == Unit::List) {
            const auto words = juce::StringArray::fromTokens(knob.list, "|", "");
            made =
                std::make_unique<juce::AudioParameterChoice>(id, knob.name, words, juce::roundToInt(start));
        } else {
            const auto unit = knob.unit;
            auto words = juce::AudioParameterFloatAttributes().withStringFromValueFunction(
                [unit](float v, int) { return describe(unit, v); });
            juce::NormalisableRange<float> range(field->min, field->max, field->step, field->skew);
            made = std::make_unique<juce::AudioParameterFloat>(id, knob.name, range, start, words);
        }
    }
    knobs.push_back({made.get(), knob});
    addParameter(made.release());
}

bool Processor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto stereo = juce::AudioChannelSet::stereo();
    return layouts.getMainInputChannelSet() == stereo && layouts.getMainOutputChannelSet() == stereo;
}

void Processor::prepareToPlay(double newRate, int) {
    rate = newRate;
    dsp = std::make_unique<anks::StereoRackModule>();
    dsp->prepare(rate);
    dsp->setGate(true);
    first = true;
    asleep = false;
    silent = 0;
}

anks::RackParameters Processor::read(double& hz) const {
    anks::RackParameters p;
    p.type = type;
    p.on = true;
    for (const auto& live : knobs) {
        const float value = live.parameter->convertFrom0to1(live.parameter->getValue());
        if (live.knob.unit == Unit::Note)
            hz = juce::MidiMessage::getMidiNoteInHertz(juce::roundToInt(value));
        else
            live.knob.apply(p, value);
    }
    return p;
}

void Processor::configure() {
    double hz = 110, tempo = 120, quarters = 0;
    bool playing = true;
    if (auto* head = getPlayHead())
        if (const auto at = head->getPosition()) {
            tempo = at->getBpm().orFallback(120.);
            quarters = at->getPpqPosition().orFallback(0.);
            playing = at->getIsPlaying();
        }
    const auto p = read(hz);
    dsp->configure(p, hz, tempo, quarters, first, playing);
    first = false;
}

bool Processor::quiet(const juce::AudioBuffer<float>& audio) const {
    for (int channel = 0; channel < audio.getNumChannels(); ++channel)
        if (audio.getMagnitude(channel, 0, audio.getNumSamples()) > 1e-6f)
            return false;
    return true;
}

// Apres 3 secondes de silence complet (entree et sortie), la brique dort et ne coute presque plus rien. La
// memoire du granulaire fait 1,25 seconde au plus : rien ne peut encore en sortir.
void Processor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer&) {
    const juce::ScopedNoDenormals noDenormals;
    if (dsp == nullptr || audio.getNumChannels() < 2)
        return;
    const bool silentInput = quiet(audio);
    if (asleep && silentInput) {
        audio.clear();
        return;
    }
    asleep = false;
    configure();
    auto* left = audio.getWritePointer(0);
    auto* right = audio.getWritePointer(1);
    for (int i = 0; i < audio.getNumSamples(); ++i) {
        const auto y = dsp->next({left[i], right[i]});
        left[i] = float(y.left);
        right[i] = float(y.right);
    }
    silent = silentInput && quiet(audio) ? silent + audio.getNumSamples() : 0;
    asleep = silent > int(rate * 3);
}

void Processor::getStateInformation(juce::MemoryBlock& data) {
    juce::XmlElement xml("BRIQUE");
    for (const auto& live : knobs)
        xml.setAttribute(live.knob.id, double(live.parameter->convertFrom0to1(live.parameter->getValue())));
    copyXmlToBinary(xml, data);
}

void Processor::setStateInformation(const void* data, int size) {
    const auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || !xml->hasTagName("BRIQUE"))
        return;
    for (const auto& live : knobs)
        if (xml->hasAttribute(live.knob.id))
            live.parameter->setValueNotifyingHost(
                live.parameter->convertTo0to1(float(xml->getDoubleAttribute(live.knob.id))));
}

} // namespace brick

#ifdef ANKS_BRICK
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new brick::Processor(anks::Module::ANKS_BRICK);
}
#endif
