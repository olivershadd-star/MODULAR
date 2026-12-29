#pragma once
#include <chrono>
#include <fstream>
#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#else
#include <unistd.h>
#endif
namespace modular_live_bench {
inline double residentMiB() {
#if JUCE_WINDOWS
    PROCESS_MEMORY_COUNTERS counters{};
    if (K32GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)))
        return counters.WorkingSetSize / (1024. * 1024.);
#else
    std::ifstream stat("/proc/self/statm");
    size_t total = 0, resident = 0;
    if (stat >> total >> resident)
        return resident * double(sysconf(_SC_PAGESIZE)) / (1024. * 1024.);
#endif
    return -1;
}
inline void measure(ModularProcessor& p, const char* scenario) {
    juce::AudioBuffer<float> audio(2, 128);
    juce::MidiBuffer midi;
    for (int n = 0; n < 200; ++n)
        p.processBlock(audio, midi);
    std::array<double, 512> times{};
    int overruns = 0;
    for (auto& time : times) {
        const auto start = std::chrono::steady_clock::now();
        p.processBlock(audio, midi);
        const auto end = std::chrono::steady_clock::now();
        time = std::chrono::duration<double>(end - start).count() * 48000 / 128 * 100;
        overruns += time > 100;
    }
    std::sort(times.begin(), times.end());
    std::cout << scenario << ",48000,128,8,3," << times[256] << ',' << times[486] << ','
              << times[506] << ',' << times.back() << ',' << overruns << ',' << residentMiB() << '\n';
}
inline void configure(ModularProcessor& p) {
    p.chooseOscillatorSource();
    p.setModuleType(0, anks::Module::Granular);
    p.setModuleType(1, anks::Module::Resonator);
    set(p, "rack_on", 1);
    for (int i = 2; i < ModularProcessor::slotCount; ++i)
        p.setModuleType(i, anks::Module::Empty);
}
inline void notes(ModularProcessor& p, int channel) {
    juce::AudioBuffer<float> audio(2, 128);
    juce::MidiBuffer midi;
    for (int note : {48, 55, 60})
        midi.addEvent(juce::MidiMessage::noteOn(channel, note, .15f), 0);
    p.processBlock(audio, midi);
}
inline int run() {
    juce::ScopedJuceInitialiser_GUI gui;
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    configure(*p);
    notes(*p, 1);
    std::cout << "scenario,rate,block,polyphony_per_rack,held_notes_per_live_rack,p50_percent,"
                 "p95_percent,p99_percent,max_percent,overruns_512_blocks,resident_MiB\n";
    measure(*p, "A_B_not_created");
    p->enableLiveB(true);
    auto& b = p->liveRackB();
    configure(b);
    notes(*p, 2);
    measure(*p, "A_plus_B");
    set(b, "synth_mute", 1);
    measure(*p, "A_B_voice_engine_asleep");
    return 0;
}
} // namespace modular_live_bench
