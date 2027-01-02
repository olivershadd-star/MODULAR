#include "PluginProcessor.h"
#include "WindowLayout.h"
#include "RackEditor.h"
#include "SampleIO.h"
#include <iostream>
#include <set>
#include <stdexcept>
#include <cstdlib>
#include <thread>
#include <future>
void check(bool ok, const char* msg) {
    if (!ok)
        throw std::runtime_error(msg);
}
void set(ModularProcessor& p, const char* id, float v) {
    if (juce::String(id) == "waveform" || juce::String(id) == "sample" || juce::String(id) == "fm_on" ||
        juce::String(id) == "tone_source" || juce::String(id) == "source_none") {
        auto* m = p.state.getParameter("source_mode");
        m->setValueNotifyingHost(m->convertTo0to1(-1));
    }
    auto* q = p.state.getParameter(id);
    q->setValueNotifyingHost(q->convertTo0to1(v));
}
float get(ModularProcessor& p, const char* id) {
    return p.state.getRawParameterValue(id)->load();
}
// Test-only WAV fixtures. No factory audio is linked into the application.
juce::String loadTestSample(ModularProcessor& p, int index = 0) {
    constexpr int n = 12000;
    juce::MemoryOutputStream wav;
    wav.write("RIFF", 4);
    wav.writeInt(36 + n * 2);
    wav.write("WAVEfmt ", 8);
    wav.writeInt(16);
    wav.writeShort(1);
    wav.writeShort(1);
    wav.writeInt(48000);
    wav.writeInt(96000);
    wav.writeShort(2);
    wav.writeShort(16);
    wav.write("data", 4);
    wav.writeInt(n * 2);
    for (int i = 0; i < n; ++i)
        wav.writeShort(
            short(12000 * std::sin((220 + index * 17) * 2 * anks::pi * i / 48000) * std::exp(-i / 5000.)));
    return p.loadSampleBytes(juce::MemoryBlock(wav.getData(), wav.getDataSize()), "test-wave.wav");
}
class RackPlayHead final : public juce::AudioPlayHead {
public:
    juce::Optional<PositionInfo> position;
    juce::Optional<PositionInfo> getPosition() const override { return position; }
    void set(double ppq, bool playing, double bpm = 120) {
        PositionInfo p;
        p.setBpm(bpm);
        p.setPpqPosition(ppq);
        p.setIsPlaying(playing);
        position = p;
    }
};
juce::Component* findControl(juce::Component& root, const juce::String& id) {
    for (int i = 0; i < root.getNumChildComponents(); ++i) {
        auto* c = root.getChildComponent(i);
        if (c->getComponentID() == id && dynamic_cast<juce::Slider*>(c))
            return c;
        if (auto* match = findControl(*c, id))
            return match;
    }
    return nullptr;
}
juce::Component* findAny(juce::Component& root, const juce::String& id) {
    if (root.getComponentID() == id)
        return &root;
    for (int i = 0; i < root.getNumChildComponents(); ++i)
        if (auto* c = findAny(*root.getChildComponent(i), id))
            return c;
    return nullptr;
}
// Frozen 1.7 parameter sequence: every existing Ableton Configure index must remain stable.
void checkV17ParameterIndices(ModularProcessor& p) {
    const char* fields[] = {"on",
                            "mix",
                            "level",
                            "balance",
                            "link",
                            "b1_decay",
                            "b1_brightness",
                            "b1_position",
                            "b1_detune",
                            "b1_level",
                            "b1_on",
                            "b1_odd",
                            "b2_decay",
                            "b2_brightness",
                            "b2_position",
                            "b2_detune",
                            "b2_level",
                            "b2_on",
                            "b2_odd",
                            "filter_mode",
                            "cutoff",
                            "q",
                            "lfo_rate",
                            "lfo_depth",
                            "lfo_shape",
                            "lfo_sync",
                            "lfo_beats",
                            "eq1_freq",
                            "eq1_gain",
                            "eq1_q",
                            "eq2_freq",
                            "eq2_gain",
                            "eq2_q",
                            "eq3_freq",
                            "eq3_gain",
                            "eq3_q",
                            "eq4_freq",
                            "eq4_gain",
                            "eq4_q",
                            "drive",
                            "tone",
                            "grain_size",
                            "density",
                            "position",
                            "scatter",
                            "pitch",
                            "time",
                            "feedback",
                            "rate",
                            "depth",
                            "disto_mode",
                            "shift_hz",
                            "freeze_hold",
                            "sm_cutoff",
                            "sm_resonance",
                            "sm_drive",
                            "sm_highpass",
                            "sm_attack",
                            "sm_decay",
                            "sm_sustain",
                            "sm_release",
                            "sm_drone",
                            "sm_lfo_rate",
                            "sm_lfo_shape",
                            "sm_patch1_source",
                            "sm_patch1_dest",
                            "sm_patch1_amount",
                            "sm_patch2_source",
                            "sm_patch2_dest",
                            "sm_patch2_amount",
                            "fx_frequency",
                            "fx_feedback",
                            "fx_bits",
                            "fx_hold",
                            "fine_hz",
                            "color",
                            "motion_rate",
                            "motion_depth",
                            "ring_shape",
                            "ring_offset",
                            "crush_jitter",
                            "crush_dither",
                            "crush_drive",
                            "filter_morph",
                            "filter_follow",
                            "eq_shift",
                            "eq_width",
                            "disto_bias",
                            "disto_asym",
                            "input_hp",
                            "grain_softness",
                            "delay_spread",
                            "delay_sat",
                            "chorus_delay",
                            "chorus_width",
                            "chorus_balance",
                            "chorus_feedback",
                            "phaser_spread",
                            "phaser_stereo",
                            "freeze_attack",
                            "freeze_release",
                            "freeze_hp",
                            "shift_feedback",
                            "gen_tune",
                            "gen_ratio",
                            "gen_index",
                            "gen_feedback",
                            "gen_decay",
                            "gen_sustain",
                            "wt_position",
                            "wt_rate",
                            "wt_depth",
                            "wt_color",
                            "sg_threshold",
                            "sg_speed",
                            "sg_pitch",
                            "sg_ring",
                            "sg_low",
                            "sg_high",
                            "sg_drive",
                            "sg_shape",
                            "sg_bias",
                            "sg_asym",
                            "sg_rate",
                            "sg_rotor",
                            "sg_doppler",
                            "sg_tremolo",
                            "sg_width",
                            "sg_frequency",
                            "sg_offset2",
                            "sg_offset3",
                            "sg_feedback",
                            "sg_noise",
                            "sg_spread"};
    int index = 0;
    auto expect = [&](const juce::String& id) {
        auto* parameter = p.state.getParameter(id);
        check(parameter && parameter->getParameterIndex() == index, "1.7 host parameter index changed");
        ++index;
    };
    for (auto pre : {"a_", "b_"})
        for (auto key : {"decay", "brightness", "position", "detune", "level", "on", "odd"})
            expect(juce::String(pre) + key);
    for (auto id : {"input",     "output",  "mix",        "balance",      "cutoff",     "drive",
                    "attack",    "release", "root",       "filter_on",    "drive_on",   "bodies_on",
                    "sample",    "loop",    "route",      "edit",         "seq_on",     "seq_run",
                    "seq_clock", "seq_bpm", "seq_length", "seq_division", "seq_channel"})
        expect(id);
    for (int i = 1; i <= 16; ++i)
        for (auto key : {"on", "note", "velocity", "gate"})
            expect("seq_" + juce::String(i).paddedLeft('0', 2) + "_" + key);
    for (auto id : {"rack_on", "rack_order", "waveform"})
        expect(id);
    auto range = [&](int first, int last, int begin, int end) {
        for (int i = first; i <= last; ++i)
            for (int j = begin; j < end; ++j)
                expect("m" + juce::String(i) + "_" + fields[j]);
    };
    for (int i = 1; i <= 4; ++i) {
        expect("m" + juce::String(i) + "_type");
        range(i, i, 0, 50);
    }
    range(1, 4, 50, 51);
    range(1, 4, 51, 70);
    for (auto id : {"fm_on", "fm_ratio", "fm_index", "fm_feedback", "fm_mod_attack", "fm_mod_decay",
                    "fm_mod_sustain", "fm_mod_release", "fm_velocity", "fm_amp_decay", "fm_amp_sustain"})
        expect(id);
    for (int i = 5; i <= 6; ++i) {
        expect("m" + juce::String(i) + "_type");
        range(i, i, 0, 70);
    }
    range(1, 6, 70, 74);
    expect("polyphony");
    range(1, 6, 74, 103);
    expect("source_none");
    expect("rack_order8");
    for (int i = 1; i <= 8; ++i) {
        if (i >= 7) {
            expect("m" + juce::String(i) + "_type");
            range(i, i, 0, 103);
        }
        expect("m" + juce::String(i) + "_kind");
        range(i, i, 103, 113);
    }
    for (int i = 1; i <= 8; ++i) {
        expect("m" + juce::String(i) + "_surge_kind");
        range(i, i, 113, 134);
    }
    check(index == 1214, "frozen 1.7 parameter sequence incomplete");
    expect("source_stereo");
    for (int i = 1; i <= 8; ++i)
        for (size_t j = 134; j < 143; ++j)
            expect("m" + juce::String(i) + "_" + anks::rackFields[j].id);
    for (auto id : {"line_play", "line_host", "line_bpm", "line_fill", "tone_source", "tone_preset"})
        expect(id);
    for (auto id : {"source_mode", "osc_morph", "osc_tune", "osc_phase"})
        expect(id);
    for (int i = 1; i <= 8; ++i) {
        auto pre = "m" + juce::String(i) + "_";
        expect(pre + "light_kind");
        for (const auto& f : anks::lightFields)
            expect(pre + f.id);
    }
    for (int i = 1; i <= 8; ++i) {
        auto pre = "m" + juce::String(i) + "_";
        for (auto id : {"fx_kind", "aw_a_kind", "aw_b_kind", "aw_a_on", "aw_b_on", "aw_reverse", "aw_a1",
                        "aw_a2", "aw_a3", "aw_a4", "aw_a5", "aw_b1", "aw_b2", "aw_b3", "aw_b4", "aw_b5"})
            expect(pre + id);
    }
    for (int i = 1; i <= 8; ++i)
        expect("macro" + juce::String(i));
    for (int i = 1; i <= 6; ++i) {
        expect("loop" + juce::String(i) + "_mute");
        expect("loop" + juce::String(i) + "_solo");
    }
    expect("loop_level");
    expect("synth_mute");
    for (int i = 1; i <= 8; ++i) {
        auto pre = "m" + juce::String(i) + "_";
        expect(pre + "life_kind");
        for (const auto& f : anks::lifeFields)
            expect(pre + f.id);
    }
    expect("line_choke");
    // 1.13.0 : emplacements I et J, tous leurs reglages en fin de liste.
    for (int i = 9; i <= 10; ++i) {
        auto pre = "m" + juce::String(i) + "_";
        expect(pre + "type");
        for (const auto& f : anks::rackFields)
            expect(pre + f.id);
        for (auto id : {"kind", "surge_kind", "light_kind"})
            expect(pre + id);
        for (const auto& f : anks::lightFields)
            expect(pre + f.id);
        for (auto id : {"fx_kind", "aw_a_kind", "aw_b_kind", "aw_a_on", "aw_b_on", "aw_reverse", "aw_a1",
                        "aw_a2", "aw_a3", "aw_a4", "aw_a5", "aw_b1", "aw_b2", "aw_b3", "aw_b4", "aw_b5"})
            expect(pre + id);
        expect(pre + "life_kind");
        for (const auto& f : anks::lifeFields)
            expect(pre + f.id);
    }
    // 1.14.0 : reglages du chassis (sources), en fin de liste (jusqu'aux reglages 1.15).
    for (size_t i = 0; i < size_t(anks::oa_type); ++i)
        expect(anks::chassisFields[i].id);
    // 1.15.2 : pistes de boucles 7 a 16, puis Play / Stop des 16 pistes.
    for (int i = 7; i <= 16; ++i) {
        expect("loop" + juce::String(i) + "_mute");
        expect("loop" + juce::String(i) + "_solo");
    }
    for (int i = 1; i <= 16; ++i)
        expect("loop" + juce::String(i) + "_play");
    // 1.16.0 : chassis des oscillateurs a types, puis les 16 reglages de chaque type pour A puis pour B.
    for (size_t i = size_t(anks::oa_type); i < anks::chassisFieldCount; ++i)
        expect(anks::chassisFields[i].id);
    // 1.16.1 : les types de la passe 2 viennent apres tous ceux de la 1.16.0.
    const std::pair<int, int> passes[] = {{1, anks::oscFirstPass2},
                                          {anks::oscFirstPass2, anks::oscTypeCount}};
    for (auto [first, last] : passes)
        for (int slot = 0; slot < 2; ++slot)
            for (int t = first; t < last; ++t)
                for (int k = 0; k < anks::oscKnobCount; ++k)
                    expect(ModularProcessor::oscKnobId(slot, anks::OscType(t), k));
    // 1.16.2 : niveau de la wave avec les oscillateurs, volume des 16 pistes de boucles.
    expect("wave_level");
    for (int i = 1; i <= 16; ++i)
        expect("loop" + juce::String(i) + "_level");
    for (int i = 1; i <= 16; ++i)
        expect("loop" + juce::String(i) + "_pan");
    for (auto id : {"mix_synth_db", "mix_synth_pan", "mix_synth_solo", "mix_master_db"})
        expect(id);
    expect("source_exclusive");
    for (auto id : {"master_bypass", "master_input_db", "master_comp_on", "master_comp_threshold",
                    "master_comp_ratio", "master_comp_attack", "master_comp_release", "master_comp_knee",
                    "master_comp_makeup", "master_comp_mix", "master_comp_sidechain", "master_lim_on",
                    "master_lim_input", "master_lim_ceiling", "master_lim_release"})
        expect(id);
    expect("zcr_source");
    expect("zcr_preset");
    // 1.16.11 : console et modes audio ajoutes apres tous les identifiants historiques.
    for (int lane = 0; lane < 18; ++lane) {
        const auto prefix = lane == 0 ? juce::String("mix_synth_")
                          : lane == 17 ? juce::String("mix_master_") : "loop" + juce::String(lane) + "_";
        for (auto field : {"trim_db", "bass_db", "mid_db", "high_db"})
            expect(prefix + field);
    }
    for (int lane = 1; lane <= 16; ++lane)
        expect("loop" + juce::String(lane) + "_sequence_mode");
    for (auto field : {"enabled", "reverse", "tone_kind", "tone_on", "filter_mode", "cutoff", "q",
                       "lfo_rate", "lfo_depth", "filter_morph", "filter_follow", "drive", "tone",
                       "disto_bias", "disto_asym", "input_hp", "disto_mode", "tone_mix", "tone_level",
                       "fx_on", "fx_a_kind", "fx_b_kind", "fx_a_on", "fx_b_on", "fx_a1", "fx_a2",
                       "fx_a3", "fx_a4", "fx_a5", "fx_b1", "fx_b2", "fx_b3", "fx_b4", "fx_b5",
                       "fx_mix", "fx_level", "fx_reverse"})
        expect("loop1_post_" + juce::String(field));
    const int historicalCount = index;
    for (auto id : {"live_b_enabled", "live_b_level_db", "live_b_pan", "live_b_sequence"})
        expect(id);
    for (int i = 0; i < historicalCount; ++i) {
        auto* parameter = dynamic_cast<juce::RangedAudioParameter*>(p.getParameters()[i]);
        const auto id = parameter->paramID;
        const bool sourceFlag = id == "loop" || id == "synth_mute" || id == "line_choke";
        const bool shared = id.startsWith("loop") || id.startsWith("mix_") || id.startsWith("line_")
                            || id.startsWith("seq_") || id.startsWith("master_")
                            || id.startsWith("preview_");
        if (sourceFlag || !shared)
            expect("live_b_" + id);
    }
    for (int macro = 9; macro <= 32; ++macro) {
        expect("macro" + juce::String(macro));
        expect("live_b_macro" + juce::String(macro));
    }
    check(p.getParameters().size() == index, "duplicate or missing appended host parameter");
    std::set<juce::uint32> hostIds;
    for (auto* parameter : p.getParameters()) {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter);
        const auto id = juce::uint32(ranged->paramID.hashCode()) & 0x7fffffffu;
        check(hostIds.insert(id).second, "duplicate VST3 host parameter ID");
    }
    for (int i = 1; i <= 8; ++i) {
        auto pre = "m" + juce::String(i) + "_";
        auto type = p.state.getParameter(pre + "type")->getNormalisableRange();
        check(type.start == 0 && type.end == 13, "old module type range changed");
        auto kind = p.state.getParameter(pre + "kind")->getNormalisableRange();
        check(kind.start == -1 && kind.end == 15, "old extended type range changed");
        auto surge = p.state.getParameter(pre + "surge_kind")->getNormalisableRange();
        check(surge.start == -1 && surge.end == 19, "old Surge type range changed");
    }
    auto order = p.state.getParameter("rack_order")->getNormalisableRange();
    check(order.start == 0 && order.end == 719, "old order automation range changed");
}
// 1.12 : DERIVE et BANDE se choisissent, se sauvegardent, se rechargent et se pilotent par macro.
void checkLifeModules() {
    auto p = std::make_unique<ModularProcessor>();
    auto q = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 512);
    q->prepareToPlay(48000, 512);
    for (int i = 0; i < 8; ++i)
        check(p->moduleType(i) != Module::Drift && p->moduleType(i) != Module::Tape,
              "life module present in a fresh instrument");
    p->setModuleType(7, Module::Drift);
    p->setModuleType(6, Module::Tape);
    check(p->moduleType(7) == Module::Drift && p->moduleType(6) == Module::Tape, "life module selection");
    set(*p, "rack_on", 1);
    set(*p, "m8_on", 1);
    set(*p, "m8_dr_amount", .7f);
    set(*p, "m8_dr_character", 0);
    set(*p, "m7_tp_wow", .2f);
    set(*p, "m7_tp_speed", 1);
    auto macro = p->macroInfo(0).settings;
    macro.module = 7;
    macro.field = anks::performance::index(&anks::lifeFields[anks::dr_amount]);
    p->setMacro(0, macro);
    juce::MemoryBlock state;
    p->getStateInformation(state);
    // 1.15.0 : un ancien projet avec DERIVE dans un emplacement : elle passe dans la page Vie,
    // l'emplacement se libere, la macro qui la visait vise la page Vie.
    q->setStateInformation(state.getData(), int(state.getSize()));
    check(q->moduleType(7) == Module::Empty && q->moduleType(6) == Module::Tape && get(*q, "life_on") == 1 &&
              std::abs(get(*q, "lr_amount") - .7f) < .002f && get(*q, "lr_character") == 0 &&
              std::abs(get(*q, "m7_tp_wow") - .2f) < .002f && get(*q, "m7_tp_speed") == 1,
          "Derive not converted to the page Vie");
    check(q->macroInfo(0).settings.module == anks::performance::engineTarget &&
              q->macroInfo(0).settings.field == anks::lr_amount,
          "macro on Derive not moved to the page Vie");
    auto recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getNonexistentChildFile("modular-life", ".anksmod");
    auto r = std::make_unique<ModularProcessor>();
    check(p->saveRecipe(recipe, true, 7) && r->loadRecipe(recipe, true, 2) &&
              r->moduleType(2) == Module::Empty && get(*r, "life_on") == 1 &&
              std::abs(get(*r, "lr_amount") - .7f) < .002f,
          "Derive module recipe");
    check(p->saveRecipe(recipe, false) && q->loadRecipe(recipe, false) && q->moduleType(6) == Module::Tape,
          "chain recipe with Bande");
    recipe.deleteFile();
    // Remplacer un module de vie par un autre type efface bien son type de vie.
    p->setModuleType(7, Module::Filter);
    check(p->moduleType(7) == Module::Filter && get(*p, "m8_life_kind") == -1, "life type not cleared");
    // Macros : les reglages de BANDE sont proposes et pilotables.
    bool wow = false;
    for (auto& [index, name] : p->macroTargets(6))
        if (name == "Wow") {
            wow = true;
            anks::RackParameters m;
            m.type = Module::Tape;
            anks::performance::apply(m, index, 1);
            check(std::abs(m.life[anks::tp_wow] - 1) < 1e-4, "macro does not reach Bande wow");
        }
    check(wow, "Bande wow missing from macro targets");
    // Le son passe : une note avec DERIVE et BANDE reste propre.
    p->setModuleType(7, Module::Drift);
    set(*p, "rack_on", 1);
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.f), 0);
    double energy = 0;
    for (int b = 0; b < 40; ++b) {
        audio.clear();
        p->processBlock(audio, midi);
        midi.clear();
        for (int n = 0; n < 512; ++n) {
            check(std::isfinite(audio.getSample(0, n)), "life modules produced NaN");
            energy += std::abs(audio.getSample(0, n));
        }
    }
    check(std::isfinite(energy), "life modules audio");
}
// 1.15.0 : hauteur de tout le synthe (transposition, plage du bend), molette de modulation, macro Moteur.
int crossings(const std::function<void(ModularProcessor&, juce::MidiBuffer&)>& setup) {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 512);
    set(*p, "source_mode", 1);
    set(*p, "rack_on", 1);
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    setup(*p, midi);
    midi.addEvent(juce::MidiMessage::noteOn(1, 57, 1.f), 0);
    int count = 0;
    float previous = 0;
    for (int b = 0; b < 24; ++b) {
        audio.clear();
        p->processBlock(audio, midi);
        midi.clear();
        for (int n = 0; b >= 4 && n < 512; ++n) {
            const float v = audio.getSample(0, n);
            if (previous < 0 && v >= 0)
                ++count;
            previous = v;
        }
    }
    return count;
}
void checkPitchAndWheel() {
    const double plain = crossings([](auto&, auto&) {});
    check(plain > 42 && plain < 52, "oscillator pitch reference");
    auto near = [&](double count, double ratio) {
        return std::abs(count / plain - ratio) < .05;
    };
    check(near(crossings([](auto& p, auto&) { set(p, "transpose", 12); }), 2), "Transposition +12");
    check(near(crossings([](auto&, auto& m) { m.addEvent(juce::MidiMessage::pitchWheel(1, 16383), 0); }),
               std::exp2(2. / 12)),
          "bend range 2 by default");
    check(near(crossings([](auto& p, auto& m) {
                   set(p, "bend_range", 12);
                   m.addEvent(juce::MidiMessage::pitchWheel(1, 16383), 0);
               }),
               2),
          "bend range 12");
    // Molette de modulation envoyee a la macro 1, elle-meme sur la Transposition (Moteur) : +24.
    check(near(crossings([](auto& p, auto& m) {
                   auto macro = p.macroInfo(0).settings;
                   macro.module = anks::performance::engineTarget;
                   macro.field = anks::transpose;
                   p.setMacro(0, macro);
                   set(p, "mod_wheel", float(anks::wheelFirstMacro));
                   m.addEvent(juce::MidiMessage::controllerEvent(1, 1, 127), 0);
               }),
               4),
          "mod wheel -> macro -> Transposition");
    check(near(crossings([](auto& p, auto& m) {
                   set(p, "mod_wheel", float(anks::wheelFirstMacro));
                   m.addEvent(juce::MidiMessage::controllerEvent(1, 1, 127), 0);
               }),
               1),
          "mod wheel on an unassigned macro moved the pitch");
    // Molette vers un reglage du chassis : a fond, il atteint son maximum ; a zero, rien ne bouge.
    std::array<double, anks::chassisFieldCount> c = anks::chassisDefaults();
    anks::performance::pushChassis(c, anks::noise_level, 0);
    check(c[anks::noise_level] == anks::offDb, "mod wheel at zero moved Bruit");
    anks::performance::pushChassis(c, anks::noise_level, 1);
    check(c[anks::noise_level] == 0, "mod wheel at full does not reach the top");
    auto p = std::make_unique<ModularProcessor>();
    bool found = false;
    for (auto& [index, name] : p->macroTargets(anks::performance::engineTarget))
        found = found || index == anks::lr_amount;
    check(found, "Vie missing from the Moteur macro targets");
}
// 1.14.0 : bibliotheque (navigation, pre-ecoute, chargement, racine detectee), ecrans qui s'etendent,
// module Controle qui suit son ecran.
juce::File writeSineWav(const juce::File& file, double hz) {
    file.getParentDirectory().createDirectory();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream(file.createOutputStream().release());
    std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.get(), 48000, 1, 16, {}, 0));
    stream.release();
    juce::AudioBuffer<float> b(1, 24000);
    for (int i = 0; i < b.getNumSamples(); ++i)
        b.setSample(0, i, float(.5 * std::sin(2 * anks::pi * hz * i / 48000)));
    writer->writeFromAudioSampleBuffer(b, 0, b.getNumSamples());
    return file;
}
// 1.15.1 : les fleches font descendre jusqu'a la derniere ligne et remonter jusqu'a la premiere ;
// les 4 boutons directs du moteur sont sous le logo.
// 1.15.2 : rack par rangees de 2 modules, 16 pistes de boucles (8 visibles), dessin des macros garde.
void checkLayoutAndDrawing() {
    auto p = std::make_unique<ModularProcessor>();
    auto m = p->macroInfo(2).settings;
    m.mode = 2;
    m.drawing.bars = 3;
    m.drawing.shape = anks::performance::drawPoints;
    m.drawing.value[5] = .75f;
    m.drawing.point[5] = true;
    p->setMacro(2, m);
    juce::MemoryBlock state;
    p->getStateInformation(state);
    auto q = std::make_unique<ModularProcessor>();
    q->setStateInformation(state.getData(), int(state.getSize()));
    const auto back = q->macroInfo(2).settings;
    check(back.mode == 2 && back.drawing.bars == 3 && back.drawing.shape == anks::performance::drawPoints &&
              std::abs(back.drawing.value[5] - .75f) < 1e-4 && back.drawing.point[5] &&
              !back.drawing.point[4],
          "macro drawing not restored from the project");
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    editor->setSize(1880, 960);
    auto* rack = dynamic_cast<RackPage*>(findAny(*editor, "rack_page"));
    auto* down = dynamic_cast<juce::Button*>(findAny(*editor, "rack_down"));
    check(rack && down && rack->firstShownRow() == 0, "rack arrows missing");
    for (int n = 0; n < 5; ++n)
        down->onClick();
    check(rack->firstShownRow() == 2, "rack down arrow does not stop on modules 5-10");
    rack->showSlot(0);
    check(rack->firstShownRow() == 0, "chain bar does not bring module A back");
    auto* loops = dynamic_cast<LoopsPanel*>(findAny(*editor, "loops_panel"));
    check(loops && findAny(*editor, "loop_lane_14") && !findAny(*editor, "loop_lane_15"), "15 loop lanes missing");
    int shown = 0;
    for (int i = 0; i < ModularProcessor::audioTrackCount; ++i)
        shown += findAny(*editor, "loop_lane_" + juce::String(i))->isVisible() ? 1 : 0;
    check(shown == 8, "loops column does not show 8 lanes");
    loops->showFrom(20);
    check(loops->firstShown() == 7 && findAny(*editor, "loop_lane_14")->isVisible() &&
              !findAny(*editor, "loop_lane_6")->isVisible(),
          "loops arrows do not reach lanes 8-15");
    check(findAny(*editor, "loop15_play") && !findAny(*editor, "loop16_play"), "reserved lane exposed");
    auto* draw = dynamic_cast<juce::Button*>(findAny(*editor, "macro_draw_0"));
    auto* panel = findAny(*editor, "macro_draw_panel");
    check(draw && panel && !panel->isVisible(), "macro drawing button missing");
    draw->onClick();
    check(panel->isVisible() && p->macroInfo(0).settings.mode == 0,
          "opening the editor changed the independent playback mode");
}
// 1.16.2 : la wave a cote des oscillateurs (a son niveau), Clear, volume d'une piste de boucle.
float playEnergy(ModularProcessor& p) {
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 57, 1.f), 0);
    float energy = 0;
    for (int b = 0; b < 8; ++b) {
        audio.clear();
        p.processBlock(audio, midi);
        midi.clear();
        energy += audio.getMagnitude(0, 0, 512);
    }
    juce::MidiBuffer off;
    off.addEvent(juce::MidiMessage::allNotesOff(1), 0);
    for (int b = 0; b < 40; ++b)
        p.processBlock(audio, off);
    return energy;
}
void checkClearAndWaveMix() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 512);
    set(*p, "rack_on", 0);
    check(loadTestSample(*p).isEmpty() && get(*p, "source_mode") == 0, "WAV import");
    const float wave = playEnergy(*p);
    set(*p, "source_mode", 1);
    set(*p, "oa_level", anks::offDb);
    set(*p, "ob_level", anks::offDb);
    set(*p, "wave_level", 0);
    const float beside = playEnergy(*p);
    set(*p, "wave_level", anks::offDb);
    const float muted = playEnergy(*p);
    check(wave > .1f && beside > .1f && muted < .01f, "wave beside the oscillators not following its level");
    p->clearSample();
    set(*p, "source_mode", 0);
    const float cleared = playEnergy(*p);
    check(cleared < 1e-4f && p->sampleLabel().startsWith("Vide"), "Clear left a sound");
    auto q = std::make_unique<ModularProcessor>();
    set(*q, "loop3_level", -12);
    juce::MemoryBlock state;
    q->getStateInformation(state);
    auto r = std::make_unique<ModularProcessor>();
    r->setStateInformation(state.getData(), int(state.getSize()));
    check(std::abs(get(*r, "loop3_level") + 12) < .05f && get(*r, "loop1_level") == 0,
          "loop volume not kept");
}
void checkScreenScroll() {
    auto p = std::make_unique<ModularProcessor>();
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    auto* engine = dynamic_cast<modular_screens::ScreenCase*>(findAny(*editor, "engine_case"));
    auto* brand = findAny(*editor, "brand_case");
    check(engine && brand, "cases missing");
    for (auto id : {"output", "release", "life_engine", "transpose"})
        check(findControl(*brand, id) && !findControl(*engine, id), "direct knob not under the logo");
    auto& screen = engine->screen;
    // 1.16.0 : la page Melange (ecran 2) a le plus de lignes (page 1 depuis 1.16.2).
    screen.showPage(0);
    // Un petit ecran (5 lignes) : les autres lignes se cachent et les fleches doivent les montrer.
    screen.setSize(400, 130);
    const int count = int(screen.visibleRows().size());
    check(count > 5, "Melange page has hidden rows");
    for (int i = 0; i < count; ++i)
        screen.scrollBy(1);
    check(screen.currentRow() >= count - 5, "down arrow does not reach the last rows");
    screen.selectRow(count - 1);
    check(screen.visibleRows()[size_t(screen.currentRow())].name == "Enregistrer la source",
          "last row of Melange not reachable");
    for (int i = 0; i < count; ++i)
        screen.scrollBy(-1);
    check(screen.currentRow() <= 4, "up arrow does not come back");
    screen.selectRow(1);
    check(screen.currentRow() <= 4, "first rows lost after scrolling");
}
#include "test_shared_screens.h"
void checkChassisScreens() {
    auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getNonexistentChildFile("modular-shared-library", "");
    writeSineWav(root.getChildFile("Kicks").getChildFile("sine.wav"), 220);
    root.getChildFile("notes.txt").replaceWithText("pas un son");
    auto p = std::make_unique<ModularProcessor>();
    p->setModuleType(0, Module::Control1);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    editor->setSize(1880, 960);
    auto* files = dynamic_cast<modular_screens::FilesCase*>(findAny(*editor, "files_case"));
    auto* right = dynamic_cast<modular_screens::ScreenCase*>(findAny(*editor, "engine_case"));
    check(files && right, "shared screens missing");
    checkSharedMenus(*p, *files, *right);
    checkSharedLibrary(*p, *files, *right, root);
    checkSharedControls(*p, *editor, *files, *right);
    root.deleteRecursively();
    checkExclusiveSource();
}
// 1.13.0 : 10 emplacements ; I et J se deplacent, l'ordre est garde par le projet et les recettes.
void checkTenSlots() {
    auto p = std::make_unique<ModularProcessor>();
    auto q = std::make_unique<ModularProcessor>();
    check(ModularProcessor::slotCount == 10 && p->rackChain()[8] == 8 && p->rackChain()[9] == 9,
          "I and J missing from the rack order");
    p->setModuleType(9, Module::Kick);
    check(p->moduleType(9) == Module::Kick, "slot J cannot hold a module");
    p->swapRackSlots(0, 9);
    check(p->rackChain()[0] == 9 && p->rackChain()[9] == 0, "J did not move to the front");
    juce::MemoryBlock state;
    p->getStateInformation(state);
    q->setStateInformation(state.getData(), int(state.getSize()));
    check(q->rackChain() == p->rackChain() && q->moduleType(9) == Module::Kick, "10-slot order not restored");
    auto recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getNonexistentChildFile("modular-ten", ".ankschain");
    auto r = std::make_unique<ModularProcessor>();
    check(p->saveRecipe(recipe, false) && r->loadRecipe(recipe, false) && r->rackChain() == p->rackChain() &&
              r->moduleType(9) == Module::Kick,
          "10-slot chain recipe");
    // Une chaine 1.12 (schema 12, sans I ni J ni ordre) se charge avec I et J vides en fin de chaine.
    auto xml = juce::XmlDocument::parse(recipe);
    xml->setAttribute("schema", 12);
    xml->removeAttribute("chain");
    for (auto* e = xml->getFirstChildElement(); e;) {
        auto* next = e->getNextElement();
        auto id = e->getStringAttribute("id");
        if (id.startsWith("m9_") || id.startsWith("m10_"))
            xml->removeChildElement(e, true);
        e = next;
    }
    check(recipe.replaceWithText(xml->toString()) && r->loadRecipe(recipe, false) &&
              r->moduleType(9) == Module::Empty && r->rackChain()[9] == 9,
          "old chain recipe without I and J");
    recipe.deleteFile();
    p->setRackOrder(0);
    check(p->rackChain()[0] == 0 && p->rackChain()[9] == 9, "old order did not reset the 10-slot chain");
}
// 1.12.3 : KICK se choisit, se sauvegarde, se pilote par macro et sonne sans source.
void checkKickModule() {
    auto p = std::make_unique<ModularProcessor>();
    auto q = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 512);
    q->prepareToPlay(48000, 512);
    set(*p, "m1_mix", 0);
    p->setModuleType(0, Module::Kick);
    check(p->moduleType(0) == Module::Kick && get(*p, "m1_life_kind") == Module::Kick, "kick selection");
    check(get(*p, "m1_mix") == 1, "kick does not start as body only");
    set(*p, "m1_kk_sweep", 40);
    auto recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getNonexistentChildFile("modular-kick", ".anksmod");
    check(p->saveRecipe(recipe, true, 0) && q->loadRecipe(recipe, true, 3) &&
              q->moduleType(3) == Module::Kick && std::abs(get(*q, "m4_kk_sweep") - 40) < .02f,
          "kick module recipe");
    // Une recette 1.12.0 (schema 11) n'a pas les reglages du KICK : ils prennent leur valeur de depart.
    auto xml = juce::XmlDocument::parse(recipe);
    xml->setAttribute("schema", 11);
    for (auto* e = xml->getFirstChildElement(); e;) {
        auto* next = e->getNextElement();
        if (e->getStringAttribute("id").startsWith("kk_"))
            xml->removeChildElement(e, true);
        e = next;
    }
    check(recipe.replaceWithText(xml->toString()) && q->loadRecipe(recipe, true, 2) &&
              std::abs(get(*q, "m3_kk_sweep") - 30) < .02f,
          "schema 11 recipe without kick settings");
    recipe.deleteFile();
    bool sweep = false;
    for (auto& [index, name] : p->macroTargets(0))
        sweep = sweep || name == anks::lifeFields[anks::kk_sweep].label;
    check(sweep, "kick sweep missing from macro targets");
    set(*p, "source_none", 1);
    set(*p, "rack_on", 1);
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.f), 0);
    double energy = 0;
    for (int b = 0; b < 20; ++b) {
        audio.clear();
        p->processBlock(audio, midi);
        midi.clear();
        for (int n = 0; n < 512; ++n) {
            check(std::isfinite(audio.getSample(0, n)), "kick produced NaN");
            energy += std::abs(audio.getSample(0, n));
        }
    }
    check(energy > 10, "kick silent without a source");
}
void strip18(juce::XmlElement& xml) {
    for (auto* e = xml.getFirstChildElement(); e;) {
        auto* next = e->getNextElement();
        auto id = e->getStringAttribute("id");
        bool added = id == "source_stereo";
        for (size_t j = 134; j < anks::rackFields.size(); ++j)
            added = added || id == anks::rackFields[j].id ||
                    id.endsWith("_" + juce::String(anks::rackFields[j].id));
        if (added)
            xml.removeChildElement(e, true);
        e = next;
    }
}
// 1.13.0 : un reglage range dans une page d'ecran du bandeau (ex. « Stereo WAV » dans Fichiers).
bool screenRow(juce::Component& editor, const juce::String& box, const juce::String& name) {
    auto* screen = dynamic_cast<modular_screens::ScreenCase*>(findAny(editor, box));
    if (!screen)
        return false;
    const int start = screen->screen.currentPage();
    for (int n = 0; n < 8; ++n) {
        screen->screen.showPage(start + n);
        for (auto& row : screen->screen.ownPage().rows)
            if (row.name == name)
                return true;
    }
    return false;
}
void checkWindowLayout(ModularProcessor& p, bool extra = false, bool surge = false) {
    for (auto area : {juce::Rectangle<int>{0, 0, 1366, 728}, juce::Rectangle<int>{0, 0, 1920, 1040},
                      juce::Rectangle<int>{-1280, 100, 1280, 680}, juce::Rectangle<int>{1920, 0, 1024, 560},
                      juce::Rectangle<int>{0, 0, 640, 400}}) {
        auto size = modular_ui::initialEditorSize(area);
        check(size.x < area.getWidth() && size.y + 32 < area.getHeight(),
              "initial window does not fit work area");
        auto fitted = modular_ui::fittedWindow({area.getX() - 100, area.getY() - 100, 1800, 1200}, area);
        check(area.contains(fitted), "window clipping on laptop/secondary screen");
    }
    float previousTypes[8];
    const int mainTypes[] = {1, 4, 6, 7, 8, 9, 14, 15}, extraTypes[] = {2, 3, 10, 11, 12, 13, 14, 15};
    const int surgeTypes[] = {16, 17, 18, 19, 14, 15, 1, 4};
    const int* types = surge ? surgeTypes : extra ? extraTypes : mainTypes;
    for (int i = 0; i < 8; ++i) {
        auto id = "m" + juce::String(i + 1) + "_type";
        previousTypes[i] = float(p.moduleType(i));
        p.setModuleType(i, types[i]);
    }
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    editor->setVisible(true);
    auto checkSiblings = [](juce::Component& parent) {
        for (int i = 0; i < parent.getNumChildComponents(); ++i) {
            auto* a = parent.getChildComponent(i);
            if (!a->isVisible())
                continue;
            check(parent.getLocalBounds().contains(a->getBounds()), "control outside its panel");
            for (int j = i + 1; j < parent.getNumChildComponents(); ++j) {
                auto* b = parent.getChildComponent(j);
                if (b->isVisible())
                    check(!a->getBounds().intersects(b->getBounds()), "controls overlap");
            }
        }
    };
    for (auto size :
         {juce::Point<int>{480, 360}, juce::Point<int>{760, 480}, juce::Point<int>{960, 600},
          juce::Point<int>{1366, 650}, juce::Point<int>{1920, 980}, juce::Point<int>{1880, 960}}) {
        editor->setSize(size.x, size.y);
        check(!findAny(*editor, "piano_keyboard") && !findAny(*editor, "sequence_panel"),
              "removed performance widgets still present");
        auto* canvas = findAny(*editor, "rack_canvas");
        auto* page = findAny(*editor, "rack_page");
        check(canvas && page, "single-page controls missing");
        auto* left = findAny(*editor, "loops_panel");
        auto* right = findAny(*editor, "macros_panel");
        auto* strip = findAny(*editor, "simple_sequence_strip");
        auto* chain = findAny(*editor, "chain_bar");
        auto* scroll = findAny(*editor, "rack_scroll");
        check(left && right && strip && chain && scroll, "geometric regions missing");
        // 1.15.2 : plan cote 1880 x 960, 4 cases du bandeau alignees sur les 4 colonnes ; les deux ecrans
        // prennent la hauteur laissee par le rack, le logo et Voix & Master restent petits.
        const char* cases[] = {"brand_case", "files_case", "engine_case", "voice_case"};
        juce::Component* columns[] = {left, page, page, right};
        const int caseX[] = {10, 400, 945, 1490}, caseW[] = {380, 535, 535, 380},
                  caseH[] = {170, 298, 298, 170};
        for (int c = 0; c < 4; ++c) {
            auto* box = findAny(*editor, cases[c]);
            check(box && box->getBounds() == juce::Rectangle<int>(caseX[c], 10, caseW[c], caseH[c]),
                  "header case off the dimensioned plan");
            check(box->getX() >= columns[c]->getX() && box->getRight() <= columns[c]->getRight(),
                  "header case not above its column");
            checkSiblings(*box);
        }
        check(left->getBounds() == juce::Rectangle<int>(10, 190, 380, 760) &&
                  page->getBounds() == juce::Rectangle<int>(400, 318, 1080, 632) &&
                  right->getBounds() == juce::Rectangle<int>(1490, 190, 380, 760),
              "main columns off the dimensioned plan");
        auto b = canvas->getLocalArea(strip, strip->getLocalBounds());
        check(b.getBottom() == 950 && b.getHeight() == 110 && !scroll->isParentOf(strip),
              "sequence not fixed under the rack");
        check(!scroll->isParentOf(chain), "chain bar scrolls with the rack");
        // 1.15.2 : la fenetre du rack montre exactement 3 rangees (6 modules entiers).
        check(scroll->getHeight() == 3 * 156 + 2 * 8, "rack window does not show exactly 6 modules");
        auto* gain = findControl(*editor, "loop_level");
        check(gain && findAny(*editor, "brand_case")->isParentOf(gain), "loop level not under the logo");
        check(findAny(*editor, "import_wav") && findAny(*editor, "interface_zoom"),
              "header commands missing");
        checkSiblings(*left);
        checkSiblings(*right);
        checkSiblings(*page);
        for (int c = 0; c < right->getNumChildComponents(); ++c)
            if (auto* card = dynamic_cast<MacroCard*>(right->getChildComponent(c)))
                checkSiblings(*card);
        auto canvasArea = editor->getLocalArea(canvas, canvas->getLocalBounds().toFloat());
        check(juce::Rectangle<float>(0, 0, float(size.x), float(size.y)).expanded(.01f).contains(canvasArea),
              "single page outside window");
        juce::Rectangle<int> reference;
        for (int i = 0; i < ModularProcessor::slotCount; ++i) {
            auto* slot = findAny(*editor, "module_slot_" + juce::String(i));
            check(slot, "module missing");
            if (i == 0)
                reference = slot->getLocalBounds();
            else
                check(slot->getLocalBounds() == reference, "module frames differ in size");
            check(slot->getParentComponent()->getLocalBounds().contains(slot->getBounds()), "module clipped");
            checkSiblings(*slot);
        }
        check(reference.getWidth() == 532 && reference.getHeight() == 156, "module size off the plan");
        for (int i = 1; i <= 8; ++i) {
            auto prefix = "m" + juce::String(i) + "_";
            auto* mix = findControl(*editor, prefix + "mix");
            auto* level = findControl(*editor, prefix + "level");
            check(mix && level, "common mix/output missing");
            auto* mixKnob = mix->getParentComponent();
            auto* levelKnob = level->getParentComponent();
            check(mixKnob->getX() == RackSlot::slotKnobX(6) && levelKnob->getX() == RackSlot::slotKnobX(7),
                  "mix/output positions not uniform");
            if (int(get(p, (prefix + "type").toRawUTF8())) == 13) {
                auto* frequency = dynamic_cast<juce::Slider*>(findControl(*editor, prefix + "fx_frequency"));
                check(frequency && frequency->getMinimum() == 20, "comb still has a dead frequency range");
            }
        }
        std::function<void(juce::Component&)> checkKnobs = [&](juce::Component& parent) {
            for (int i = 0; i < parent.getNumChildComponents(); ++i) {
                auto* c = parent.getChildComponent(i);
                if (auto* k = dynamic_cast<ParamKnob*>(c)) {
                    const bool rack = dynamic_cast<RackSlot*>(&parent) != nullptr;
                    if (k->isVisible())
                        check(k->getWidth() == (rack ? RackSlot::slotKnobWidth : knobWidth) &&
                                  k->getHeight() == (rack ? RackSlot::slotKnobHeight : knobHeight),
                              "rotary controls differ in size");
                } else
                    checkKnobs(*c);
            }
        };
        checkKnobs(*canvas);
    }
    for (int i = 0; i < 8; ++i) {
        auto id = "m" + juce::String(i + 1) + "_type";
        p.setModuleType(i, int(previousTypes[i]));
    }
    class Frame final : public juce::DocumentWindow {
    public:
        Frame() : DocumentWindow("Modular", juce::Colour(0xff111114), 0, false) {}
        void closeButtonPressed() override {}
    };
    juce::Component screen;
    screen.setSize(1366, 728);
    screen.setVisible(true);
    Frame frame;
    screen.addAndMakeVisible(frame);
    modular_ui::enableWindowControls(frame);
    check(frame.getCloseButton() && frame.getMinimiseButton() && frame.getMaximiseButton(),
          "window control missing");
    frame.setContentNonOwned(editor.get(), false);
    frame.setBounds(50, 40, 960, 640);
    frame.maximiseButtonPressed();
    check(frame.isFullScreen() && screen.getLocalBounds().contains(frame.getBounds()),
          "maximise escapes work area");
    check(!findAny(*editor, "piano_keyboard") && !findAny(*editor, "sequence_panel"),
          "maximise restored removed UI");
    frame.maximiseButtonPressed();
    check(!frame.isFullScreen(), "restore did not exit maximised mode");
    frame.clearContentComponent();
}
void strip16(juce::XmlElement& xml) {
    for (auto* e = xml.getFirstChildElement(); e;) {
        auto* next = e->getNextElement();
        auto id = e->getStringAttribute("id");
        bool added = id.contains("_aw_") || id == "rack_order8" || id.startsWith("m7_") ||
                     id.startsWith("m8_") || id.endsWith("_kind");
        for (size_t j = 103; j < anks::rackFields.size(); ++j)
            added = added || id.endsWith("_" + juce::String(anks::rackFields[j].id)) ||
                    id == anks::rackFields[j].id;
        if (added)
            xml.removeChildElement(e, true);
        e = next;
    }
}
void checkV18State(ModularProcessor& p, ModularProcessor& q) {
    p.setRackOrder(0);
    set(p, "source_none", 0);
    set(p, "fm_on", 0);
    set(p, "sample", 0);
    set(p, "waveform", 1);
    set(p, "rack_on", 1);
    set(p, "input", 0);
    set(p, "output", -12);
    set(p, "release", .03f);
    for (int i = 0; i < 8; ++i) {
        p.setModuleType(i, 0);
        set(p, ("m" + juce::String(i + 1) + "_on").toRawUTF8(), 1);
        set(p, ("m" + juce::String(i + 1) + "_dsp_v2").toRawUTF8(), 1);
        set(p, ("m" + juce::String(i + 1) + "_grain_mode").toRawUTF8(), 1);
    }
    p.setModuleType(0, 4);
    p.setModuleType(1, 14);
    set(p, "source_stereo", 1);
    set(p, "m1_grain_mode", 3);
    set(p, "m1_grain_width", .27f);
    set(p, "m1_grain_scan", -.7f);
    set(p, "m1_grain_reverse", 1);
    set(p, "m1_grain_freeze", 1);
    set(p, "m1_grain_window", 2);
    set(p, "m2_fm_input_gain", -6);
    set(p, "m2_fm_input_tone", 3900);
    juce::MemoryBlock modern;
    p.getStateInformation(modern);
    auto xml = juce::AudioProcessor::getXmlFromBinary(modern.getData(), int(modern.getSize()));
    check(xml && xml->getIntAttribute("anksSuiteSchema") == 15, "project schema is not 15");
    q.setStateInformation(modern.getData(), int(modern.getSize()));
    check(get(q, "source_stereo") == 1 && get(q, "m1_dsp_v2") == 1 && get(q, "m1_grain_mode") == 3 &&
              std::abs(get(q, "m1_grain_width") - .27f) < .0011 &&
              std::abs(get(q, "m1_grain_scan") + .7f) < .0011 && get(q, "m1_grain_reverse") == 1 &&
              get(q, "m1_grain_freeze") == 1 && get(q, "m1_grain_window") == 2,
          "granular V2 state did not restore");
    check(std::abs(get(q, "m2_fm_input_gain") + 6) < .011 &&
              std::abs(get(q, "m2_fm_input_tone") - 3900) < 1.1,
          "FM input controls not saved in project");
    auto recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getNonexistentChildFile("modular-v18-granular", ".anksmod");
    check(p.saveRecipe(recipe, true, 0), "V2 granular recipe save");
    {
        auto saved = juce::XmlDocument::parse(recipe);
        check(saved && saved->getIntAttribute("schema") == 13, "recipe schema is not 13");
    }
    check(q.loadRecipe(recipe, true, 7) && q.moduleType(7) == 4 && get(q, "m8_grain_mode") == 3 &&
              get(q, "m8_grain_freeze") == 1 && std::abs(get(q, "m8_grain_scan") + .7f) < .0011,
          "V2 module recipe remap failed");
    recipe.deleteFile();
    recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                 .getNonexistentChildFile("modular-v18-fm", ".anksmod");
    check(p.saveRecipe(recipe, true, 1) && q.loadRecipe(recipe, true, 6) && q.moduleType(6) == 14 &&
              std::abs(get(q, "m7_fm_input_gain") + 6) < .011 &&
              std::abs(get(q, "m7_fm_input_tone") - 3900) < 1.1,
          "FM input recipe remap failed");
    recipe.deleteFile();
    recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                 .getNonexistentChildFile("modular-v18-chain", ".ankschain");
    check(p.saveRecipe(recipe, false), "V2 chain save");
    set(q, "source_stereo", 0);
    set(q, "m1_grain_mode", 0);
    set(q, "m2_fm_input_gain", 12);
    check(q.loadRecipe(recipe, false) && get(q, "m1_grain_mode") == 3 &&
              std::abs(get(q, "m2_fm_input_gain") + 6) < .011 && get(q, "source_stereo") == 0,
          "V2 chain restore or source separation failed");
    {
        auto old = juce::XmlDocument::parse(recipe);
        strip18(*old);
        old->setAttribute("schema", 7);
        check(recipe.replaceWithText(old->toString()), "legacy 1.7 chain fixture write");
    }
    for (int i = 1; i <= 8; ++i) {
        set(q, ("m" + juce::String(i) + "_dsp_v2").toRawUTF8(), 1);
        set(q, ("m" + juce::String(i) + "_grain_mode").toRawUTF8(), 2);
    }
    check(q.loadRecipe(recipe, false), "legacy 1.7 chain rejected");
    for (int i = 1; i <= 8; ++i) {
        auto pre = "m" + juce::String(i) + "_";
        check(get(q, (pre + "dsp_v2").toRawUTF8()) == 0 && get(q, (pre + "grain_mode").toRawUTF8()) == 0,
              "legacy chain enabled modern DSP");
    }
    check(get(q, "source_stereo") == 0, "legacy chain changed WAV source mode");
    recipe.deleteFile();
    recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                 .getNonexistentChildFile("modular-v17-module", ".anksmod");
    check(p.saveRecipe(recipe, true, 0), "legacy 1.7 module fixture save");
    {
        auto old = juce::XmlDocument::parse(recipe);
        strip18(*old);
        old->setAttribute("schema", 7);
        check(recipe.replaceWithText(old->toString()), "legacy 1.7 module fixture write");
    }
    set(q, "m8_dsp_v2", 1);
    set(q, "m8_grain_mode", 2);
    check(q.loadRecipe(recipe, true, 7) && get(q, "m8_dsp_v2") == 0 && get(q, "m8_grain_mode") == 0 &&
              q.moduleType(7) == 4,
          "legacy module remap lost Classic mode");
    recipe.deleteFile();
    // The same old project must render the explicit Classic path, rather than inherit fresh defaults.
    strip18(*xml);
    xml->setAttribute("anksSuiteSchema", 7);
    xml->setAttribute("instrumentVersion", "1.7.0");
    juce::MemoryBlock old;
    juce::AudioProcessor::copyXmlToBinary(*xml, old);
    q.setStateInformation(old.getData(), int(old.getSize()));
    check(get(q, "source_stereo") == 0, "old project silently enabled stereo WAV");
    for (int i = 1; i <= 8; ++i) {
        auto pre = "m" + juce::String(i) + "_";
        check(get(q, (pre + "dsp_v2").toRawUTF8()) == 0 && get(q, (pre + "grain_mode").toRawUTF8()) == 0,
              "old project inherited modern DSP");
        set(p, (pre + "dsp_v2").toRawUTF8(), 0);
        set(p, (pre + "grain_mode").toRawUTF8(), 0);
    }
    set(p, "source_stereo", 0);
    p.prepareToPlay(48000, 128);
    q.prepareToPlay(48000, 128);
    juce::AudioBuffer<float> a(2, 128), b(2, 128);
    juce::MidiBuffer ma, mb;
    double difference = 0, energy = 0;
    for (int block = 0; block < 40; ++block) {
        ma.clear();
        mb.clear();
        if (block == 0) {
            ma.addEvent(juce::MidiMessage::noteOn(1, 60, .3f), 0);
            mb.addEvent(juce::MidiMessage::noteOn(1, 60, .3f), 0);
        }
        p.processBlock(a, ma);
        q.processBlock(b, mb);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 128; ++i) {
                difference += std::abs(a.getSample(ch, i) - b.getSample(ch, i));
                energy += std::abs(a.getSample(ch, i));
            }
    }
    check(energy > .01 && difference < 1e-5, "legacy project audio differs from explicit Classic rendering");
    // Native latency remains fixed through Mix=0 and OFF. FM does not advertise a fixed delay.
    for (int i = 0; i < 8; ++i)
        p.setModuleType(i, 0);
    p.setModuleType(0, 7);
    p.setModuleType(1, 8);
    set(p, "m1_dsp_v2", 1);
    set(p, "m2_dsp_v2", 1);
    p.prepareToPlay(48000, 128);
    check(p.getLatencySamples() == 1087, "native V2 latency sum not declared");
    set(p, "m1_on", 0);
    set(p, "m2_on", 0);
    set(p, "m1_mix", 0);
    set(p, "m2_mix", 0);
    p.prepareToPlay(48000, 128);
    check(p.getLatencySamples() == 1087, "native bypass changed declared latency");
    set(p, "m1_dsp_v2", 0);
    set(p, "m2_dsp_v2", 0);
    p.prepareToPlay(48000, 128);
    check(p.getLatencySamples() == 0, "Classic native latency was changed");
    set(p, "rack_on", 0);
    set(p, "m1_dsp_v2", 1);
    set(p, "m2_dsp_v2", 1);
    p.prepareToPlay(48000, 128);
    check(p.getLatencySamples() == 0, "disabled rack reports native latency");
    set(p, "rack_on", 1);
    p.setModuleType(0, 14);
    p.setModuleType(1, 0);
    set(p, "m1_on", 1);
    p.prepareToPlay(48000, 128);
    check(p.getLatencySamples() == 0, "FM incorrectly reports a fixed delay");
    for (int i = 0; i < 8; ++i) {
        p.setModuleType(i, 0);
        q.setModuleType(i, 0);
    }
    set(p, "source_none", 0);
    set(q, "source_none", 0);
}
void checkV18Editor(ModularProcessor& p) {
    p.setRackOrder(0);
    for (int i = 0; i < 8; ++i)
        p.setModuleType(i, 0);
    set(p, "source_none", 0);
    set(p, "fm_on", 0);
    set(p, "m1_on", 1);
    set(p, "m1_dsp_v2", 1);
    p.setModuleType(0, 4);
    for (int mode : {0, 1, 2, 3}) {
        set(p, "m1_grain_mode", float(mode));
        std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
        auto* modeChoice = dynamic_cast<juce::ComboBox*>(findAny(*editor, "m1_grain_mode"));
        check(modeChoice && modeChoice->getNumItems() == 4 && modeChoice->getSelectedId() == mode + 1,
              "granular mode selector missing or unbound");
        check(screenRow(*editor, "files_case",
                        modular_screens::utf8("St\xc3\xa9"
                                              "r\xc3\xa9"
                                              "o")),
              "WAV stereo source command missing");
        for (auto id : {"grain_size", "density", "position", "scatter", "pitch", "mix", "level"})
            check(findControl(*editor, "m1_" + juce::String(id)), "granular main command missing");
        check(findControl(*editor, mode == 0 ? "m1_grain_softness" : "m1_grain_width"),
              "granular sixth command does not follow mode");
        if (mode != 0)
            check(findAny(*editor, "m1_grain_freeze") && findAny(*editor, "m1_grain_reverse"),
                  "granular freeze/reverse commands missing");
    }
    p.setModuleType(0, 14);
    for (bool source : {false, true}) {
        set(p, "source_none", source ? 1 : 0);
        std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
        check(findControl(*editor, "m1_gen_index") && findControl(*editor, "m1_gen_tune") &&
                  findControl(*editor, "m1_gen_decay") && findControl(*editor, "m1_gen_sustain"),
              "FM common main commands missing");
        check(findControl(*editor, source ? "m1_gen_ratio" : "m1_fm_input_gain") &&
                  findControl(*editor, source ? "m1_gen_feedback" : "m1_fm_input_tone"),
              "FM commands do not follow source/treatment role");
        check(!findControl(*editor, source ? "m1_fm_input_gain" : "m1_gen_ratio"),
              "FM shows inactive treatment/source control");
    }
    set(p, "source_none", 0);
    set(p, "m1_dsp_v2", 0);
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
        check(findControl(*editor, "m1_gen_ratio") && findControl(*editor, "m1_gen_feedback"),
              "Classic FM editor controls changed");
    }
    p.setModuleType(0, 0);
    set(p, "m2_dsp_v2", 1);
    set(p, "m2_grain_mode", 1);
    checkWindowLayout(p);
}
void checkNewCatalog(ModularProcessor& p, ModularProcessor& q) {
    set(p, "line_play", 0);
    for (int i = 0; i < 8; ++i) {
        p.setModuleType(i, 0);
        set(p, ("m" + juce::String(i + 1) + "_on").toRawUTF8(), 1);
    }
    for (auto id : {"input", "output", "attack", "fm_on", "tone_source", "source_none"})
        set(p, id, 0);
    set(p, "rack_on", 1);
    set(p, "root", 60);
    set(p, "source_mode", 1);
    set(p, "osc_morph", .67f);
    set(p, "m1_lg_response", 2.8f);
    for (int i = 0; i < 4; ++i)
        p.setModuleType(i, 20 + i);
    p.setModuleType(4, 2);
    set(p, "m5_cutoff", 300);
    set(p, "m4_ef_amount", .7f);
    set(p, "m4_mix", 1);
    set(p, "m4_ef_target", 0);
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
        // 1.13.0 : la source se choisit dans l'ecran Fichiers (page Importer) ; l'oscillateur a sa page.
        auto* files = dynamic_cast<modular_screens::FilesCase*>(findAny(*editor, "files_case"));
        check(files != nullptr, "files screen missing");
        // 1.16.2 : la source se choisit avec Play / Stop osc. (ecran 2) ; plus de ligne Source.
        auto* play = dynamic_cast<juce::Button*>(findAny(*editor, "osc_play"));
        files->screen.showPage(1);
        check(play && files->screen.current().rows[0].paramId != "source_mode",
              "source is not the Play / Stop of the oscillators");
        auto* engineCase = dynamic_cast<modular_screens::ScreenCase*>(findAny(*editor, "engine_case"));
        files->screen.showPage(5);
        check(files->screen.current().rows[0].paramId == "oa_type" &&
                  engineCase->screen.current().rows[0].paramId == "ob_type",
              "morph command missing");
        engineCase->screen.showPage(1);
        check(engineCase->screen.visibleRows().empty() && hasScreenParameter(files->screen, "attack"),
              "envelope did not use A only");
        for (int i = 0; i < 4; ++i) {
            auto* slot = findAny(*editor, "module_slot_" + juce::String(i));
            check(slot, "new module panel missing");
            int visible = 0;
            for (int n = 0; n < slot->getNumChildComponents(); ++n)
                if (auto* k = dynamic_cast<ParamKnob*>(slot->getChildComponent(n)))
                    if (k->isVisible()) {
                        ++visible;
                        check(k->getWidth() == RackSlot::slotKnobWidth &&
                                  k->getHeight() == RackSlot::slotKnobHeight,
                              "new knobs have inconsistent size");
                    }
            check(visible == 8, "new module lacks eight main controls");
            for (int a = 0; a < slot->getNumChildComponents(); ++a) {
                auto* x = slot->getChildComponent(a);
                if (!x->isVisible())
                    continue;
                for (int b = a + 1; b < slot->getNumChildComponents(); ++b) {
                    auto* y = slot->getChildComponent(b);
                    if (y->isVisible())
                        check(!x->getBounds().intersects(y->getBounds()),
                              "new module header/control overlap");
                }
            }
            ModuleDetails details(p, i, 20 + i);
            const char* advanced[] = {"lg_response", "sl_bass", "ps_curve", "ef_target4"};
            check(findAny(details, "m" + juce::String(i + 1) + "_" + advanced[i]),
                  "advanced light parameter not exposed");
        }
        auto* target = dynamic_cast<juce::ComboBox*>(findAny(*editor, "m4_ef_target"));
        check(target && target->getNumItems() == 9 && target->getItemText(1).contains("Frequence"),
              "follower target labels do not describe next module");
    }
    p.prepareToPlay(48000, 128);
    juce::AudioBuffer<float> audio(2, 128);
    juce::MidiBuffer notes;
    double energy = 0;
    for (int b = 0; b < 300; ++b) {
        notes.clear();
        if (b == 0)
            notes.addEvent(juce::MidiMessage::noteOn(1, 60, .5f), 0);
        p.processBlock(audio, notes);
        energy += audio.getMagnitude(0, 128);
    }
    check(energy > .01 && get(p, "m5_cutoff") == 300,
          "new chain silent or follower rewrote saved host value");
    juce::MemoryBlock state;
    p.getStateInformation(state);
    q.setStateInformation(state.getData(), int(state.getSize()));
    check(get(q, "source_mode") == 1 && std::abs(get(q, "osc_morph") - .67f) < .001f &&
              q.moduleType(0) == 20 && q.moduleType(3) == 23,
          "new source/module state did not restore");
    auto recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getNonexistentChildFile("modular-light", ".anksmod");
    check(p.saveRecipe(recipe, true, 0) && q.loadRecipe(recipe, true, 6) && q.moduleType(6) == 20 &&
              std::abs(get(q, "m7_lg_response") - 2.8f) < .002f && get(q, "source_mode") == 1,
          "light module recipe remapping lost controls or changed source");
    recipe.deleteFile();
    check(loadTestSample(p).isEmpty() && get(p, "source_mode") == 0, "WAV import did not leave morph mode");
    for (int i = 0; i < 8; ++i) {
        p.setModuleType(i, 0);
        q.setModuleType(i, 0);
    }
    set(p, "line_play", 0);
    set(q, "line_play", 0);
}
void checkSimpleLine(ModularProcessor& p, ModularProcessor& q) {
    // The audition line must reproduce a stereo float WAV, including near-full-scale
    // peaks and samples beyond a sixteenth, rather than truncate/re-pitch it.
    for (int i = 0; i < 8; ++i) {
        p.setModuleType(i, 0);
        set(p, ("m" + juce::String(i + 1) + "_on").toRawUTF8(), 0);
    }
    for (auto id : {"input", "output", "attack", "fm_on", "tone_source", "source_none", "loop"})
        set(p, id, 0);
    set(p, "rack_on", 1);
    set(p, "source_stereo", 1);
    set(p, "root", 60);
    set(p, "line_bpm", 120);
    constexpr int frames = 14000;
    std::array<float, frames> expectedL{}, expectedR{};
    juce::MemoryOutputStream wav;
    wav.write("RIFF", 4);
    wav.writeInt(36 + frames * 8);
    wav.write("WAVEfmt ", 8);
    wav.writeInt(16);
    wav.writeShort(3);
    wav.writeShort(2);
    wav.writeInt(48000);
    wav.writeInt(384000);
    wav.writeShort(8);
    wav.writeShort(32);
    wav.write("data", 4);
    wav.writeInt(frames * 8);
    for (int i = 0; i < frames; ++i) {
        expectedL[i] = i == 37 ? .999f : float(.8 * std::sin(i * .027));
        expectedR[i] = i == 89 ? -.999f : float(.7 * std::cos(i * .013));
        wav.writeFloat(expectedL[i]);
        wav.writeFloat(expectedR[i]);
    }
    check(p.loadSampleBytes(juce::MemoryBlock(wav.getData(), wav.getDataSize()), "dry-stereo-test.wav")
              .isEmpty(),
          "dry WAV fixture rejected");
    anks::simple::Pattern pattern;
    p.setSequencePattern(pattern);
    set(p, "line_play", 1);
    p.prepareToPlay(48000, 128);
    juce::AudioBuffer<float> audio(2, 128);
    juce::MidiBuffer notes;
    double error = 0;
    for (int base = 0; base < frames + 1024; base += 128) {
        p.processBlock(audio, notes);
        for (int j = 0; j < 128; ++j) {
            int i = base + j;
            error += std::abs(audio.getSample(0, j) - (i < frames ? expectedL[i] : 0));
            error += std::abs(audio.getSample(1, j) - (i < frames ? expectedR[i] : 0));
        }
    }
    check(error == 0, "sequenced dry WAV was pitched, clipped, downmixed or cut early");
    pattern.steps[5] = {true, 3, 77};
    p.setSequencePattern(pattern);
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
        auto* strip = findAny(*editor, "simple_sequence_strip");
        check(strip && strip->isVisible() && !findAny(*editor, "rack_sequence_switch") &&
                  !findAny(*editor, "line_sequence_page"),
              "simple line missing or old sequencer page retained");
        auto* pad = dynamic_cast<SimpleStepPad*>(findAny(*editor, "simple_step_5"));
        auto* value = dynamic_cast<SequenceValue*>(findAny(*editor, "simple_value"));
        auto* velocity = dynamic_cast<juce::Slider*>(findAny(*editor, "simple_velocity"));
        check(pad && value && velocity, "step/value/velocity control missing");
        pad->onClick();
        check(p.sequencePattern().steps[5].on && value->getValue() == 3,
              "left selection changed enabled step");
        value->wheelStep(.1f);
        velocity->setValue(64, juce::sendNotificationSync);
        check(p.sequencePattern().steps[5].transpose == 4 && p.sequencePattern().steps[5].velocity == 64,
              "one wheel notch was not one semitone or velocity edit missed selected step");
        auto* original = dynamic_cast<juce::TextButton*>(findAny(*editor, "simple_original"));
        original->onClick();
        check(p.sequencePattern().steps[5].transpose == 0, "original WAV pitch reset failed");
        pad->toggle();
        check(!p.sequencePattern().steps[5].on, "step square did not toggle activation");
        for (auto size :
             {juce::Point<int>{480, 360}, juce::Point<int>{960, 640}, juce::Point<int>{1920, 1080}}) {
            editor->setSize(size.x, size.y);
            check(editor->getLocalBounds().toFloat().expanded(.01f).contains(
                      editor->getLocalArea(strip, strip->getLocalBounds().toFloat())),
                  "sequence strip clipped at screen size");
            for (int a = 0; a < strip->getNumChildComponents(); ++a) {
                auto* x = strip->getChildComponent(a);
                check(strip->getLocalBounds().contains(x->getBounds()), "simple control outside strip");
                for (int b = a + 1; b < strip->getNumChildComponents(); ++b)
                    check(!x->getBounds().intersects(strip->getChildComponent(b)->getBounds()),
                          "simple controls overlap");
            }
        }
    }
    juce::MemoryBlock saved;
    p.getStateInformation(saved);
    q.setStateInformation(saved.getData(), int(saved.getSize()));
    check(q.sequencePattern().steps[5].transpose == 0 && q.sequencePattern().steps[5].velocity == 64 &&
              !q.sequencePattern().steps[5].on && get(q, "line_play") == 1,
          "simple step state lost");
    auto xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(), int(saved.getSize()));
    auto tree = juce::ValueTree::fromXml(*xml);
    tree.removeChild(tree.getChildWithName("SIMPLE_SEQUENCE"), nullptr);
    juce::ValueTree old("LINE_SEQUENCE");
    old.setProperty("gen_mode", 1, nullptr);
    old.setProperty("length", 64, nullptr);
    tree.addChild(old, -1, nullptr);
    auto legacy = tree.createXml();
    juce::MemoryBlock bytes;
    juce::AudioProcessor::copyXmlToBinary(*legacy, bytes);
    q.setStateInformation(bytes.getData(), int(bytes.getSize()));
    check(get(q, "line_play") == 0 && q.sequencePattern().steps[0].transpose == 0 &&
              !q.state.state.getChildWithName("LINE_SEQUENCE").isValid(),
          "old MLG state unexpectedly replayed");
    set(p, "line_play", 0);
    set(q, "line_play", 0);
}
void checkTone(ModularProcessor& p, ModularProcessor& q) {
    check(get(p, "tone_source") == 0, "TONE unexpectedly enabled");
    set(p, "tone_source", 1);
    set(p, "tone_preset", 5);
    set(p, "source_none", 1);
    set(p, "fm_on", 0);
    set(p, "polyphony", 4);
    set(p, "rack_on", 1);
    set(p, "output", -12);
    set(p, "line_play", 0);
    for (int i = 0; i < 8; ++i)
        p.setModuleType(i, 0);
    check(p.moduleHasInput(0), "TONE not connected to rack generator treatment");
    juce::MemoryBlock saved;
    p.getStateInformation(saved);
    q.setStateInformation(saved.getData(), int(saved.getSize()));
    check(get(q, "tone_source") == 1 && get(q, "tone_preset") == 5, "TONE preset state lost");
    p.prepareToPlay(48000, 128);
    q.prepareToPlay(48000, 128);
    juce::AudioBuffer<float> a(2, 128), b(2, 128);
    juce::MidiBuffer ma, mb;
    double energy = 0, difference = 0;
    for (int block = 0; block < 500; ++block) {
        ma.clear();
        mb.clear();
        if (block == 0)
            for (int n = 48; n < 60; ++n) {
                ma.addEvent(juce::MidiMessage::noteOn(1, n, .15f), 0);
                mb.addEvent(juce::MidiMessage::noteOn(1, n, .15f), 0);
            }
        p.processBlock(a, ma);
        q.processBlock(b, mb);
        for (int ch = 0; ch < 2; ++ch)
            for (int j = 0; j < 128; ++j) {
                energy += std::abs(a.getSample(ch, j));
                difference += std::abs(a.getSample(ch, j) - b.getSample(ch, j));
            }
    }
    check(energy > .01 && difference < 1e-5 && p.activeVoiceCount.load() == 4,
          "TONE state audio/budget failed");
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
        auto* files = dynamic_cast<modular_screens::FilesCase*>(findAny(*editor, "files_case"));
        check(files != nullptr, "files screen missing");
        // 1.16.2 : l'ancienne source reste ; Play puis Stop osc. : oscillateurs, puis la wave.
        auto* play = dynamic_cast<juce::Button*>(findAny(*editor, "osc_play"));
        check(play && get(p, "source_mode") == -1 && !findAny(*editor, "tone_preset"),
              "legacy source exposed as a third new source");
        play->onClick();
        check(get(p, "source_mode") == 1, "Play from the old source failed");
        play->onClick();
        check(get(p, "source_mode") == 0, "WAV source choice failed");
    }

    auto recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getNonexistentChildFile("modular-tone-chain", ".ankschain");
    check(p.saveRecipe(recipe, false), "TONE chain fixture save");
    check(q.loadRecipe(recipe, false) && get(q, "tone_source") == 1 && get(q, "tone_preset") == 5,
          "rack recipe overwrote global source");
    recipe.deleteFile();
    auto xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(), int(saved.getSize()));
    for (auto id : {"tone_source", "tone_preset"})
        for (auto* child = xml->getFirstChildElement(); child;) {
            auto* next = child->getNextElement();
            if (child->getStringAttribute("id") == id)
                xml->removeChildElement(child, true);
            child = next;
        }
    juce::MemoryBlock old;
    juce::AudioProcessor::copyXmlToBinary(*xml, old);
    q.setStateInformation(old.getData(), int(old.getSize()));
    check(get(q, "tone_source") == 0 && get(q, "tone_preset") == 0, "older project inherited TONE");
    set(p, "tone_source", 1);
    check(loadTestSample(p, 0).isEmpty() && get(p, "tone_source") == 0, "WAV import left TONE enabled");
    set(q, "tone_source", 0);
    set(p, "source_none", 0);
    set(q, "source_none", 0);
}

