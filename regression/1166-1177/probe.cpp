#include "PluginProcessor.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <new>
#include <stdexcept>
#include <vector>

thread_local bool countAllocations = false;
thread_local size_t allocationCount = 0;
void* operator new(size_t n) {
    if (countAllocations)
        ++allocationCount;
    if (auto* p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void* operator new[](size_t n) { return ::operator new(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }
void operator delete[](void* p, size_t) noexcept { std::free(p); }

const juce::StringArray names{"wav", "oscillator", "resonator", "granular", "fm_granular",
    "semi_saturation", "macro_lfo", "simple", "kinetakt", "loops3", "song", "bounce", "loops6_hot"};
void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
void set(ModularProcessor& p, const juce::String& id, float value) {
    auto* parameter = p.state.getParameter(id);
    require(parameter != nullptr, ("Missing parameter " + id).toRawUTF8());
    const auto range = parameter->getNormalisableRange();
    require(value >= range.start && value <= range.end, ("Out of range " + id).toRawUTF8());
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}
juce::MemoryBlock wave() {
    juce::MemoryOutputStream out;
    constexpr int frames = 24000;
    out.write("RIFF", 4);
    out.writeInt(36 + frames * 4);
    out.write("WAVEfmt ", 8);
    out.writeInt(16);
    out.writeShort(1);
    out.writeShort(2);
    out.writeInt(48000);
    out.writeInt(192000);
    out.writeShort(4);
    out.writeShort(16);
    out.write("data", 4);
    out.writeInt(frames * 4);
    for (int i = 0; i < frames; ++i) {
        const auto phase = 2 * anks::pi * i / 48000;
        out.writeShort(short(15000 * std::sin(220 * phase) * std::exp(-i / 16000.)));
        out.writeShort(short(11000 * std::sin(330 * phase + .2) * std::exp(-i / 17000.)));
    }
    return {out.getData(), out.getDataSize()};
}
void sequence(ModularProcessor& p, bool kinetakt) {
    auto pattern = p.sequencePattern();
    for (auto& step : pattern.steps)
        step.on = false;
    pattern.steps[0] = {true, 0, 100};
    pattern.steps[3] = {true, 2, 67};
    pattern.steps[7] = {true, -3, 92};
    pattern.steps[10] = {true, 0, 71};
    p.setSequencePattern(pattern);
    if (kinetakt)
        p.enableKinetakt();
    set(p, "line_play", 1);
}
void modules(ModularProcessor& p, int scenario) {
    if (scenario < 2 || scenario > 6)
        return;
    set(p, "rack_on", 1);
    const int first = scenario == 2 ? anks::Module::Resonator
        : scenario == 3 ? anks::Module::Granular : scenario == 4 ? anks::Module::Fm
        : scenario == 5 ? anks::Module::SemiModular : anks::Module::Filter;
    p.setModuleType(0, first);
    set(p, "m1_mix", .75f);
    if (scenario == 4) {
        p.setModuleType(1, anks::Module::Granular);
        set(p, "m2_density", 11);
        set(p, "m2_mix", .35f);
    }
    if (scenario == 5)
        p.setModuleType(1, anks::Module::Saturation);
    if (scenario != 6)
        return;
    anks::performance::Macro m;
    m.module = 0;
    m.mode = 1;
    m.hz = .7;
    m.sync = false;
    m.low = .2;
    m.high = .7;
    for (int i = 0; i < int(anks::rackFields.size()); ++i)
        if (juce::String(anks::rackFields[size_t(i)].id) == "cutoff")
            m.field = i;
    p.setMacro(0, m);
    set(p, "macro1", .8f);
}
void configure(ModularProcessor& p, int scenario) {
    require(p.loadSampleBytes(wave(), "regression-test.wav").isEmpty(), "WAV import failed");
    p.chooseWaveSource();
    set(p, "root", 60);
    set(p, "loop", 1);
    set(p, "output", -18);
    set(p, "polyphony", 8);
    set(p, "rack_on", 0);
    set(p, "line_bpm", 120);
    if (scenario == 1) {
        p.chooseOscillatorSource();
        set(p, "oa_type", 1);
    }
    modules(p, scenario);
    if (scenario >= 7 && scenario <= 11)
        sequence(p, scenario == 8 || scenario == 10);
    if (scenario == 9 || scenario == 12) {
        set(p, "source_none", 1);
        set(p, "source_mode", -1);
        for (int i = 0; i < (scenario == 9 ? 3 : 6); ++i) {
            require(p.loadLoopBytes(i, wave(), "regression-loop.wav").isEmpty(), "Loop import failed");
            p.setLoopBeats(i, 1);
        }
        set(p, "line_play", 1);
        if (scenario == 12)
            set(p, "loop_level", 0);
    }
    if (scenario == 10) {
        auto& project = p.sequenceEditor().modularProject();
        project.songLength = 2;
        project.song[0] = {0, 1};
        project.song[1] = {1, 1};
        project.patterns[1] = project.patterns[0];
        project.patterns[0].masterLength = 16;
        project.patterns[1].masterLength = 16;
        project.patterns[1].tracks[15].steps[0].note = 65;
        project.songPlaying = true;
        p.sequenceEditor().modularPublish();
    }
}
struct MidiEvent {
    int frame;
    juce::MidiMessage message;
};
std::vector<MidiEvent> events(int rate, int scenario) {
    std::vector<MidiEvent> result;
    if (scenario >= 7)
        return result;
    for (int n = 0; n < 8; ++n) {
        result.push_back({n * 17, juce::MidiMessage::noteOn(1, 48 + n * 2, .18f)});
        result.push_back({rate, juce::MidiMessage::noteOff(1, 48 + n * 2)});
    }
    result.push_back({rate / 3 + 7, juce::MidiMessage::pitchWheel(1, 9000)});
    result.push_back({rate / 2 + 3, juce::MidiMessage::pitchWheel(1, 8192)});
    result.push_back({rate / 2, juce::MidiMessage::controllerEvent(1, 64, 127)});
    result.push_back({rate + rate / 4, juce::MidiMessage::controllerEvent(1, 64, 0)});
    std::stable_sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
        return a.frame < b.frame;
    });
    return result;
}
juce::var parameters(ModularProcessor& p) {
    juce::Array<juce::var> rows;
    int index = 0;
    for (auto* parameter : p.getParameters()) {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter);
        require(ranged != nullptr, "Non-ranged parameter");
        auto* row = new juce::DynamicObject;
        const auto range = ranged->getNormalisableRange();
        row->setProperty("id", ranged->paramID);
        row->setProperty("index", index++);
        row->setProperty("min", range.start);
        row->setProperty("max", range.end);
        row->setProperty("step", range.interval);
        row->setProperty("skew", range.skew);
        row->setProperty("default", ranged->convertFrom0to1(ranged->getDefaultValue()));
        row->setProperty("value", p.state.getRawParameterValue(ranged->paramID)->load());
        rows.add(juce::var(row));
    }
    return rows;
}
juce::var metrics(std::vector<double>& times, double sum, double peak, size_t allocations, int frames) {
    std::sort(times.begin(), times.end());
    auto* row = new juce::DynamicObject;
    row->setProperty("frames", frames);
    row->setProperty("peak", peak);
    row->setProperty("rms", std::sqrt(sum / (2 * frames)));
    row->setProperty("allocations", juce::int64(allocations));
    row->setProperty("median_us", times[times.size() / 2]);
    row->setProperty("p99_us", times[size_t(times.size() * .99)]);
    return juce::var(row);
}
juce::var capture(ModularProcessor& p, int scenario, int rate, int block, const juce::File& destination) {
    const int frames = scenario == 10 || scenario == 11 ? rate * 9 / 2 : rate * 9 / 4;
    auto stream = destination.createOutputStream();
    require(stream != nullptr, "Cannot write audio");
    const auto notes = events(rate, scenario);
    std::vector<double> times;
    double sum = 0, peak = 0;
    size_t allocations = 0;
    for (int at = 0; at < frames; at += block) {
        const int count = std::min(block, frames - at);
        juce::AudioBuffer<float> audio(2, count);
        juce::MidiBuffer midi;
        for (const auto& event : notes)
            if (event.frame >= at && event.frame < at + count)
                midi.addEvent(event.message, event.frame - at);
        allocationCount = 0;
        const auto started = std::chrono::steady_clock::now();
        countAllocations = true;
        p.processBlock(audio, midi);
        countAllocations = false;
        times.push_back(std::chrono::duration<double, std::micro>(
            std::chrono::steady_clock::now() - started).count());
        allocations += allocationCount;
        for (int i = 0; i < count; ++i)
            for (int ch = 0; ch < 2; ++ch) {
                const auto y = audio.getSample(ch, i);
                require(std::isfinite(y), "Non-finite audio");
                sum += double(y) * y;
                peak = std::max(peak, double(std::abs(y)));
                stream->writeFloat(y);
            }
    }
    return metrics(times, sum, peak, allocations, frames);
}
void runCase(const juce::File& input, const juce::File& output, int scenario, int rate, int block,
             juce::Array<juce::var>& rows) {
    const auto key = names[scenario] + "_" + juce::String(rate) + "_" + juce::String(block);
    auto p = std::make_unique<ModularProcessor>();
    if (input == juce::File{})
        configure(*p, scenario);
    else
        require(p->loadPreset(input.getChildFile(key + ".anksres")), "Project reload failed");
    require(p->savePreset(output.getChildFile(key + ".anksres")), "Project save failed");
    output.getChildFile(key + "-params.json").replaceWithText(juce::JSON::toString(parameters(*p)));
    p->prepareToPlay(rate, block);
    if (scenario == 11)
        require(p->startBounce(1).isEmpty(), "Bounce arm failed");
    auto row = capture(*p, scenario, rate, block, output.getChildFile(key + ".f32"));
    row.getDynamicObject()->setProperty("key", key);
    row.getDynamicObject()->setProperty("scenario", names[scenario]);
    if (scenario == 11) {
        p->serviceBounce();
        row.getDynamicObject()->setProperty("bounce_busy", p->bounceBusy());
        p->savePreset(output.getChildFile(key + "-bounced.anksres"));
    }
    rows.add(row);
    std::cout << key << " peak=" << row["peak"].toString() << std::endl;
}
int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    try {
        require(argc == 3 || argc == 4, "Usage: probe generate OUTPUT or replay INPUT OUTPUT");
        const juce::File input = argc == 4 ? juce::File(argv[2]) : juce::File{};
        const juce::File output(argv[argc - 1]);
        output.createDirectory();
        const auto folder = output.getChildFile("user-library").getFullPathName();
#ifdef _WIN32
        _putenv_s("ANKS_MODULAR_FOLDER", folder.toRawUTF8());
#else
        setenv("ANKS_MODULAR_FOLDER", folder.toRawUTF8(), 1);
#endif
        auto defaults = std::make_unique<ModularProcessor>();
        output.getChildFile("parameters.json").replaceWithText(juce::JSON::toString(parameters(*defaults)));
        defaults.reset();
        juce::Array<juce::var> rows;
        for (int scenario = 0; scenario < names.size(); ++scenario)
            for (int rate : {44100, 48000})
                for (int block : {64, 128, 256}) {
                    if (rate == 44100 && block != 128)
                        continue;
                    runCase(input, output, scenario, rate, block, rows);
                }
        output.getChildFile("results.json").replaceWithText(juce::JSON::toString(rows));
        return 0;
    } catch (const std::exception& e) {
        countAllocations = false;
        std::cerr << "FAIL: " << e.what() << std::endl;
        return 1;
    }
}
