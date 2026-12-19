#pragma once
#include "FactoryBank.h"
void checkFactorySettings(ModularProcessor& p) {
    for (const auto& patch : anks::factory::bank())
        for (const auto& setting : patch.values) {
            auto* parameter = p.state.getParameter(juce::String(setting.id));
            check(parameter != nullptr, "factory parameter does not exist");
            const auto range = parameter->getNormalisableRange();
            check(setting.value >= range.start && setting.value <= range.end,
                  "factory parameter outside legal range");
        }
}
void prepareFactoryAccompaniment(ModularProcessor& p) {
    check(loadTestSample(p).isEmpty(), "factory accompaniment fixture");
    juce::MemoryBlock state;
    p.getStateInformation(state);
    auto xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
    juce::MemoryBlock audio;
    check(audio.fromBase64Encoding(xml->getStringAttribute("audioBase64")), "factory loop fixture decode");
    check(p.loadLoopBytes(0, std::move(audio), "atelier-accompaniment.wav").isEmpty(),
          "factory loop fixture load");
    p.setLoopBeats(0, 8);
}
void checkFactoryAccompaniment(ModularProcessor& p) {
    prepareFactoryAccompaniment(p);
    set(p, "loop1_level", -9);
    set(p, "loop1_pan", -.4f);
    set(p, "loop1_solo", 1);
    set(p, "loop1_play", 0);
    set(p, "mix_master_db", -3);
    set(p, "mix_synth_db", -2);
    set(p, "line_bpm", 137);
    set(p, "line_play", 1);
    auto pattern = p.sequencePattern();
    pattern.steps[3] = {true, 5, 93};
    p.setSequencePattern(pattern);
    const auto name = p.loopLabel(0);
    const auto beats = p.loopBeats(0);
    auto macro = p.macroInfo(0).settings;
    macro.cc = 74;
    macro.channel = 2;
    p.setMacro(0, macro);
    for (int i = 0; i < 30; ++i) {
        check(p.loadFactoryPreset(i), "factory load failed");
        check(p.loopLabel(0) == name && p.loopBeats(0) == beats, "preset replaced accompaniment");
        check(std::abs(get(p, "loop1_level") + 9) < .01 && get(p, "loop1_solo") == 1 &&
                  get(p, "loop1_play") == 0 && std::abs(get(p, "loop1_pan") + .4) < .002,
              "preset replaced track mix");
        check(get(p, "mix_master_db") == -3 && get(p, "mix_synth_db") == -2,
              "preset replaced console settings");
        check(get(p, "line_play") == 1 && get(p, "line_bpm") == 137 &&
                  p.sequencePattern().steps[3].transpose == 5,
              "preset replaced running sequence");
        check(p.macroInfo(0).settings.cc == 74 && p.macroInfo(0).settings.channel == 2,
              "preset replaced hardware binding");
        for (int m = 0; m < 8; ++m)
            check(p.macroInfo(m).settings.module >= 0, "missing atelier macro");
    }
}
void checkFactoryFiles(ModularProcessor& p) {
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getNonexistentChildFile("modular-atelier", "", false);
    check(p.exportFactoryBank(folder), "factory export failed");
    const auto files = folder.findChildFiles(juce::File::findFiles, false, "*.anksres");
    check(files.size() == 30, "factory export is incomplete");
    check(p.loadInstrumentPreset(files[0]) && get(p, "line_bpm") == 137,
          "instrument file load replaced accompaniment");
    const auto custom = folder.getChildFile("personal.anksres");
    check(p.saveInstrumentPreset(custom), "instrument save failed");
    juce::MemoryBlock data;
    check(custom.loadFileAsData(data), "instrument read failed");
    auto xml = juce::AudioProcessor::getXmlFromBinary(data.getData(), int(data.getSize()));
    auto tree = juce::ValueTree::fromXml(*xml);
    check(!tree.getChildWithName("PERFORMANCE").getChildWithName("LOOP").isValid(),
          "instrument embeds accompaniment audio");
    check(p.loadInstrumentPreset(custom), "personal instrument reload failed");
    folder.deleteRecursively();
}
void checkMixerUi(ModularProcessor& p) {
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    editor->setSize(1880, 960);
    auto* button = dynamic_cast<juce::Button*>(findAny(*editor, "show_mixer"));
    check(button && button->isEnabled(), "mixer action unavailable");
    button->onClick();
    auto* panel = findAny(*editor, "mixer_view");
    check(panel && panel->isVisible(), "mixer view did not open");
    for (int i = 0; i < 18; ++i)
        check(i == 16 ? !findAny(*panel, "mixer_strip_16")
                      : findAny(*panel, "mixer_strip_" + juce::String(i)) != nullptr,
              "mixer must expose 15 audio tracks, synth and master");
    button->onClick();
    check(!panel->isVisible(), "mixer view did not close");
    auto* presets = dynamic_cast<juce::Button*>(findAny(*editor, "preset_browser"));
    check(presets, "preset browser action missing");
    presets->onClick();
    auto* files = dynamic_cast<modular_screens::FilesCase*>(findAny(*editor, "files_case"));
    check(files && files->screen.currentPage() == 4 && files->screen.visibleRows().size() >= 33,
          "atelier browser does not expose bank");
}
void checkFactoryAudio(ModularProcessor& p) {
    for (int i = 1; i <= 16; ++i) {
        set(p, ("loop" + juce::String(i) + "_solo").toRawUTF8(), 0);
        set(p, ("loop" + juce::String(i) + "_mute").toRawUTF8(), 1);
    }
    set(p, "synth_mute", 0);
    set(p, "mix_synth_db", 0);
    set(p, "mix_synth_solo", 0);
    set(p, "mix_master_db", 0);
    set(p, "line_play", 0);
    p.prepareToPlay(48000, 256);
    juce::AudioBuffer<float> out(2, 256);
    for (int i = 0; i < 30; ++i) {
        check(p.loadFactoryPreset(i), "factory audio load failed");
        double energy = 0;
        for (int block = 0; block < 64; ++block) {
            juce::MidiBuffer midi;
            if (block == 0)
                midi.addEvent(juce::MidiMessage::noteOn(1, 60, .8f), 0);
            p.processBlock(out, midi);
            for (int sample = 0; sample < 256; ++sample) {
                const auto value = out.getSample(0, sample);
                check(std::isfinite(value), "non-finite factory plugin output");
                energy += value * value;
            }
        }
        check(energy > 1e-7, "factory plugin patch is silent");
    }
}
std::array<double, 2> mixerEnergy(ModularProcessor& p) {
    p.prepareToPlay(48000, 256);
    juce::AudioBuffer<float> out(2, 256);
    std::array<double, 2> energy{};
    for (int block = 0; block < 96; ++block) {
        juce::MidiBuffer midi;
        p.processBlock(out, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int frame = 0; frame < 256 && block >= 16; ++frame)
                energy[size_t(ch)] += out.getSample(ch, frame) * out.getSample(ch, frame);
    }
    return energy;
}
void checkMixerRouting(ModularProcessor& p) {
    set(p, "synth_mute", 1);
    set(p, "loop1_solo", 0);
    set(p, "loop1_mute", 0);
    set(p, "loop1_play", 1);
    set(p, "loop1_level", 0);
    set(p, "loop1_pan", 0);
    set(p, "mix_synth_solo", 0);
    set(p, "mix_master_db", 0);
    auto neutral = mixerEnergy(p);
    check(neutral[0] > .01, "mixer loop fixture silent");
    set(p, "mix_master_db", -6);
    auto attenuated = mixerEnergy(p);
    check(std::abs(attenuated[0] / neutral[0] - std::pow(10., -.6)) < .003,
          "master does not control loop audio");
    set(p, "loop1_pan", -1);
    auto left = mixerEnergy(p);
    check(left[0] > .01 && left[1] < left[0] * .012, "loop balance does not reach left");
    set(p, "mix_synth_solo", 1);
    auto isolated = mixerEnergy(p);
    check(isolated[0] + isolated[1] < 1e-10, "synth solo did not isolate synth");
}
void checkFactoryAndMixer(ModularProcessor& p, ModularProcessor& q) {
    checkFactorySettings(p);
    checkFactoryAccompaniment(p);
    checkFactoryFiles(p);
    juce::MemoryBlock state;
    p.getStateInformation(state);
    q.setStateInformation(state.getData(), int(state.getSize()));
    check(get(q, "mix_master_db") == -3 && std::abs(get(q, "loop1_pan") + .4) < .002,
          "mixer state not restored with project");
    checkMixerUi(p);
    checkFactoryAudio(q);
    checkMixerRouting(p);
    check(!p.loadFactoryPreset(-1) && !p.loadFactoryPreset(30), "invalid bank index accepted");
    std::cout << "PASS: factory browser, 30 presets, eight macros, mixer UI and accompaniment preservation\n";
}