void checkPerformanceWorkspace(ModularProcessor& p, ModularProcessor& q) {
    check(loadTestSample(p).isEmpty(), "performance WAV fixture");
    for (int i = 0; i < 8; ++i)
        p.setModuleType(i, 0);
    p.setRackOrder(0);
    set(p, "source_mode", 1);
    set(p, "rack_on", 1);
    p.setModuleType(0, 24);
    p.selectFx(0, 0, 1);
    p.selectFx(0, 1, 2);
    set(p, "m1_aw_a1", .73f);
    auto m = p.macroInfo(0).settings;
    m.module = 0;
    m.field = 1;
    m.low = .2;
    m.high = .8;
    p.setMacro(0, m);
    set(p, "macro1", .5f);
    p.learnMacro(0);
    p.prepareToPlay(48000, 128);
    juce::AudioBuffer<float> out(2, 128);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::controllerEvent(1, 74, 96), 0);
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, .5f), 0);
    p.processBlock(out, midi);
    auto info = p.macroInfo(0);
    check(info.settings.cc == 74 && std::abs(info.output - (.2 + .6 * 96 / 127)) < .002,
          "macro MIDI learn/range");
    check(get(p, "m1_mix") != info.output, "macro overwrote base parameter");
    p.swapRackSlots(0, 7);
    check(p.macroInfo(0).settings.module == 0, "macro lost identity on reorder");
    juce::MemoryBlock fixture;
    p.getStateInformation(fixture);
    auto wavXml = juce::AudioProcessor::getXmlFromBinary(fixture.getData(), int(fixture.getSize()));
    juce::MemoryBlock wavBytes;
    check(wavBytes.fromBase64Encoding(wavXml->getStringAttribute("audioBase64")) && !wavBytes.isEmpty(),
          "loop WAV fixture");
    check(p.loadLoopBytes(0, std::move(wavBytes), "accompagnement.wav").isEmpty(), "loop import");
    p.setLoopBeats(0, 8);
    juce::MemoryBlock saved;
    p.getStateInformation(saved);
    q.setStateInformation(saved.getData(), int(saved.getSize()));
    check(q.loopLabel(0) == "accompagnement.wav" && q.loopBeats(0) == p.loopBeats(0),
          "embedded loop and length restore");
    check(q.moduleType(0) == 24 && get(q, "m1_aw_a_kind") == 1 && get(q, "m1_aw_b_kind") == 2 &&
              std::abs(get(q, "m1_aw_a1") - .73f) < .001 && q.macroInfo(0).settings.cc == 74,
          "FX/macro state");
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
        editor->setSize(1500, 900);
        check(findAny(*editor, "loops_panel") && findAny(*editor, "macros_panel"), "side panels missing");
        auto* strip = findAny(*editor, "simple_sequence_strip");
        auto* canvas = findAny(*editor, "rack_canvas");
        auto rect = canvas->getLocalArea(strip, strip->getLocalBounds());
        check(rect.getBottom() <= canvas->getHeight() - 10, "sequence lacks bottom margin");
        MacroSettingsPanel macroSettings(p, 0);
        auto* cycle = dynamic_cast<juce::Slider*>(findControl(macroSettings, "macro_setting_3"));
        check(cycle && std::abs(cycle->getValue() - 1) < 1e-8,
              "LFO default duration drifted from one measure");
        ModuleDetails details(p, 0, 24);
        check(findAny(details, "m1_mix") && findAny(details, "m1_aw_a1"), "FX advanced controls missing");
    }
    auto recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getNonexistentChildFile("fx-rack", ".anksmod");
    check(p.saveRecipe(recipe, true, 0) && q.loadRecipe(recipe, true, 3) && q.moduleType(3) == 24 &&
              get(q, "m4_aw_b_kind") == 2,
          "FX recipe remap");
    recipe.deleteFile();
    p.setModuleType(0, 2);
    check(p.macroInfo(0).settings.module == -1, "replacement did not clear macro target");
    for (int i = 0; i < 8; ++i) {
        p.setModuleType(i, 0);
        q.setModuleType(i, 0);
    }
    p.setRackOrder(0);
    q.setRackOrder(0);
    p.removeLoop(0);
    q.removeLoop(0);
    auto empty = std::make_unique<ModularProcessor>();
    set(*empty, "source_mode", 1);
    juce::MemoryBlock emptyState;
    empty->getStateInformation(emptyState);
    q.setStateInformation(emptyState.getData(), int(emptyState.getSize()));
    check(get(q, "source_mode") == 1 && q.loopLabel(0) == "Vide",
          "oscillator-only preset with empty loops failed");
}

