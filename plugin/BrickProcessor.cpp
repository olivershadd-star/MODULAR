// MODULAR BRIQUE, la multibrique : voir BrickProcessor.h.
#include "BrickProcessor.h"

namespace brick {
namespace {

struct Scale {
    juce::NormalisableRange<float> range;
    float start;
};

Scale scaleOf(const char* id) {
    if (juce::String(id) == "note")
        return {{float(lowestNote), float(highestNote), 1}, float(startNote)};
    const auto* field = fieldOf(id);
    jassert(field != nullptr);
    return {{field->min, field->max, field->step, field->skew}, field->initial};
}

// Les plages de chaque reglage, cherchees une fois : rien a chercher pendant le calcul du son.
const std::vector<std::vector<Scale>>& scales() {
    static const auto all = [] {
        std::vector<std::vector<Scale>> made;
        for (const auto& sheet : sheets()) {
            made.emplace_back();
            for (const auto& field : sheet.fields)
                made.back().push_back(scaleOf(field.id));
        }
        return made;
    }();
    return all;
}
const juce::NormalisableRange<float>& rangeAt(int index, int place) {
    return scales()[size_t(index)][size_t(place)].range;
}

// La valeur entendue est celle qui s'affiche.
float snapped(const juce::NormalisableRange<float>& range, float v) {
    return range.snapToLegalValue(range.convertFrom0to1(v));
}

float startOf(const Sheet& sheet, const char* id) {
    for (const auto& own : sheet.starts)
        if (juce::String(own.id) == id)
            return own.value;
    return scaleOf(id).start;
}

juce::String noteName(int note) {
    static const char* names[] = {"Do",  "Do#", "Re",   "Re#", "Mi",  "Fa",
                                  "Fa#", "Sol", "Sol#", "La",  "La#", "Si"};
    return juce::String(names[note % 12]) + juce::String(note / 12 - 2);
}

const Field* fieldAt(int index, int place) {
    const auto& fields = sheets()[size_t(index)].fields;
    return place < int(fields.size()) ? &fields[size_t(place)] : nullptr;
}

const char* const lineIds[Processor::generic] = {"r01", "r02", "r03", "r04", "r05", "r06", "r07", "r08",
                                                 "r09", "r10", "r11", "r12", "r13", "r14", "r15", "r16",
                                                 "r17", "r18", "r19", "r20", "r21", "r22", "r23", "r24"};
const char* const lineNames[Processor::generic] = {
    "Reglage 1",  "Reglage 2",  "Reglage 3",  "Reglage 4",  "Reglage 5",  "Reglage 6",
    "Reglage 7",  "Reglage 8",  "Reglage 9",  "Reglage 10", "Reglage 11", "Reglage 12",
    "Reglage 13", "Reglage 14", "Reglage 15", "Reglage 16", "Reglage 17", "Reglage 18",
    "Reglage 19", "Reglage 20", "Reglage 21", "Reglage 22", "Reglage 23", "Reglage 24"};
} // namespace

juce::String describe(const Field& field, float v) {
    switch (field.unit) {
        case Unit::Percent:
            return juce::String(juce::roundToInt(v * 100)) + "%";
        case Unit::Hertz:
            return std::abs(v) >= 1000 ? juce::String(v / 1000, 1) + "k"
                                       : juce::String(v, std::abs(v) < 20 ? 2 : 0) + "Hz";
        case Unit::Decibel:
            return juce::String(v, 1) + "dB";
        case Unit::Seconds:
            return v < 1 ? juce::String(juce::roundToInt(v * 1000)) + "ms" : juce::String(v, 2) + "s";
        case Unit::Cents:
            return juce::String(juce::roundToInt(v)) + "ct";
        case Unit::Semitones:
            return juce::String(v, 1) + "dt";
        case Unit::Note:
            return noteName(juce::roundToInt(v));
        case Unit::List:
            return juce::StringArray::fromTokens(field.list, "|", "")[juce::roundToInt(v)];
        case Unit::Plain:
            break;
    }
    return juce::String(v, std::abs(v) < 10 ? 2 : 1);
}

void Trigger::prepare(double rate) {
    fast = slow = 0;
    up = 1 - std::exp(-1 / (rate * .001));
    down = 1 - std::exp(-1 / (rate * .030));
    drift = 1 - std::exp(-1 / (rate * .120));
    guard = int(rate * .05);
    wait = 0;
    open = false;
}

bool Trigger::next(double level) {
    fast += (level > fast ? up : down) * (level - fast);
    const bool attack = wait <= 0 && fast > .004 && fast > slow * 1.8;
    slow += drift * (fast - slow);
    wait = attack ? guard : std::max(0, wait - 1);
    if (attack)
        open = true;
    else if (fast < .001)
        open = false;
    return attack;
}

Processor::Processor() : board::Processor(true, "MODULAR BRIQUE"), memory(sheets().size()) {
    scales();
    resetMemory();
    addKnobs();
}

void Processor::resetMemory() {
    for (size_t i = 0; i < memory.size(); ++i) {
        const auto& sheet = sheets()[i];
        jassert(int(sheet.fields.size()) <= generic);
        for (auto& each : memory[i].value)
            each = 0;
        for (size_t k = 0; k < sheet.fields.size(); ++k)
            memory[i].value[k] = startOf(sheet, sheet.fields[k].id);
        memory[i].value[size_t(mixPlace)] = startOf(sheet, "mix");
        memory[i].value[size_t(levelPlace)] = startOf(sheet, "level");
    }
}

board::Line Processor::genericLine(int place) {
    return {lineIds[place],
            lineNames[place],
            0,
            [this, place] {
                const int index = current();
                return fieldAt(index, place)
                           ? rangeAt(index, place)
                                 .convertTo0to1(memory[size_t(index)].value[size_t(place)].load())
                           : 0.f;
            },
            [this, place](float v) {
                const int index = current();
                if (fieldAt(index, place))
                    memory[size_t(index)].value[size_t(place)] = snapped(rangeAt(index, place), v);
            },
            [this, place](float v) {
                const int index = current();
                const auto* field = fieldAt(index, place);
                if (field == nullptr)
                    return juce::String("-");
                const auto& range = rangeAt(index, place);
                return juce::String(field->name) + " " +
                       describe(*field, range.snapToLegalValue(range.convertFrom0to1(v)));
            }};
}

board::Line Processor::commonLine(int place) {
    const bool isMix = place == mixPlace;
    const char* id = isMix ? "mix" : "level";
    const auto range = scaleOf(id).range;
    return {
        id,
        isMix ? "Melange" : "Sortie",
        0,
        [this, place, range] {
            return range.convertTo0to1(memory[size_t(current())].value[size_t(place)].load());
        },
        [this, place, range](float v) { memory[size_t(current())].value[size_t(place)] = snapped(range, v); },
        [range, isMix](float v) {
            const Field shown{"", "", isMix ? Unit::Percent : Unit::Decibel, nullptr};
            return describe(shown, range.convertFrom0to1(v));
        }};
}

// Page 1 : Brique, cinq reglages, Melange, Sortie. Les autres reglages suivent sur les pages d'apres.
void Processor::addKnobs() {
    const int count = int(sheets().size());
    add({"brique", "Brique", count, [this, count] { return board::place(current(), count); },
         [this, count](float v) { choose(board::choice(v, count)); },
         [count](float v) {
             return juce::String(sheets()[size_t(board::choice(v, count))].name);
         }});
    for (int place = 0; place < 5; ++place)
        add(genericLine(place));
    add(commonLine(mixPlace));
    add(commonLine(levelPlace));
    for (int place = 5; place < generic; ++place)
        add(genericLine(place));
}

void Processor::prepareToPlay(double newRate, int) {
    rate = newRate;
    dsp = std::make_unique<anks::StereoRackModule>();
    dsp->prepare(rate);
    trigger.prepare(rate);
    playing = -1;
    leaving = false;
    asleep = false;
    silent = 0;
}

anks::RackParameters Processor::read(int index, double& hz) const {
    anks::RackParameters p;
    const auto& sheet = sheets()[size_t(index)];
    const auto& values = memory[size_t(index)].value;
    p.type = sheet.type;
    p.on = true;
    p.modernDsp = true;
    p.grainMode = 1;
    p.mix = values[size_t(mixPlace)];
    p.level = values[size_t(levelPlace)];
    for (size_t k = 0; k < sheet.fields.size(); ++k) {
        const auto& field = sheet.fields[k];
        field.apply(p, values[k]);
        if (field.unit == Unit::Note)
            hz = juce::MidiMessage::getMidiNoteInHertz(juce::roundToInt(values[k].load()));
    }
    return p;
}

void Processor::configure(int index) {
    const bool first = index != playing;
    double hz = 110;
    const auto p = read(index, hz);
    if (first)
        dsp->reset();
    waits = p.type == anks::Module::LowPassGate || p.type == anks::Module::SemiModular;
    dsp->setGate(!waits || trigger.held());
    const auto now = clock();
    dsp->configure(p, hz, now.tempo, now.quarters, first, now.playing);
    playing = index;
    if (!first)
        return;
    // Certaines briques sortent le son avec un petit retard : on attend qu'il arrive, puis on monte.
    int delay = std::max(anks::nativeLatency(p), anks::surgeLatency(p.type));
    if (p.type == anks::Module::Tape)
        delay = int(rate * anks::TapeDsp::centerSeconds * 1.5);
    hush = delay;
    gain = 0;
}

// step : variation du volume par echantillon (descente avant un changement de brique, montee apres).
void Processor::render(juce::AudioBuffer<float>& audio, float step) {
    auto* left = audio.getWritePointer(0);
    auto* right = audio.getWritePointer(1);
    for (int i = 0; i < audio.getNumSamples(); ++i) {
        if (waits) {
            const bool attack = trigger.next(std::max(std::abs(left[i]), std::abs(right[i])));
            dsp->setGate(trigger.held() && !attack);
        }
        const auto y = dsp->next({left[i], right[i]});
        if (hush > 0)
            --hush;
        else
            gain = juce::jlimit(0.f, 1.f, gain + step);
        left[i] = float(y.left) * gain;
        right[i] = float(y.right) * gain;
    }
}

bool Processor::quiet(const juce::AudioBuffer<float>& audio) const {
    return audio.getMagnitude(0, 0, audio.getNumSamples()) < 1e-6f &&
           audio.getMagnitude(1, 0, audio.getNumSamples()) < 1e-6f;
}

// Changer de brique : l'ancienne descend pendant un bloc, la nouvelle monte au bloc suivant. Apres 3 secondes
// de silence complet, la brique dort et ne coute presque plus rien (le plus long echo fait 2,6 secondes).
void Processor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer&) {
    const juce::ScopedNoDenormals noDenormals;
    sync();
    const int count = audio.getNumSamples();
    if (dsp == nullptr || audio.getNumChannels() < 2 || count == 0)
        return;
    const int wanted = current();
    const bool silentInput = quiet(audio);
    if (asleep && silentInput && wanted == playing) {
        audio.clear();
        return;
    }
    asleep = false;
    const float rise = float(1 / (rate * .006));
    if (wanted != playing && playing >= 0 && !leaving) {
        configure(playing);
        render(audio, -1.f / float(count));
        leaving = true;
        return;
    }
    leaving = false;
    configure(wanted);
    render(audio, rise);
    silent = silentInput && quiet(audio) ? silent + count : 0;
    asleep = silent > int(rate * 3);
}