void checkBounce() {
    auto a = std::make_unique<ModularProcessor>(), b = std::make_unique<ModularProcessor>();
    for (auto* p : {a.get(), b.get()}) {
        for (int i = 0; i < 8; ++i)
            p->setModuleType(i, 0);
        set(*p, "source_mode", 1);
        set(*p, "output", -12);
        set(*p, "line_bpm", 240);
        p->setModuleType(0, 3);
        auto m = p->macroInfo(0).settings;
        m.module = 0;
        m.field = 1;
        m.mode = 1;
        m.depth = .5;
        p->setMacro(0, m);
        set(*p, "macro1", 1);
        p->prepareToPlay(48000, 128);
    }
    check(loadTestSample(*a).isEmpty(), "bounce loop fixture source");
    set(*a, "source_mode", 1);
    set(*a, "wave_level", anks::offDb); // 1.16.2 : ici, seuls les oscillateurs (comme la reference b)
    juce::MemoryBlock initial;
    a->getStateInformation(initial);
    auto xml = juce::AudioProcessor::getXmlFromBinary(initial.getData(), int(initial.getSize()));
    juce::MemoryBlock backing;
    check(backing.fromBase64Encoding(xml->getStringAttribute("audioBase64")), "bounce fixture bytes");
    check(a->loadLoopBytes(0, backing, "Already occupied.wav").isEmpty(), "bounce accompaniment import");
    check(a->startBounce(1).isEmpty() && b->startBounce(1).isEmpty(), "arm bounce while stopped");
    juce::AudioBuffer<float> waiting(2, 128);
    juce::MidiBuffer waitingMidi;
    for (int n = 0; n < 3; ++n) {
        a->processBlock(waiting, waitingMidi);
        b->processBlock(waiting, waitingMidi);
    }
    check(a->bounceBusy() && b->bounceBusy(),
          "armed bounce cancelled while waiting for PLAY at non-default tempo");
    check(a->loadLoopBytes(1, backing, "overwrite.wav").isNotEmpty(),
          "reserved bounce slot can be overwritten");
    a->removeLoop(1);
    check(a->bounceBusy(), "remove deleted bounce reservation");
    set(*a, "line_play", 1);
    set(*b, "line_play", 1);
    juce::AudioBuffer<float> aa(2, 128), bb(2, 128);
    juce::MidiBuffer ma, mb;
    std::vector<float> expected;
    expected.reserve(96000);
    double difference = 0;
    for (int block = 0; block < 375; ++block) {
        a->processBlock(aa, ma);
        b->processBlock(bb, mb);
        for (int i = 0; i < 128; ++i) {
            expected.push_back(bb.getSample(0, i));
            expected.push_back(bb.getSample(1, i));
            difference += std::abs(aa.getSample(0, i) - bb.getSample(0, i));
        }
    }
    check(difference > 1, "accompaniment exclusion test never played accompaniment");
    a->serviceBounce();
    b->serviceBounce();
    check(!a->bounceBusy() && a->loopLabel(0) == "Already occupied.wav" &&
              a->loopLabel(1).startsWith("Bounce") && a->loopBeats(1) == 4,
          "bounce did not use first empty slot");
    juce::MemoryBlock saved;
    a->getStateInformation(saved);
    xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(), int(saved.getSize()));
    auto tree = juce::ValueTree::fromXml(*xml);
    auto performance = tree.getChildWithName("PERFORMANCE");
    int li = 0;
    juce::MemoryBlock captured;
    for (int i = 0; i < performance.getNumChildren(); ++i) {
        auto l = performance.getChild(i);
        if (l.hasType("LOOP")) {
            if (li == 0)
                check(l.getProperty("audio").toString() == backing.toBase64Encoding(),
                      "bounce changed occupied audio");
            if (li++ == 1)
                check(captured.fromBase64Encoding(l.getProperty("audio").toString()),
                      "bounce missing embedded WAV");
        }
    }
    std::unique_ptr<anks::Sample> decoded;
    check(anks::decodeSample(captured, decoded, 60, 32 * 1024 * 1024).isEmpty() &&
              decoded->left.size() == 48000,
          "bounce WAV unreadable or wrong duration");
    for (size_t i = 0; i < decoded->left.size(); ++i)
        check(std::abs(decoded->left[i] - expected[i * 2]) < 1e-6 &&
                  std::abs(decoded->right[i] - expected[i * 2 + 1]) < 1e-6,
              "bounce changed synth output or captured accompaniment");
    set(*a, "synth_mute", 1);
    double energy = 0;
    for (int n = 0; n < 16; ++n) {
        a->processBlock(aa, ma);
        for (int i = 0; i < 128; ++i)
            energy += std::abs(aa.getSample(0, i));
    }
    check(a->activeVoiceCount.load() == 0 && energy > 0 && get(*a, "line_play") == 1,
          "synth mute stopped loops or retained voices");
    a->getStateInformation(saved);
    b->setStateInformation(saved.getData(), int(saved.getSize()));
    check(b->loopLabel(1).startsWith("Bounce") && b->loopBeats(1) == 4 && get(*b, "synth_mute") == 1,
          "bounce/mute state did not survive restore");
    check(a->startBounce(1).isNotEmpty(), "muted synth allowed bounce");
    set(*a, "synth_mute", 0);
    for (int i = 2; i < ModularProcessor::audioTrackCount; ++i)
        check(a->loadLoopBytes(i, backing, "Occupied.wav").isEmpty(), "fill loops fixture");
    check(a->startBounce(1).isNotEmpty(), "full looper allowed bounce overwrite");
    a->removeLoop(5);
    check(a->startBounce(1).isEmpty(), "rearm after completion");
    a->cancelBounce();
    a->serviceBounce();
    check(!a->bounceBusy() && a->loopLabel(5) == "Vide", "cancel committed partial bounce");
    check(a->startBounce(1).isEmpty(), "arm for reset");
    a->setStateInformation(saved.getData(), int(saved.getSize()));
    a->serviceBounce();
    check(!a->bounceBusy(), "state restore kept bounce reservation");
    set(*b, "synth_mute", 0);
    b->prepareToPlay(48000, 128);
    set(*b, "line_play", 1);
    for (int n = 0; n < 50; ++n)
        b->processBlock(bb, mb);
    check(b->startBounce(2).isEmpty(), "arm two-bar bounce");
    for (int n = 0; n < 1075; ++n)
        b->processBlock(bb, mb);
    b->serviceBounce();
    check(!b->bounceBusy() && b->loopBeats(2) == 8, "two-bar bounce duration");
    b->getStateInformation(saved);
    xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(), int(saved.getSize()));
    performance = juce::ValueTree::fromXml(*xml).getChildWithName("PERFORMANCE");
    li = 0;
    bool offsetFound = false;
    for (int n = 0; n < performance.getNumChildren(); ++n) {
        auto l = performance.getChild(n);
        if (l.hasType("LOOP") && li++ == 2)
            offsetFound = double(l.getProperty("offset")) == 4;
    }
    check(offsetFound, "two-bar bounce phase not persisted");
}