void Processor::getStateInformation(juce::MemoryBlock& data) {
    juce::XmlElement xml("MODULARBRIQUE");
    xml.setAttribute("type", sheets()[size_t(current())].type);
    for (size_t i = 0; i < memory.size(); ++i) {
        const auto& sheet = sheets()[i];
        auto* child = xml.createNewChildElement("BRIQUE");
        child->setAttribute("type", sheet.type);
        for (size_t k = 0; k < sheet.fields.size(); ++k)
            child->setAttribute(sheet.fields[k].id, double(memory[i].value[k].load()));
        child->setAttribute("mix", double(memory[i].value[size_t(mixPlace)].load()));
        child->setAttribute("level", double(memory[i].value[size_t(levelPlace)].load()));
    }
    copyXmlToBinary(xml, data);
}

void Processor::setStateInformation(const void* data, int size) {
    const auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || !xml->hasTagName("MODULARBRIQUE"))
        return;
    const auto load = [](const juce::XmlElement& from, const char* id, std::atomic<float>& to) {
        if (from.hasAttribute(id))
            to = scaleOf(id).range.snapToLegalValue(float(from.getDoubleAttribute(id)));
    };
    for (size_t i = 0; i < memory.size(); ++i) {
        const auto& sheet = sheets()[i];
        for (const auto* child : xml->getChildIterator()) {
            if (child->getIntAttribute("type", -1) != sheet.type)
                continue;
            for (size_t k = 0; k < sheet.fields.size(); ++k)
                load(*child, sheet.fields[k].id, memory[i].value[k]);
            load(*child, "mix", memory[i].value[size_t(mixPlace)]);
            load(*child, "level", memory[i].value[size_t(levelPlace)]);
        }
        if (sheet.type == xml->getIntAttribute("type", -1))
            choose(int(i));
    }
    reload();
}

} // namespace brick

#ifdef ANKS_BRICK
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new brick::Processor;
}
#endif