// 1.16.0 : oscillateurs a types (passe 1), page Base, Melange, Figer, presets d'oscillateur et de source,
// anciens projets, deuxieme module Controle.
float renderEnergy(ModularProcessor& p, int note = 57) {
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, note, 1.f), 0);
    double energy = 0;
    for (int b = 0; b < 8; ++b) {
        audio.clear();
        p.processBlock(audio, midi);
        midi.clear();
        energy += audio.getMagnitude(0, 0, 512);
    }
    p.processBlock(audio, midi);
    juce::MidiBuffer off;
    off.addEvent(juce::MidiMessage::allNotesOff(1), 0);
    p.processBlock(audio, off);
    return float(energy);
}
std::vector<float> renderBlock(ModularProcessor& p) {
    juce::AudioBuffer<float> audio(2, 4096);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 57, 1.f), 0);
    p.processBlock(audio, midi);
    juce::MidiBuffer off;
    off.addEvent(juce::MidiMessage::allNotesOff(1), 0);
    juce::AudioBuffer<float> rest(2, 4096);
    p.processBlock(rest, off);
    return {audio.getReadPointer(0), audio.getReadPointer(0) + 4096};
}
void checkOscillatorTypes() {
    // Nouveau projet : melange 1.16 et sous-oscillateur sinus ; types sur Analogique (1.16.2).
    auto p = std::make_unique<ModularProcessor>();
    check(get(*p, "osc_layout") == 1 && get(*p, "sub_shape") == 0 && get(*p, "oa_type") == 1 &&
              get(*p, "ob_type") == 1,
          "new project does not start on the 1.16 oscillators");
    // Ancien projet (sans les reglages 1.16) : melange d'avant, sous-oscillateur carre, sync a fond conservee.
    set(*p, "osc_sync", 1);
    juce::MemoryBlock data;
    p->getStateInformation(data);
    auto xml = juce::AudioProcessor::getXmlFromBinary(data.getData(), int(data.getSize()));
    for (auto* e = xml->getFirstChildElement(); e;) {
        auto* next = e->getNextElement();
        const auto id = e->getStringAttribute("id");
        bool newer = id.startsWith("oa_an_") || id.startsWith("ob_an_") || id.startsWith("oa_wt_") ||
                     id == "wave_level";
        for (size_t i = size_t(anks::oa_type); i < anks::chassisFieldCount; ++i)
            newer = newer || id == anks::chassisFields[i].id;
        if (newer)
            xml->removeChildElement(e, true);
        e = next;
    }
    juce::MemoryBlock old;
    juce::AudioProcessor::copyXmlToBinary(*xml, old);
    auto q = std::make_unique<ModularProcessor>();
    q->setStateInformation(old.getData(), int(old.getSize()));
    check(get(*q, "osc_layout") == 0 && get(*q, "sub_shape") == 1 && get(*q, "sync_amount") == 1,
          "old project did not keep the 1.15 oscillator mix");
    // 1.18.0 : un nouveau son part avec un peu de vie, un ancien projet garde son moteur propre.
    check(std::abs(get(*p, "life_engine") - .35f) < .002f && get(*q, "life_engine") == 0,
          "engine life start value");
    // 1.16.2 : un ancien projet reste en Historique, et sa wave ne s'ajoute pas aux oscillateurs.
    check(get(*q, "oa_type") == 0 && get(*q, "ob_type") == 0 && get(*q, "wave_level") <= anks::offDb,
          "old project did not keep Historique / a silent wave beside the oscillators");
    // Les reglages d'un type changent le son ; chaque type garde ses valeurs quand on change de type.
    auto r = std::make_unique<ModularProcessor>();
    set(*r, "source_mode", 1);
    set(*r, "rack_on", 0);
    set(*r, "oa_type", float(int(anks::OscType::Analogique)));
    r->prepareToPlay(48000, 4096);
    const auto first = renderBlock(*r);
    set(*r, "oa_an_01", 0);
    const auto second = renderBlock(*r);
    double change = 0;
    for (size_t i = 0; i < first.size(); ++i)
        change = std::max(change, double(std::abs(first[i] - second[i])));
    check(change > .01, "Analogique shape setting does nothing in the plug-in");
    set(*r, "oa_type", float(int(anks::OscType::Fm)));
    set(*r, "oa_type", float(int(anks::OscType::Analogique)));
    check(get(*r, "oa_an_01") == 0, "type change lost the values of a type");
    for (int t = 1; t < anks::oscTypeCount; ++t) {
        set(*r, "oa_type", float(t));
        check(renderEnergy(*r) > (t == int(anks::OscType::Excitation) ? .001f : .05f), "a type is silent");
    }
    // Ecran 2 : la page Oscill suit le type ; deux modules Controle 2 se partagent les 16 reglages.
    set(*r, "ob_type", float(int(anks::OscType::TableOnde)));
    r->setModuleType(0, Module::Control2);
    r->setModuleType(1, Module::Control2);
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(r->createEditor());
        auto* engine = dynamic_cast<modular_screens::EngineCase*>(findAny(*editor, "engine_case"));
        check(engine != nullptr, "engine screen missing");
        engine->followTypes();
        auto* files = dynamic_cast<modular_screens::FilesCase*>(findAny(*editor, "files_case"));
        files->screen.showPage(5);
        check(engine->screen.visibleRows()[1].paramId == "ob_wt_01",
              "Oscill page does not follow the type of B");
        auto* one = dynamic_cast<RackSlot*>(findAny(*editor, "module_slot_0"));
        auto* two = dynamic_cast<RackSlot*>(findAny(*editor, "module_slot_1"));
        check(one && two, "control slots missing");
        one->followScreen();
        two->followScreen();
        check(findControl(*one, "ob_wt_01") && findControl(*one, "ob_wt_08") &&
                  !findControl(*one, "ob_wt_09"),
              "first control module does not take settings 1-8");
        check(findControl(*two, "ob_wt_09") && findControl(*two, "ob_wt_16") &&
                  !findControl(*two, "ob_wt_01"),
              "second control module does not take settings 9-16");
        check(!findControl(*one, "ob_type"), "control module took the type choice");
    }
    // Presets : un oscillateur passe de B a A ; une source revient entiere.
    set(*r, "ob_wt_02", .75f);
    const auto osc = r->saveOscillator(1);
    check(osc.existsAsFile() && r->loadOscillator(osc, 0), "oscillator preset save / load");
    check(get(*r, "oa_type") == float(int(anks::OscType::TableOnde)) &&
              std::abs(get(*r, "oa_wt_02") - .75f) < 1e-3f,
          "oscillator preset did not land in A");
    set(*r, "fm_amount", .4f);
    const auto src = r->saveSource();
    set(*r, "fm_amount", 0);
    set(*r, "ob_type", 0);
    check(src.existsAsFile() && r->loadSource(src) && std::abs(get(*r, "fm_amount") - .4f) < 1e-3f &&
              get(*r, "ob_type") == float(int(anks::OscType::TableOnde)),
          "source preset save / load");
    // Figer : la note ecrite dans le WAV devient la racine au chargement ; boucle ; cycle dans Ma table.
    set(*r, "oa_type", float(int(anks::OscType::Analogique)));
    set(*r, "fz_note", 52);
    set(*r, "fz_mode", 0);
    r->freezeSource(true);
    check(r->freezeMessage().startsWith("Fig") && get(*r, "source_mode") == 0 && get(*r, "root") == 52,
          "frozen note did not load with its written root");
    check(renderEnergy(*r, 52) > .05f, "frozen note is silent");
    set(*r, "source_mode", 1);
    set(*r, "fz_mode", 1);
    set(*r, "fz_length", 1);
    r->freezeSource(true);
    check(get(*r, "loop") == 1 && get(*r, "root") == 52, "frozen loop did not load as a loop");
    set(*r, "source_mode", 1);
    set(*r, "fz_mode", 2);
    r->freezeSource(true);
    const auto table = ModularProcessor::ankSRoot().getChildFile("Mes tables").getChildFile("Ma table.wav");
    check(table.existsAsFile() && get(*r, "oa_type") == float(int(anks::OscType::TableOnde)) &&
              get(*r, "oa_wt_01") == 13,
          "single cycle did not reach Ma table");
    check(renderEnergy(*r) > .05f, "Ma table is silent");
}
#include "test_factory_plugin.h"
#include "test_master_plugin.h"
#include "test_zcr_plugin.h"
#include "test_kinetakt_plugin.h"
#include "test_bounce_edit_plugin.h"
#include "test_control_suite_plugin.h"
#include "test_console_plugin.h"
#include "test_post_rack_plugin.h"
#include "test_drawing_plugin.h"
#include "test_live_plugin.h"
#include "test_controls4_plugin.h"
#include "test_variants_plugin.h"
#include "test_variant_tracks_plugin.h"
#include "test_arranger_plugin.h"
#include "bench_live_plugin.h"
int runTests() {
    juce::ScopedJuceInitialiser_GUI init;
    // 1.16.0 : Figer, presets et Ma table ecrivent dans un dossier temporaire, pas dans les Documents.
    const auto ankS =
        juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("modular-anks", "");
#ifdef _WIN32
    _putenv_s("ANKS_MODULAR_FOLDER", ankS.getFullPathName().toRawUTF8());
#else
    setenv("ANKS_MODULAR_FOLDER", ankS.getFullPathName().toRawUTF8(), 1);
#endif
    auto p = std::make_unique<ModularProcessor>();
    checkV17ParameterIndices(*p);
    // ctest runs the complete Live suite once; image exports reuse the tested binary.
    if (std::getenv("ANKS_UI_PREVIEW") == nullptr) {
        checkLiveRacks();
        checkLot4Controls();
        checkVariants();
        checkVariantTrackCopies();
        checkArranger();
    }
    checkLifeModules();
    checkPitchAndWheel();
    checkScreenScroll();
    checkClearAndWaveMix();
    checkLayoutAndDrawing();
    checkDetailedDrawingState();
    checkDrawingEditorActions();
    checkDrawingMouse();
    checkBadDrawingState();
    checkKickModule();
    checkTenSlots();
    checkChassisScreens();
    checkOscillatorTypes();
    check(get(*p, "source_stereo") == 1 && get(*p, "m1_dsp_v2") == 1 && get(*p, "m1_grain_mode") == 1 &&
              get(*p, "m8_dsp_v2") == 1 && get(*p, "m8_grain_mode") == 1,
          "fresh instrument lost modern defaults");
    check(get(*p, "polyphony") == 8, "new instrument does not default to eight voices");
    check(get(*p, "source_mode") == 0, "fresh source is not WAV");
    set(*p, "source_mode", -1);
    set(*p, "rack_on", 0);
    p->prepareToPlay(48000, 512);
    set(*p, "edit", 0);
    p->editBodyParameter(1, 0.25f);
    check(std::abs(get(*p, "a_brightness") - 0.25f) < 0.001f, "A edit");
    check(get(*p, "b_brightness") > 0.5f, "B changed while editing A");
    set(*p, "edit", 1);
    p->editBodyParameter(1, 0.7f);
    check(std::abs(get(*p, "a_brightness") - 0.25f) < 0.001f, "A changed while editing B");
    set(*p, "edit", 2);
    check(get(*p, "a_brightness") != get(*p, "b_brightness"), "link activation destroyed difference");
    p->editBodyParameter(1, 0.35f);
    check(std::abs(get(*p, "a_brightness") - get(*p, "b_brightness")) < 1e-7f, "linked edit");
    p->setRouteOrder({2, 0, 1});
    check(int(get(*p, "route")) == 4, "module reordering");
    set(*p, "bodies_on", 0);
    set(*p, "filter_on", 0);
    set(*p, "drive_on", 0);
    juce::AudioBuffer<float> audio(2, 512);
    juce::MidiBuffer midi;
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.f), 96);
    p->processBlock(audio, midi);
    double power = 0;
    for (int i = 0; i < 512; ++i) {
        if (i < 96)
            check(audio.getSample(0, i) == 0, "MIDI sample offset");
        else
            power += std::abs(audio.getSample(0, i));
    }
    check(power > 0, "no internal excitation");
    juce::MemoryOutputStream wav;
    int frames = 4096;
    wav.write("RIFF", 4);
    wav.writeInt(36 + frames * 2);
    wav.write("WAVEfmt ", 8);
    wav.writeInt(16);
    wav.writeShort(1);
    wav.writeShort(1);
    wav.writeInt(48000);
    wav.writeInt(96000);
    wav.writeShort(2);
    wav.writeShort(16);
    wav.write("data", 4);
    wav.writeInt(frames * 2);
    for (int i = 0; i < frames; ++i)
        wav.writeShort(short(9000 * std::sin(2 * anks::pi * 220 * i / 48000)));
    auto file = juce::File::getSpecialLocation(juce::File::tempDirectory)
                    .getNonexistentChildFile("anks-v03-test", ".wav");
    check(file.replaceWithData(wav.getData(), wav.getDataSize()), "write fixture");
    check(p->loadSample(file).isEmpty(), "load excitation");
    file.deleteFile();
    set(*p, "input", -3);
    set(*p, "output", 6);
    juce::MemoryBlock saved;
    p->getStateInformation(saved);
    auto q = std::make_unique<ModularProcessor>();
    q->setStateInformation(saved.getData(), int(saved.getSize()));
    check(std::abs(get(*q, "output") - 6) < 0.01f, "state parameters");
    check(q->sampleLabel() == p->sampleLabel(), "sample name restore");
    check(get(*q, "sample") > 0.5f, "sample flag restore");
    p->prepareToPlay(48000, 512);
    q->prepareToPlay(48000, 512);
    juce::AudioBuffer<float> left(2, 512), right(2, 512);
    juce::MidiBuffer m1, m2;
    m1.addEvent(juce::MidiMessage::noteOn(1, 60, 1.f), 0);
    m2.addEvent(juce::MidiMessage::noteOn(1, 60, 1.f), 0);
    p->processBlock(left, m1);
    q->processBlock(right, m2);
    double difference = 0, total = 0;
    for (int i = 0; i < 512; ++i) {
        difference += std::abs(left.getSample(0, i) - right.getSample(0, i));
        total += std::abs(left.getSample(0, i));
    }
    check(total > 0.1 && difference < 1e-5, "embedded WAV audio restore");
    // Old enabled patterns must remain inert; only incoming MIDI creates voices.
    RackPlayHead head;
    q->setPlayHead(&head);
    set(*q, "seq_on", 1);
    set(*q, "seq_run", 1);
    set(*q, "seq_clock", 1);
    set(*q, "seq_bpm", 145.5f);
    set(*q, "seq_01_on", 1);
    set(*q, "sample", 0);
    set(*q, "waveform", 1);
    set(*q, "rack_on", 1);
    set(*q, "release", .01f);
    for (int i = 1; i <= 6; ++i)
        set(*q, ("m" + juce::String(i) + "_type").toRawUTF8(), 0);
    q->prepareToPlay(48000, 32);
    juce::AudioBuffer<float> chunk(2, 32);
    juce::MidiBuffer empty;
    for (int i = 0; i < 64; ++i) {
        head.set(i / 750., true, 137);
        q->processBlock(chunk, empty);
        check(chunk.getMagnitude(0, 32) == 0 && q->activeVoiceCount.load() == 0,
              "legacy sequencer generated notes");
    }
    check(std::abs(q->currentBpm.load() - 137) < .001, "effects lost host tempo");
    head.set(0, false, 137);
    juce::MidiBuffer external;
    external.addEvent(juce::MidiMessage::noteOn(2, 60, .5f), 7);
    q->processBlock(chunk, external);
    double midiEnergy = 0;
    for (int i = 0; i < 32; ++i) {
        if (i < 7)
            check(chunk.getSample(0, i) == 0, "external MIDI offset changed");
        else
            midiEnergy += std::abs(chunk.getSample(0, i));
    }
    check(midiEnergy > 0 && q->activeVoiceCount.load() == 1, "external MIDI blocked while transport stopped");
    external.addEvent(juce::MidiMessage::noteOff(2, 60), 9);
    q->processBlock(chunk, external);
    for (int i = 0; i < 400; ++i)
        q->processBlock(chunk, empty);
    check(q->activeVoiceCount.load() == 0, "external note-off left a voice active");
    q->setPlayHead(nullptr);
    q->prepareToPlay(48000, 32);
    q->processBlock(chunk, empty);
    check(q->activeVoiceCount.load() == 0 && q->currentBpm.load() == 120,
          "standalone fallback generated notes or used legacy sequencer tempo");
    set(*q, "seq_run", 0);
    set(*q, "seq_01_note", 52);
    set(*q, "seq_01_velocity", 89);
    set(*q, "seq_01_gate", 37);
    set(*q, "seq_bpm", 145.5f);
    set(*q, "seq_length", 7);
    auto preset = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getNonexistentChildFile("anks-suite-test", ".anksres");
    check(q->savePreset(preset) && p->loadPreset(preset), "preset file roundtrip");
    preset.deleteFile();
    check(get(*p, "seq_01_note") == 52 && get(*p, "seq_01_gate") == 37 && get(*p, "seq_length") == 7,
          "pattern restore");
    check(p->sampleLabel() == q->sampleLabel(), "preset WAV restore");
    // Simulate a V0.3 state: unchanged old parameter IDs, no sequencer children.
    juce::MemoryBlock legacy;
    p->getStateInformation(legacy);
    auto legacyXml = juce::AudioProcessor::getXmlFromBinary(legacy.getData(), int(legacy.getSize()));
    auto tree = juce::ValueTree::fromXml(*legacyXml);
    for (int i = tree.getNumChildren() - 1; i >= 0; --i)
        if (tree.getChild(i).getProperty("id").toString().startsWith("seq_") ||
            tree.getChild(i).getProperty("id").toString().startsWith("m1_") ||
            tree.getChild(i).getProperty("id").toString().startsWith("m2_") ||
            tree.getChild(i).getProperty("id").toString().startsWith("m3_") ||
            tree.getChild(i).getProperty("id").toString().startsWith("m4_") ||
            tree.getChild(i).getProperty("id").toString().startsWith("rack_") ||
            tree.getChild(i).getProperty("id") == juce::var("waveform"))
            tree.removeChild(i, nullptr);
    tree.removeProperty("instrumentVersion", nullptr);
    tree.removeProperty("anksSuiteSchema", nullptr);
    auto xml = tree.createXml();
    juce::AudioProcessor::copyXmlToBinary(*xml, legacy);
    q->setStateInformation(legacy.getData(), int(legacy.getSize()));
    check(get(*q, "seq_on") == 0 && get(*q, "seq_run") == 0 && get(*q, "seq_length") == 16,
          "V0.3 migration defaults");
    check(get(*q, "output") == 6 && q->sampleLabel() == p->sampleLabel(), "V0.3 old settings preserved");

    check(get(*q, "rack_on") == 0, "legacy must keep classic sound");
    set(*p, "rack_on", 1);
    set(*p, "m1_type", 1);
    set(*p, "m1_b1_detune", 123);
    set(*p, "m2_type", 4);
    set(*p, "m2_pitch", 7);
    p->swapRackSlots(0, 1);
    auto ids = anks::rackOrders()[size_t(int(get(*p, "rack_order")))];
    check(ids[0] == 1 && ids[1] == 0 && get(*p, "m1_b1_detune") == 123 && get(*p, "m2_pitch") == 7,
          "move lost identity/parameters");
    auto recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getNonexistentChildFile("anks-chain", ".ankschain");
    check(p->saveRecipe(recipe, false), "save chain");
    {
        auto x = juce::XmlDocument::parse(recipe);
        x->setAttribute("schema", 1);
        strip16(*x);
        for (auto* e = x->getFirstChildElement(); e;) {
            auto* next = e->getNextElement();
            if (e->getStringAttribute("id").endsWith("_disto_mode") ||
                e->getStringAttribute("id").startsWith("m5_") ||
                e->getStringAttribute("id").startsWith("m6_") || e->getStringAttribute("id").contains("_fx_"))
                x->removeChildElement(e, true);
            e = next;
        }
        check(recipe.replaceWithText(x->toString()), "write legacy chain fixture");
    }
    auto oldSource = q->sampleLabel();
    float root = get(*q, "root"), note = get(*q, "seq_01_note");
    check(q->loadRecipe(recipe, false), "load chain");
    check(q->sampleLabel() == oldSource && get(*q, "root") == root && get(*q, "seq_01_note") == note,
          "chain overwrote source or sequence");
    check(get(*q, "m2_pitch") == 7 && get(*q, "m1_b1_detune") == 123 &&
              get(*q, "rack_order") == get(*p, "rack_order"),
          "chain restoration");
    recipe.deleteFile();
    recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                 .getNonexistentChildFile("anks-module", ".anksmod");
    check(p->saveRecipe(recipe, true, 1) && q->loadRecipe(recipe, true, 3), "module preset remap");
    check(get(*q, "m4_type") == 4 && get(*q, "m4_pitch") == 7,
          "module preset did not target selected instance");
    recipe.replaceWithText(
        "<ANKS_RECIPE schema=\"1\" kind=\"module\"><PARAM id=\"pitch\" value=\"9999\"/></ANKS_RECIPE>");
    check(!q->loadRecipe(recipe, true, 3) && get(*q, "m4_pitch") == 7, "bad recipe partially applied");
    recipe.deleteFile();
    juce::MemoryBlock rackState;
    q->getStateInformation(rackState);
    p->setStateInformation(rackState.getData(), int(rackState.getSize()));
    check(get(*p, "m4_type") == 4 && get(*p, "m4_pitch") == 7 && get(*p, "rack_on") == 1,
          "rack state roundtrip");
    q->convertLegacy();
    check(get(*q, "rack_on") == 1 && get(*q, "m1_type") == 1 &&
              std::abs(get(*q, "m1_b1_brightness") - get(*q, "a_brightness")) < 1e-6,
          "classic conversion");
    {
        set(*q, "m1_link", 1);
        std::unique_ptr<juce::AudioProcessorEditor> editor(q->createEditor());
        auto* control = dynamic_cast<juce::Slider*>(findControl(*editor, "m1_b1_brightness"));
        check(control != nullptr, "rack body UI missing");
        check(editor->getControlParameterIndex(*control) ==
                  q->state.getParameter("m1_b1_brightness")->getParameterIndex(),
              "Ableton Configure knob identity");
        control->setValue(.432, juce::sendNotificationSync);
        check(std::abs(get(*q, "m1_b1_brightness") - .432f) < .001f &&
                  std::abs(get(*q, "m1_b2_brightness") - .432f) < .001f,
              "linked rack UI gesture");
        set(*q, "m1_link", 0);
        control->setValue(.6, juce::sendNotificationSync);
        check(std::abs(get(*q, "m1_b2_brightness") - .432f) < .001f, "independent rack UI gesture");
    }

    // Stable old parameter order: new distortion modes are appended after all V1.1 IDs.
    for (int i = 1; i <= 4; ++i) {
        auto prefix = "m" + juce::String(i) + "_";
        int index = q->state.getParameter(prefix + "type")->getParameterIndex();
        for (size_t j = 0; j < 50; ++j)
            check(q->state.getParameter(prefix + anks::rackFields[j].id)->getParameterIndex() ==
                      index + 1 + int(j),
                  "old parameter index moved");
        check(q->state.getParameter(prefix + "disto_mode")->getParameterIndex() >
                  q->state.getParameter("m4_depth")->getParameterIndex(),
              "new mode was inserted into old order");
    }
    check(loadTestSample(*q).isEmpty(), "test WAV import");
    q->getStateInformation(rackState);
    p->setStateInformation(rackState.getData(), int(rackState.getSize()));
    check(p->sampleLabel() == q->sampleLabel(), "factory source state portable");
    // Actual plugin: short notes from a host-style MIDI clip, source is a real embedded impact.
    for (int type : {4, 5, 6}) {
        check(loadTestSample(*q, 4).isEmpty(), "factory impact fixture");
        set(*q, "root", 60);
        set(*q, "rack_on", 1);
        set(*q, "seq_on", 0);
        set(*q, "output", 0);
        set(*q, "input", 0);
        set(*q, "release", .01f);
        set(*q, "rack_order", 0);
        for (int i = 1; i <= 4; ++i)
            set(*q, ("m" + juce::String(i) + "_type").toRawUTF8(), i == 1 ? float(type) : 0.f);
        set(*q, "m1_on", 1);
        set(*q, "m1_mix", 1);
        set(*q, "m1_time", .25f);
        set(*q, "m1_feedback", .3f);
        q->prepareToPlay(48000, 128);
        double late = 0, early = 0, stereo = 0;
        juce::AudioBuffer<float> block(2, 128);
        juce::MidiBuffer notes;
        for (int offset = 0; offset < 24064; offset += 128) {
            notes.clear();
            if (offset == 0)
                notes.addEvent(juce::MidiMessage::noteOn(1, 60, 1.f), 0);
            if (offset <= 960 && offset + 128 > 960)
                notes.addEvent(juce::MidiMessage::noteOff(1, 60), 960 - offset);
            q->processBlock(block, notes);
            for (int k = 0; k < 128; ++k) {
                int index = offset + k;
                double l = block.getSample(0, k), r = block.getSample(1, k);
                if (index < 960)
                    early += l * l + r * r;
                if (index >= 12000 && index < 16000)
                    late += l * l + r * r;
                stereo += std::abs(l - r);
            }
        }
        if (type == 4)
            check(early > .0001, "plugin granular silent on a short clip note");
        if (type == 5)
            check(late > .001 && early < 1e-12, "plugin delay lost after note-off or leaks dry");
        if (type == 6)
            check(stereo > .1, "plugin chorus channels identical");
    }
    // New module types pass through the real host processor and retain full state.
    for (int type : {7, 8, 9}) {
        loadTestSample(*q, 4);
        set(*q, "root", 60);
        set(*q, "rack_order", 0);
        set(*q, "rack_on", 1);
        set(*q, "seq_on", 0);
        set(*q, "sample", 0);
        set(*q, "waveform", 1);
        set(*q, "m1_type", float(type));
        set(*q, "m1_mix", 1);
        set(*q, "m1_on", 1);
        set(*q, "m1_freeze_hold", 0);
        for (int j = 2; j <= 4; ++j)
            set(*q, ("m" + juce::String(j) + "_type").toRawUTF8(), 0);
        q->prepareToPlay(48000, 128);
        juce::AudioBuffer<float> block(2, 128);
        juce::MidiBuffer notes;
        double energy = 0;
        for (int i = 0; i < 24064; i += 128) {
            notes.clear();
            if (i == 0)
                notes.addEvent(juce::MidiMessage::noteOn(1, 60, .4f), 0);
            if (i == 8192)
                set(*q, "m1_freeze_hold", 1);
            if (i == 12032)
                notes.addEvent(juce::MidiMessage::noteOff(1, 60), 0);
            q->processBlock(block, notes);
            for (int ch = 0; ch < 2; ++ch)
                for (int k = 0; k < 128; ++k) {
                    auto x = block.getSample(ch, k);
                    check(std::isfinite(x) && std::abs(x) <= .981f, "new plugin module unsafe");
                    energy += x * x;
                }
        }
        check(energy > .001, "new plugin module silent");
    }
    set(*q, "m1_type", 9);
    set(*q, "m1_sm_patch1_source", 1);
    set(*q, "m1_sm_patch1_dest", 1);
    set(*q, "m1_sm_patch1_amount", -.3f);
    q->getStateInformation(rackState);
    p->setStateInformation(rackState.getData(), int(rackState.getSize()));
    check(get(*p, "m1_type") == 9 && get(*p, "m1_sm_patch1_source") == 1 &&
              std::abs(get(*p, "m1_sm_patch1_amount") + .3f) < .001f,
          "semi patch state restoration");
    // A genuine schema-2 chain has no new controls: defaults must be supplied.
    set(*q, "m1_type", 1);
    recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                 .getNonexistentChildFile("anks-v12-chain", ".ankschain");
    check(q->saveRecipe(recipe, false), "save old chain fixture");
    {
        auto xml = juce::XmlDocument::parse(recipe);
        xml->setAttribute("schema", 2);
        strip16(*xml);
        for (auto* e = xml->getFirstChildElement(); e;) {
            auto* next = e->getNextElement();
            auto id = e->getStringAttribute("id");
            if (id.startsWith("m5_") || id.startsWith("m6_")) {
                xml->removeChildElement(e, true);
                e = next;
                continue;
            }
            for (size_t j = 51; j < anks::rackFields.size(); ++j)
                if (id.endsWith("_" + juce::String(anks::rackFields[j].id))) {
                    xml->removeChildElement(e, true);
                    break;
                }
            e = next;
        }
        check(recipe.replaceWithText(xml->toString()), "write schema2 fixture");
    }
    check(p->loadRecipe(recipe, false), "schema2 migration");
    check(get(*p, "m1_sm_patch1_source") == 2 && std::abs(get(*p, "m1_sm_patch1_amount") - .4f) < .001f,
          "schema2 defaults");
    recipe.deleteFile();
    // FM source is global, survives full state, and is preserved by chain recipes.
    set(*q, "fm_on", 1);
    set(*q, "fm_ratio", 1.414f);
    set(*q, "fm_index", 4);
    set(*q, "fm_feedback", .2f);
    set(*q, "sample", 1);
    set(*q, "rack_on", 1);
    set(*q, "seq_on", 0);
    for (int j = 1; j <= 4; ++j)
        set(*q, ("m" + juce::String(j) + "_type").toRawUTF8(), 0);
    q->prepareToPlay(48000, 128);
    juce::AudioBuffer<float> fmAudio(2, 128);
    juce::MidiBuffer fmMidi;
    double fmEnergy = 0;
    for (int i = 0; i < 24064; i += 128) {
        fmMidi.clear();
        if (i == 0)
            fmMidi.addEvent(juce::MidiMessage::noteOn(1, 60, .5f), 0);
        if (i == 12032)
            fmMidi.addEvent(juce::MidiMessage::noteOff(1, 60), 0);
        q->processBlock(fmAudio, fmMidi);
        for (int k = 0; k < 128; ++k) {
            auto v = fmAudio.getSample(0, k);
            check(std::isfinite(v) && std::abs(v) <= .981f, "FM plugin unsafe");
            fmEnergy += v * v;
        }
    }
    check(fmEnergy > .01, "FM plugin silent");
    q->getStateInformation(rackState);
    p->setStateInformation(rackState.getData(), int(rackState.getSize()));
    check(get(*p, "fm_on") == 1 && std::abs(get(*p, "fm_ratio") - 1.414f) < .002f && get(*p, "fm_index") == 4,
          "FM full state restoration");
    check(p->state.getParameter("fm_on")->getParameterIndex() >
              p->state.getParameter("m4_sm_patch2_amount")->getParameterIndex(),
          "FM controls inserted into old parameter order");
    // Preserve the actual quantized value: a 0.001f step can represent 7 as 7.00000048.
    recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                 .getNonexistentChildFile("anks-fm-chain", ".ankschain");
    check(q->saveRecipe(recipe, false), "FM chain fixture");
    set(*p, "fm_index", 7);
    const float fmIndexBefore = get(*p, "fm_index");
    check(std::abs(fmIndexBefore - 7) < .001f, "FM index fixture");
    check(p->loadRecipe(recipe, false) && get(*p, "fm_on") == 1 && get(*p, "fm_index") == fmIndexBefore,
          "chain overwrote FM source");
    recipe.deleteFile();
    {
        auto xml = juce::AudioProcessor::getXmlFromBinary(rackState.getData(), int(rackState.getSize()));
        auto tree = juce::ValueTree::fromXml(*xml);
        for (int i = tree.getNumChildren() - 1; i >= 0; --i)
            if (tree.getChild(i).getProperty("id").toString().startsWith("fm_"))
                tree.removeChild(i, nullptr);
        auto old = tree.createXml();
        juce::MemoryBlock state13;
        juce::AudioProcessor::copyXmlToBinary(*old, state13);
        p->setStateInformation(state13.getData(), int(state13.getSize()));
        check(get(*p, "fm_on") == 0 && get(*p, "fm_ratio") == 2, "pre-FM state defaults");
    }
    check(loadTestSample(*q, 0).isEmpty() && get(*q, "fm_on") == 0 && get(*q, "sample") == 1,
          "factory load did not select single WAV source");
    checkWindowLayout(*q);
    checkWindowLayout(*q, true);
    // Representative compact default editor, no long scrolling rack.
    loadTestSample(*q, 4);
    for (int i = 1; i <= 4; ++i)
        set(*q, ("m" + juce::String(i) + "_on").toRawUTF8(), 1);
    set(*q, "m1_type", 1);
    set(*q, "m2_type", 4);
    set(*q, "m3_type", 5);
    set(*q, "m4_type", 6);
    set(*q, "rack_on", 1);
    if (const char* preview = std::getenv("ANKS_UI_PREVIEW")) {
        if (std::getenv("ANKS_UI_MORPH"))
            set(*q, "source_mode", 1);
        q->setModuleType(0, 4);
        q->setModuleType(1, 1);
        q->setModuleType(2, 9);
        q->setModuleType(3, 14);
        for (int i = 4; i < 8; ++i) {
            q->setModuleType(i, 24);
            q->selectFx(i, 0, i == 4 ? 6 : i == 5 ? 5 : i == 6 ? 1 : 3);
            q->selectFx(i, 1, i == 4 ? 5 : i == 5 ? 7 : i == 6 ? 2 : 4);
        }
        if (std::getenv("ANKS_UI_LIFE")) {
            q->setModuleType(6, Module::Tape);
            q->setModuleType(7, Module::Drift);
        }
        if (std::getenv("ANKS_UI_KICK"))
            q->setModuleType(0, Module::Kick);
        if (std::getenv("ANKS_UI_CONTROL")) {
            q->setModuleType(0, Module::Control1);
            q->setModuleType(1, Module::Control2);
        }
        if (std::getenv("ANKS_UI_SUITE")) {
            q->setModuleType(0, Module::Granular);
            q->setModuleType(1, Module::Control1);
            set(*q, "m1_grain_mode", 1);
            check(q->linkControlSuite(1), "Suite preview binding");
        }
        // 1.16.0 : apercu des oscillateurs a types (A Analogique, B Table d'onde).
        if (std::getenv("ANKS_UI_OSC")) {
            set(*q, "source_mode", 1);
            set(*q, "oa_type", float(int(anks::OscType::Analogique)));
            set(*q, "ob_type", float(int(anks::OscType::TableOnde)));
        }
        for (int i = 0; i < 8; ++i) {
            auto m = q->macroInfo(i).settings;
            m.module = i;
            m.field = 1;
            q->setMacro(i, m);
        }
        std::unique_ptr<juce::AudioProcessorEditor> editor(q->createEditor());
        if (std::getenv("ANKS_UI_OSC")) {
            set(*q, "oa_type", 0);
            set(*q, "ob_type", 0);
        }
        editor->setSize(std::getenv("ANKS_UI_MINIMUM") ? 960 : modular_ui::designWidth,
                        std::getenv("ANKS_UI_MINIMUM") ? 600 : modular_ui::designHeight);
        editor->setVisible(true);
        if (std::getenv("ANKS_UI_MIXER"))
            if (auto* b = dynamic_cast<juce::Button*>(findAny(*editor, "show_mixer")))
                b->onClick();
        if (std::getenv("ANKS_UI_PRESETS"))
            if (auto* b = dynamic_cast<juce::Button*>(findAny(*editor, "preset_browser")))
                b->onClick();
        // 1.15.2 : apercu de la fenetre de dessin (macro 1, quelques pas et des notes du sequenceur).
        if (std::getenv("ANKS_UI_DRAW")) {
            auto m = q->macroInfo(0).settings;
            for (int k = 0; k < 16; ++k)
                m.drawing.value[size_t(k)] = float(.5 + .4 * std::sin(k * .6));
            m.drawing.shape = anks::performance::drawCurve;
            q->setMacro(0, m);
            auto pattern = q->sequencePattern();
            for (int k : {0, 4, 7, 10, 12})
                pattern.steps[size_t(k)].on = true;
            q->setSequencePattern(pattern);
            if (auto* b = dynamic_cast<juce::Button*>(findAny(*editor, "macro_draw_0")))
                b->onClick();
        }
        if (const char* page = std::getenv("ANKS_UI_ENGINE_PAGE"))
            if (auto* box = dynamic_cast<modular_screens::ScreenCase*>(findAny(*editor, "engine_case")))
                box->screen.showPage(juce::String(page).getIntValue());
        if (const char* page = std::getenv("ANKS_UI_WAVE_PAGE"))
            if (auto* box = dynamic_cast<modular_screens::ScreenCase*>(findAny(*editor, "files_case")))
                box->screen.showPage(juce::String(page).getIntValue());
        for (int i = 0; i < 2; ++i)
            if (auto* slot = dynamic_cast<RackSlot*>(findAny(*editor, "module_slot_" + juce::String(i))))
                slot->followScreen();
        juce::Image image(juce::Image::ARGB, editor->getWidth(), editor->getHeight(), true,
                          juce::SoftwareImageType{});
        {
            juce::Graphics g(image);
            editor->paintEntireComponent(g, true);
        }
        check(image.getPixelAt(0, 0) == juce::Colour(0xff111114),
              "software preview did not paint editor background");
        juce::File fileOut{juce::String(preview)};
        fileOut.deleteFile();
        auto stream = fileOut.createOutputStream();
        check(stream != nullptr, "preview output");
        check(juce::PNGImageFormat{}.writeImageToStream(image, *stream), "preview rendering");
        set(*q, "tone_source", 0);
        for (int i = 4; i < 8; ++i)
            q->setModuleType(i, 0);
        for (int i = 0; i < 8; ++i) {
            auto m = q->macroInfo(i).settings;
            m.module = -1;
            q->setMacro(i, m);
        }
    }
    {
        juce::MemoryBlock voices16;
        set(*q, "polyphony", 16);
        q->getStateInformation(voices16);
        set(*p, "polyphony", 8);
        p->setStateInformation(voices16.getData(), int(voices16.getSize()));
        check(get(*p, "polyphony") == 16, "explicit saved 16-voice project was changed");
    }
    // New controls must not shift any pre-1.5 parameter, including polyphony.
    for (int i = 1; i <= 6; ++i)
        for (size_t j = 74; j < anks::rackFields.size(); ++j)
            check(p->state.getParameter("m" + juce::String(i) + "_" + anks::rackFields[j].id)
                          ->getParameterIndex() > p->state.getParameter("polyphony")->getParameterIndex(),
                  "new control inserted before existing parameters");
    recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                 .getNonexistentChildFile("modular-v14", ".ankschain");
    check(p->saveRecipe(recipe, false), "save v4 fixture");
    {
        auto x = juce::XmlDocument::parse(recipe);
        x->setAttribute("schema", 4);
        strip16(*x);
        for (auto* e = x->getFirstChildElement(); e;) {
            auto* next = e->getNextElement();
            auto id = e->getStringAttribute("id");
            bool added = false;
            for (size_t j = 74; j < anks::rackFields.size(); ++j)
                added = added || id.endsWith("_" + juce::String(anks::rackFields[j].id));
            if (added)
                x->removeChildElement(e, true);
            e = next;
        }
        check(recipe.replaceWithText(x->toString()), "write v4 fixture");
    }
    set(*q, "m1_crush_dither", 1);
    set(*q, "m6_motion_depth", 1);
    check(q->loadRecipe(recipe, false), "v4 recipe rejected");
    for (int i = 1; i <= 6; ++i)
        for (size_t j = 74; j < anks::rackFields.size(); ++j) {
            auto& f = anks::rackFields[j];
            check(std::abs(get(*q, ("m" + juce::String(i) + "_" + f.id).toRawUTF8()) -
                           ((j == 134 || j == 135) ? 0.f : f.initial)) < .0011,
                  "v4 recipe inherited stale new controls");
        }
    recipe.deleteFile();
    set(*p, "m1_crush_dither", .37f);
    set(*p, "m6_motion_depth", .62f);
    p->getStateInformation(rackState);
    q->setStateInformation(rackState.getData(), int(rackState.getSize()));
    check(std::abs(get(*q, "m1_crush_dither") - .37f) < .001 &&
              std::abs(get(*q, "m6_motion_depth") - .62f) < .001,
          "new controls not saved in project");
    {
        auto xml = juce::AudioProcessor::getXmlFromBinary(rackState.getData(), int(rackState.getSize()));
        auto old = juce::ValueTree::fromXml(*xml);
        for (int i = old.getNumChildren() - 1; i >= 0; --i) {
            auto id = old.getChild(i).getProperty("id").toString();
            bool added = false;
            for (size_t j = 74; j < anks::rackFields.size(); ++j)
                added = added || id.endsWith("_" + juce::String(anks::rackFields[j].id));
            if (added)
                old.removeChild(i, nullptr);
        }
        old.setProperty("instrumentVersion", "1.4.4", nullptr);
        old.setProperty("anksSuiteSchema", 4, nullptr);
        auto oldXml = old.createXml();
        juce::MemoryBlock state144;
        juce::AudioProcessor::copyXmlToBinary(*oldXml, state144);
        q->setStateInformation(state144.getData(), int(state144.getSize()));
        check(get(*q, "m1_crush_dither") == 0 && get(*q, "m6_motion_depth") == 0,
              "old full project inherited new controls");
    }
    // Six-slot identity, complete state, old raw orders and old schema-3 chains.
    check(p->getName() == "Modular", "product name");
    check(p->state.getParameter("m5_type")->getParameterIndex() >
              p->state.getParameter("fm_amp_sustain")->getParameterIndex(),
          "new slot inserted into old indices");
    set(*p, "rack_order", 0);
    set(*p, "m5_type", 10);
    set(*p, "m6_type", 13);
    set(*p, "m6_fx_frequency", 330);
    p->swapRackSlots(0, 5);
    auto six = anks::rackOrders()[size_t(int(get(*p, "rack_order")))];
    check(six[0] == 5 && six[5] == 0, "six slot swap");
    p->getStateInformation(rackState);
    q->setStateInformation(rackState.getData(), int(rackState.getSize()));
    check(get(*q, "m6_type") == 13 && std::abs(get(*q, "m6_fx_frequency") - 330) < .01f, "six slot state");
    recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                 .getNonexistentChildFile("modular-old-chain", ".ankschain");
    set(*p, "rack_order", 7);
    check(p->saveRecipe(recipe, false), "old chain fixture");
    {
        auto x = juce::XmlDocument::parse(recipe);
        x->setAttribute("schema", 3);
        strip16(*x);
        for (auto* e = x->getFirstChildElement(); e;) {
            auto* next = e->getNextElement();
            auto id = e->getStringAttribute("id");
            if (id.startsWith("m5_") || id.startsWith("m6_") || id.contains("_fx_"))
                x->removeChildElement(e, true);
            e = next;
        }
        check(recipe.replaceWithText(x->toString()), "old chain write");
    }
    check(q->loadRecipe(recipe, false) && get(*q, "rack_order") == 7 && get(*q, "m5_type") == 0 &&
              get(*q, "m6_type") == 0,
          "old chain migration left stale E/F");
    recipe.deleteFile();
    // Eight slots, extended types, order migration, source routing and recipe remap.
    set(*p, "source_none", 1);
    set(*p, "fm_on", 0);
    p->setModuleType(0, 14);
    p->setModuleType(7, 15);
    p->setRackOrder(0);
    check(!p->moduleHasInput(0) && p->moduleHasInput(7), "plugin source routing");
    p->swapRackSlots(0, 7);
    check(anks::rackOrders()[size_t(p->rackOrderIndex())][0] == 7, "G/H drag failed");
    check(!p->moduleHasInput(7) && p->moduleHasInput(0), "source role did not follow reorder");
    p->getStateInformation(rackState);
    q->setStateInformation(rackState.getData(), int(rackState.getSize()));
    check(q->moduleType(0) == 14 && q->moduleType(7) == 15 && q->rackOrderIndex() == p->rackOrderIndex() &&
              get(*q, "source_none") == 1,
          "eight slot project restore");
    recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                 .getNonexistentChildFile("modular-eight", ".ankschain");
    check(p->saveRecipe(recipe, false), "eight chain save");
    p->setModuleType(7, 0);
    check(p->loadRecipe(recipe, false) && p->moduleType(7) == 15, "eight chain restore");
    recipe.deleteFile();
    recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                 .getNonexistentChildFile("modular-generator", ".anksmod");
    check(p->saveRecipe(recipe, true, 7) && q->loadRecipe(recipe, true, 6) && q->moduleType(6) == 15,
          "generator module remap");
    recipe.deleteFile();
    // Return the shared fixture to its legacy range for subsequent compatibility checks.
    p->setRackOrder(0);
    q->setRackOrder(0);
    for (int i = 0; i < 8; ++i) {
        p->setModuleType(i, 0);
        q->setModuleType(i, 0);
    }
    set(*p, "source_none", 0);
    set(*q, "source_none", 0);
    // Surge override, real host latency, recipes and pre-Surge state migration.
    p->setRackOrder(0);
    q->setRackOrder(0);
    set(*p, "source_none", 0);
    set(*q, "source_none", 0);
    for (int i = 0; i < 8; ++i) {
        p->setModuleType(i, 0);
        q->setModuleType(i, 0);
    }
    p->setModuleType(0, 17);
    p->setModuleType(1, 18);
    p->prepareToPlay(48000, 128);
    check(p->getLatencySamples() == 32, "Surge latency not reported");
    p->getStateInformation(rackState);
    q->setStateInformation(rackState.getData(), int(rackState.getSize()));
    q->prepareToPlay(48000, 128);
    check(q->moduleType(0) == 17 && q->moduleType(1) == 18 && q->getLatencySamples() == 32,
          "Surge project restoration");
    recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                 .getNonexistentChildFile("modular-surge", ".anksmod");
    check(p->saveRecipe(recipe, true, 0) && q->loadRecipe(recipe, true, 7) && q->moduleType(7) == 17,
          "Surge recipe remap");
    recipe.deleteFile();
    p->setModuleType(0, 14);
    p->setModuleType(1, 0);
    recipe = juce::File::getSpecialLocation(juce::File::tempDirectory)
                 .getNonexistentChildFile("modular-v16", ".ankschain");
    check(p->saveRecipe(recipe, false), "v6 fixture save");
    {
        auto xml = juce::XmlDocument::parse(recipe);
        xml->setAttribute("schema", 6);
        strip18(*xml);
        for (auto* e = xml->getFirstChildElement(); e;) {
            auto* next = e->getNextElement();
            auto id = e->getStringAttribute("id");
            if (id.endsWith("_surge_kind") || id.contains("_sg_"))
                xml->removeChildElement(e, true);
            e = next;
        }
        check(recipe.replaceWithText(xml->toString()), "v6 fixture write");
    }
    check(q->loadRecipe(recipe, false) && q->moduleType(0) == 14 && q->moduleType(7) == 0,
          "v6 chain inherited Surge override");
    recipe.deleteFile();
    for (int i = 0; i < 8; ++i) {
        p->setModuleType(i, 0);
        q->setModuleType(i, 0);
    }
    checkV18State(*p, *q);
    checkV18Editor(*p);
    // The voice budget is appended, survives projects, and defaults to 16 in older states.
    {
        ParamKnob fine(*p);
        for (auto id : {"m1_grain_size", "m1_density", "m1_position", "m1_scatter"}) {
            fine.bind(id, "Fine");
            auto* slider = dynamic_cast<juce::Slider*>(findControl(fine, id));
            check(slider != nullptr, "granular fine knob missing");
            double mid = slider->proportionOfLengthToValue(.5);
            auto* parameter = p->state.getParameter(id);
            auto range = parameter->getNormalisableRange();
            check(mid < range.start + (range.end - range.start) * .26, "granular useful range not expanded");
            check(std::abs(parameter->convertFrom0to1(.5f) - (range.start + range.end) * .5f) < 1e-4,
                  "host automation curve changed");
            double value = juce::String(id).endsWith("grain_size") ? .0234
                           : juce::String(id).endsWith("position") ? .1234
                           : juce::String(id).endsWith("density")  ? 12.34
                                                                   : .234;
            slider->setValue(value, juce::sendNotificationSync);
            check(std::abs(get(*p, id) - value) < .0011, "fine knob does not reach parameter");
        }
    }
    check(p->state.getParameter("polyphony")->getParameterIndex() >
              p->state.getParameter("m6_fx_hold")->getParameterIndex(),
          "polyphony inserted into old parameter order");
    set(*p, "polyphony", 4);
    p->getStateInformation(rackState);
    q->setStateInformation(rackState.getData(), int(rackState.getSize()));
    check(get(*q, "polyphony") == 4, "voice budget project restoration");
    {
        auto xml = juce::AudioProcessor::getXmlFromBinary(rackState.getData(), int(rackState.getSize()));
        auto tree = juce::ValueTree::fromXml(*xml);
        auto entry = tree.getChildWithProperty("id", "polyphony");
        tree.removeChild(entry, nullptr);
        auto old = tree.createXml();
        juce::MemoryBlock legacy;
        juce::AudioProcessor::copyXmlToBinary(*old, legacy);
        q->setStateInformation(legacy.getData(), int(legacy.getSize()));
        check(get(*q, "polyphony") == 16, "old project lost its 16 voice capacity");
    }
    set(*p, "seq_on", 0);
    set(*p, "polyphony", 4);
    p->prepareToPlay(48000, 128);
    {
        juce::AudioBuffer<float> audio(2, 128);
        juce::MidiBuffer notes;
        for (int i = 0; i < 12; ++i)
            notes.addEvent(juce::MidiMessage::noteOn(1, 48 + i, .1f), 0);
        p->processBlock(audio, notes);
        check(p->activeVoiceCount.load() == 4, "plugin ignored voice budget");
    }
    checkPerformanceWorkspace(*p, *q);
    checkBounce();
    checkEditableBounces();
    checkConsoleParameters();
    checkPostRacks();
    checkControlSuites();
    checkLegacyConsoleDefaults();
    checkSamplerPlaybackModes();
    checkNewCatalog(*p, *q);
    checkSimpleLine(*p, *q);
    checkTone(*p, *q);
    checkFactoryAndMixer(*p, *q);
    checkMastering();
    checkZcrIntegration();
    checkKinetaktIntegration();
    // Callback timing remains separate from the Windows all-core CPU percentage.
    p->prepareToPlay(48000, 128);
    juce::AudioBuffer<float> timed(2, 128);
    juce::MidiBuffer timedMidi;
    p->processBlock(timed, timedMidi);
    check(std::isfinite(p->audioLoad.load()) && p->audioLoad.load() >= 0 &&
              p->audioLoadPeak.load() >= p->audioLoad.load(),
          "callback timing invalid");
    std::promise<void> held, release;
    auto heldFuture = held.get_future();
    auto releaseFuture = release.get_future();
    std::thread locker([&] {
        const juce::ScopedLock lock(p->getCallbackLock());
        held.set_value();
        releaseFuture.wait();
    });
    heldFuture.wait();
    p->processBlock(timed, timedMidi);
    bool blocked = p->blockedCallbacks.load() == 1 && timed.getMagnitude(0, 128) == 0;
    release.set_value();
    locker.join();
    check(blocked, "contended callback not reported or not silent");
    std::cout
        << "PASS: actual plugin A/B/linked semantics; route edit; sample-accurate note; WAV load; full parameter+audio state restoration; external MIDI and host tempo; inert legacy patterns; file presets; V0.3 migration; stable module identities; chain/source separation; module remap; bad recipe rejection; rack state; embedded WAVs; Ableton Configure indices; host MIDI short-note effect acceptance.\n";
    return 0;
}

int main(int argc, char** argv) {
    if (argc == 3 && juce::String(argv[1]) == "--preview-arranger")
        return previewArranger(juce::File(juce::String(argv[2])));
    if (argc == 3 && juce::String(argv[1]) == "--preview-variants")
        return previewVariants(juce::File(juce::String(argv[2])));
    if (argc == 3 && juce::String(argv[1]) == "--preview-controls")
        return previewControls4(juce::File(juce::String(argv[2])));
    if (argc == 3 && juce::String(argv[1]) == "--preview-live-a")
        return previewLiveRack(juce::File(juce::String(argv[2])), false);
    if (argc == 3 && juce::String(argv[1]) == "--preview-live-b")
        return previewLiveRack(juce::File(juce::String(argv[2])), true);
    if (argc == 2 && juce::String(argv[1]) == "--bench-live")
        return modular_live_bench::run();
    if (argc == 3 && juce::String(argv[1]) == "--preview-post")
        return previewPostRack(juce::File(juce::String(argv[2])));
    if (argc == 3 && juce::String(argv[1]) == "--export-presets") {
        juce::ScopedJuceInitialiser_GUI gui;
        auto p = std::make_unique<ModularProcessor>();
        return p->exportFactoryBank(juce::File(juce::String(argv[2]))) ? 0 : 1;
    }
    try {
        return runTests();
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "FAIL: unknown plugin test exception" << std::endl;
        return 1;
    }
}
