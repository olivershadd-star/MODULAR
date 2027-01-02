#include "PluginProcessor.h"
#include "PitchDetect.h"
#include "RackEditor.h"
#include "LiveRackEditor.h"
#include "SampleIO.h"
#include <limits>
#include <chrono>
namespace {
struct AudioBlockTimer {
    ModularProcessor& processor;
    int samples;
    double rate;
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    ~AudioBlockTimer() {
        if (samples <= 0 || rate <= 0)
            return;
        double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        float load = float(seconds * rate / samples);
        processor.audioLoad.store(load, std::memory_order_relaxed);
        float peak = processor.audioLoadPeak.load(std::memory_order_relaxed);
        while (peak < load &&
               !processor.audioLoadPeak.compare_exchange_weak(peak, load, std::memory_order_relaxed)) {
        }
        if (load > 1)
            processor.lateCallbacks.fetch_add(1, std::memory_order_relaxed);
    }
};
} // namespace

#include "ArrangerRenderIO.h"

ModularProcessor::ModularProcessor(ModularProcessor* owner, bool offline)
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "ANKS3", layout(owner == nullptr)), liveOwner(owner) {
    offlineRender = offline;
    initKinetakt();
    const char* bodyIds[] = {"decay", "brightness", "position", "detune", "level", "on", "odd"};
    for (size_t i = 0; i < 2; ++i)
        for (size_t j = 0; j < 7; ++j)
            bodyPointers[i][j] = rawParameter(juce::String(i == 0 ? "a_" : "b_") + bodyIds[j]);
    const char* ids[] = {"input",    "output",    "mix",     "balance", "cutoff",
                         "drive",    "attack",    "release", "root",    "filter_on",
                         "drive_on", "bodies_on", "sample",  "loop",    "route"};
    for (size_t i = 0; i < 15; ++i)
        sharedPointers[i] = rawParameter(ids[i]);
    const char* fmIds[] = {"fm_on",         "fm_ratio",     "fm_index",       "fm_feedback",
                           "fm_mod_attack", "fm_mod_decay", "fm_mod_sustain", "fm_mod_release",
                           "fm_velocity",   "fm_amp_decay", "fm_amp_sustain"};
    for (size_t i = 0; i < fmPointers.size(); ++i)
        fmPointers[i] = rawParameter(fmIds[i]);
    polyphonyPointer = rawParameter("polyphony");
    rackEnabled = rawParameter("rack_on");
    rackOrder = rawParameter("rack_order");
    wavePointer = rawParameter("waveform");
    noSourcePointer = rawParameter("source_none");
    waveLevelPointer = rawParameter("wave_level");
    sourceExclusive = rawParameter("source_exclusive");
    rackOrder8 = rawParameter("rack_order8");
    stereoPointer = rawParameter("source_stereo");
    for (size_t i = 0; i < anks::rackSlotCount; ++i) {
        auto prefix = "m" + juce::String(int(i + 1)) + "_";
        rackTypes[i] = rawParameter(prefix + "type");
        rackKinds[i] = rawParameter(prefix + "kind");
        surgeKinds[i] = rawParameter(prefix + "surge_kind");
        for (size_t j = 0; j < anks::rackFields.size(); ++j)
            rackPointers[i][j] = rawParameter(prefix + anks::rackFields[j].id);
    }

    const char* sourceIds[] = {"source_mode", "osc_morph", "osc_tune", "osc_phase"};
    for (size_t i = 0; i < 4; ++i)
        sourcePointers[i] = rawParameter(sourceIds[i]);
    for (size_t i = 0; i < anks::rackSlotCount; ++i) {
        auto pre = "m" + juce::String(int(i + 1)) + "_";
        lightKinds[i] = rawParameter(pre + "light_kind");
        for (size_t j = 0; j < anks::lightFields.size(); ++j)
            lightPointers[i][j] = rawParameter(pre + anks::lightFields[j].id);
        lifeKinds[i] = rawParameter(pre + "life_kind");
        for (size_t j = 0; j < anks::lifeFields.size(); ++j)
            lifePointers[i][j] = rawParameter(pre + anks::lifeFields[j].id);
    }
    const char* lid[] = {"line_play", "line_bpm"};
    for (size_t i = 0; i < 2; ++i)
        lineParams[i] = rawParameter(lid[i]);
    zcrEnabled = rawParameter("zcr_source");
    zcrPreset = rawParameter("zcr_preset");
    toneEnabled = rawParameter("tone_source");
    tonePresetPointer = rawParameter("tone_preset");
    engine.setVoiceSources(toneBank.pointers());
    for (int i = 0; i < macroCount; ++i)
        macroPointers[size_t(i)] = rawParameter("macro" + juce::String(i + 1));
    for (size_t i = 0; i < anks::chassisFieldCount; ++i)
        chassisPointers[i] = rawParameter(anks::chassisFields[i].id);
    for (int slot = 0; slot < 2; ++slot)
        for (int t = 1; t < anks::oscTypeCount; ++t)
            for (int k = 0; k < anks::oscKnobCount; ++k)
                oscPointers[size_t(slot)][size_t(t)][size_t(k)] =
                    rawParameter(oscKnobId(slot, anks::OscType(t), k));
    reloadUserTable();
    for (int i = 0; i < slotCount; ++i) {
        auto n = juce::String(i + 1);
        const char* keys[] = {"fx_kind", "aw_a_kind", "aw_b_kind", "aw_a_on", "aw_b_on", "aw_reverse",
                              "aw_a1",   "aw_a2",     "aw_a3",     "aw_a4",   "aw_a5",   "aw_b1",
                              "aw_b2",   "aw_b3",     "aw_b4",     "aw_b5"};
        for (int j = 0; j < 16; ++j)
            fxPointers[i][j] = rawParameter("m" + n + "_" + keys[j]);
    }
    for (int i = 0; i < loopCount; ++i) {
        auto pre = "loop" + juce::String(i + 1);
        loopMute[size_t(i)] = rawParameter(pre + "_mute");
        loopSolo[size_t(i)] = rawParameter(pre + "_solo");
        loopPlay[size_t(i)] = rawParameter(pre + "_play");
        loopVolume[size_t(i)] = rawParameter(pre + "_level");
    }
    loopLevel = rawParameter("loop_level");
    for (int i = 0; i < loopCount; ++i)
        loopPan[size_t(i)] = rawParameter("loop" + juce::String(i + 1) + "_pan");
    mixSynthDb = rawParameter("mix_synth_db");
    mixSynthPan = rawParameter("mix_synth_pan");
    mixSynthSolo = rawParameter("mix_synth_solo");
    mixMasterDb = rawParameter("mix_master_db");
    for (size_t field = 0; field < masterPointers.size(); ++field)
        masterPointers[field] = rawParameter(modular_master::fields[field].id);
    synthMute = rawParameter("synth_mute");
    lineChoke = rawParameter("line_choke");
    initConsoleTone();
    initPostRack();
    if (!liveOwner) {
        liveBEnable = state.getRawParameterValue("live_b_enabled");
        liveBLevel = state.getRawParameterValue("live_b_level_db");
        liveBPan = state.getRawParameterValue("live_b_pan");
        liveBSequence = state.getRawParameterValue("live_b_sequence");
    }
    initTypeListeners();
    if (!offlineRender)
        startTimerHz(20);
}
void ModularProcessor::prepareToPlay(double sr, int) {
    invalidateArrangerDevice();
    bounce.abort(anks::performance::BounceCapture::Interrupted);
    synthMuted = synthMute->load() > .5f;
    synthSleeping = synthMuted;
    synthGain = synthMuted ? 0 : 1;
    activeVoiceCount.store(0);
    audioLoad.store(0);
    audioLoadPeak.store(0);
    lateCallbacks.store(0);
    blockedCallbacks.store(0);
    freePpq = 0;
    audioRate = sr;
    linePlayer.reset();
    kinetaktPlayer.reset();
    liveRead.store(liveWrite.load());
    recordRead.store(recordWrite.load());
    controllerRead.store(controllerWrite.load());
    kinetaktMacros.fill(std::numeric_limits<double>::quiet_NaN());
    lineCursor = -1;
    lineDirty = true;
    controlSeconds = 0;
    if (!liveOwner) {
        loopPlayer.prepare(sr);
        audioPostRack.prepare(sr);
        prepareConsoleTone(sr);
        synthBus.prepare(sr, mixSynthDb->load(), mixSynthPan->load());
        masterBus.prepare(sr, mixMasterDb->load(), 0);
        masterEffects.prepare(sr, readMasterSettings());
        for (auto& meter : masterMeters)
            meter.store(0);
        for (auto& peak : mixerPeaks)
            peak.store(0);
    }
    updateParameters();
    updateLatency();
    toneBank.prepare(sr);
    engine.prepare(sr);
    preparedAudio = true;
    if (!liveOwner) {
        liveBBus.prepare(sr, liveBLevel->load(), liveBPan->load());
        if (liveAlignment)
            liveAlignment = std::make_unique<anks::LiveAlignment>();
        if (liveBStorage)
            prepareLiveB(sr);
        else if (liveBEnabled())
            liveRackB();
        updateLatency();
    }
    for (int i = 0; i < slotCount; ++i)
        if (moduleType(i) == Module::FxRack)
            fxPrepared[i] = true;
}
juce::AudioProcessorEditor* ModularProcessor::createEditor() {
    return new LiveRackEditor(chassis());
}
juce::AudioProcessorValueTreeState::ParameterLayout ModularProcessor::layout(bool root) {
    modular_live::ParameterLayout l(root);
    auto add = [&](const juce::String& id, const juce::String& name, float a, float b, float step, float def,
                   float skew = 1) {
        l.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{id, 1}, name, juce::NormalisableRange<float>(a, b, step, skew), def));
    };
    auto toggle = [&](const juce::String& id, const juce::String& name, bool def) {
        l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id, 1}, name, def));
    };
    for (int i = 0; i < 2; ++i) {
        const juce::String prefix = i == 0 ? "a_" : "b_", title = i == 0 ? "Corps A " : "Corps B ";
        add(prefix + "decay", title + "resonance", 0.05f, 8, 0.01f, i == 0 ? 1.5f : 2.5f, 0.4f);
        add(prefix + "brightness", title + "brillance", 0.05f, 1, 0.001f, i == 0 ? 0.8f : 0.55f);
        add(prefix + "position", title + "position", 0.02f, 0.48f, 0.001f, i == 0 ? 0.2f : 0.31f);
        add(prefix + "detune", title + "accord cents", -1200, 1200, 0.1f, i == 0 ? 0 : 7);
        add(prefix + "level", title + "niveau dB", -24, 12, 0.1f, 0);
        toggle(prefix + "on", title + "actif", true);
        toggle(prefix + "odd", title + "impair", false);
    }
    add("input", "Entree dB", -24, 24, 0.1f, 0);
    add("output", "Sortie dB", -24, 24, 0.1f, 0);
    add("mix", "Source / corps", 0, 1, 0.001f, 0.8f);
    add("balance", "Balance A / B", 0, 1, 0.001f, 0.5f);
    add("cutoff", "Filtre Hz", 30, 18000, 1, 6000, 0.25f);
    add("drive", "Saturation dB", 0, 24, 0.1f, 6);
    add("attack", "Attaque s", 0, 1, 0.001f, 0, 0.3f);
    add("release", "Relachement s", 0.01f, 4, 0.001f, 0.3f, 0.4f);
    add("root", "Note racine MIDI", 0, 127, 1, 60);
    toggle("filter_on", "Filtre actif", false);
    toggle("drive_on", "Saturation active", false);
    toggle("bodies_on", "Bloc corps actif", true);
    toggle("sample", "Utiliser audio importe", false);
    toggle("loop", "Boucle fichier entier", false);
    l.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"route", 1}, "Trajet",
        juce::StringArray{"Filtre > Saturation > Corps", "Filtre > Corps > Saturation",
                          "Saturation > Filtre > Corps", "Saturation > Corps > Filtre",
                          "Corps > Filtre > Saturation", "Corps > Saturation > Filtre"},
        0));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"edit", 1}, "Edition A B lies",
                                                       juce::StringArray{"A", "B", "A+B lies"}, 0));
    // Inert legacy parameter slots preserve the indices of existing Live mappings.
    // None of these parameters are read by the audio callback.
    toggle("seq_on", "Seq actif", false);
    toggle("seq_run", "Seq lecture interne", false);
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"seq_clock", 1}, "Seq horloge",
                                                       juce::StringArray{"Hote", "Interne"}, 0));
    add("seq_bpm", "Seq tempo interne BPM", 30, 300, 0.1f, 120);
    add("seq_length", "Seq longueur", 1, 16, 1, 16);
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"seq_division", 1}, "Seq resolution",
                                                       juce::StringArray{"1/4", "1/8", "1/16", "1/32"}, 2));
    add("seq_channel", "Seq canal MIDI", 1, 16, 1, 1);
    const int notes[] = {36, 36, 43, 36, 39, 36, 46, 43, 36, 48, 43, 36, 39, 46, 43, 34};
    for (int i = 0; i < 16; ++i) {
        juce::String prefix = "seq_" + juce::String(i + 1).paddedLeft('0', 2) + "_",
                     title = "Seq " + juce::String(i + 1) + " ";
        toggle(prefix + "on", title + "actif", i % 2 == 0 || i == 3);
        add(prefix + "note", title + "note MIDI", 0, 127, 1, float(notes[i]));
        add(prefix + "velocity", title + "velocite", 1, 127, 1, i % 4 == 0 ? 110.f : 85.f);
        add(prefix + "gate", title + "duree %", 5, 100, 1, 60);
    }
    toggle("rack_on", "Architecture rack active", true);
    juce::StringArray orders;
    for (size_t n = 0; n < 720; ++n) {
        auto& o = anks::rackOrders()[n];
        orders.add(juce::String(o[0] + 1) + " > " + juce::String(o[1] + 1) + " > " + juce::String(o[2] + 1) +
                   " > " + juce::String(o[3] + 1) + " > " + juce::String(o[4] + 1) + " > " +
                   juce::String(o[5] + 1));
    }
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"rack_order", 1},
                                                       "Ordre instances rack", orders, 0));
    l.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"waveform", 1}, "Onde interne",
        juce::StringArray{"Impact", "Sinus", "Triangle", "Dent de scie", "Carre"}, 0));
    for (int i = 0; i < 4; ++i) {
        auto prefix = "m" + juce::String(i + 1) + "_", title = "Instance " + juce::String(i + 1) + " ";
        l.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{prefix + "type", 1}, title + "module",
            juce::StringArray{"Vide", "Double corps", "Filtre / EQ", "Saturation", "Granulaire", "Delay",
                              "Chorus", "Decalage de frequence", "Freeze spectral", "Semi-modulaire",
                              "Ring mod", "Bitcrusher", "Phaser", "Peigne / Comb"},
            i == 0 ? 1 : 0));
        for (size_t j = 0; j < 50; ++j) {
            auto& f = anks::rackFields[j];
            add(prefix + f.id, title + f.label, f.min, f.max, f.step, f.initial, f.skew);
        }
    }
    for (int i = 0; i < 4; ++i)
        add("m" + juce::String(i + 1) + "_disto_mode", "Instance " + juce::String(i + 1) + " type disto", 0,
            2, 1, 0);
    for (int i = 0; i < 4; ++i)
        for (size_t j = 51; j < 70; ++j) {
            auto& f = anks::rackFields[j];
            add("m" + juce::String(i + 1) + "_" + f.id, "Instance " + juce::String(i + 1) + " " + f.label,
                f.min, f.max, f.step, f.initial, f.skew);
        }

    add("fm_on", "Source FM active", 0.0f, 1.0f, 1.0f, 0.0f, 1.0f);
    add("fm_ratio", "FM rapport", 0.125f, 16.0f, 0.001f, 2.0f, 1.0f);
    add("fm_index", "FM intensite", 0.0f, 12.0f, 0.001f, 2.0f, 1.0f);
    add("fm_feedback", "FM feedback", 0.0f, 0.95f, 0.001f, 0.0f, 1.0f);
    add("fm_mod_attack", "FM modulation attaque s", 0.001f, 2.0f, 0.001f, 0.005f, 0.4f);
    add("fm_mod_decay", "FM modulation declin s", 0.005f, 8.0f, 0.001f, 0.6f, 0.4f);
    add("fm_mod_sustain", "FM modulation maintien", 0.0f, 1.0f, 0.001f, 0.0f, 1.0f);
    add("fm_mod_release", "FM modulation relachement s", 0.005f, 8.0f, 0.001f, 0.3f, 0.4f);
    add("fm_velocity", "FM sensibilite velocite", 0.0f, 1.0f, 0.001f, 0.5f, 1.0f);
    add("fm_amp_decay", "FM volume declin s", 0.005f, 8.0f, 0.001f, 0.5f, 0.4f);
    add("fm_amp_sustain", "FM volume maintien", 0.0f, 1.0f, 0.001f, 1.0f, 1.0f);
    for (int i = 4; i < 6; ++i) {
        auto prefix = "m" + juce::String(i + 1) + "_", title = "Instance " + juce::String(i + 1) + " ";
        l.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{prefix + "type", 1}, title + "module",
            juce::StringArray{"Vide", "Double corps", "Filtre / EQ", "Saturation", "Granulaire", "Delay",
                              "Chorus", "Decalage de frequence", "Freeze spectral", "Semi-modulaire",
                              "Ring mod", "Bitcrusher", "Phaser", "Peigne / Comb"},
            0));
        for (size_t j = 0; j < 70; ++j) {
            auto& f = anks::rackFields[j];
            add(prefix + f.id, title + f.label, f.min, f.max, f.step, f.initial, f.skew);
        }
    }
    for (int i = 0; i < 6; ++i)
        for (size_t j = 70; j < 74; ++j) {
            auto& f = anks::rackFields[j];
            add("m" + juce::String(i + 1) + "_" + f.id, "Instance " + juce::String(i + 1) + " " + f.label,
                f.min, f.max, f.step, f.initial, f.skew);
        }
    l.add(
        std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"polyphony", 1}, "Polyphonie", 1, 16, 8));
    // New controls are appended after polyphony: every pre-1.5 parameter index is stable.
    for (int i = 0; i < 6; ++i)
        for (size_t j = 74; j < 103; ++j) {
            auto& f = anks::rackFields[j];
            add("m" + juce::String(i + 1) + "_" + f.id, "Instance " + juce::String(i + 1) + " " + f.label,
                f.min, f.max, f.step, f.initial, f.skew);
        }
    // 1.6 additions follow every existing parameter; legacy ranges remain intact.
    toggle("source_none", "Aucune source externe", false);
    add("rack_order8", "Ordre huit modules (-1 ancien)", -1, 40319, 1, -1);
    for (int i = 0; i < 8; ++i) {
        auto prefix = "m" + juce::String(i + 1) + "_", title = "Instance " + juce::String(i + 1) + " ";
        if (i >= 6) {
            l.add(std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID{prefix + "type", 1}, title + "module",
                juce::StringArray{"Vide", "Double corps", "Filtre / EQ", "Saturation", "Granulaire", "Delay",
                                  "Chorus", "Decalage de frequence", "Freeze spectral", "Semi-modulaire",
                                  "Ring mod", "Bitcrusher", "Phaser", "Peigne / Comb"},
                0));
            for (size_t j = 0; j < 103; ++j) {
                auto& f = anks::rackFields[j];
                add(prefix + f.id, title + f.label, f.min, f.max, f.step, f.initial, f.skew);
            }
        }
        add(prefix + "kind", title + "type etendu (-1 ancien)", -1, 15, 1, -1);
        for (size_t j = 103; j < 113; ++j) {
            auto& f = anks::rackFields[j];
            add(prefix + f.id, title + f.label, f.min, f.max, f.step, f.initial, f.skew);
        }
    }
    for (int i = 0; i < 8; ++i) {
        auto pre = "m" + juce::String(i + 1) + "_";
        add(pre + "surge_kind", "Type Surge (-1 autre)", -1, 19, 1, -1);
        for (size_t j = 113; j < 134; ++j) {
            auto& f = anks::rackFields[j];
            add(pre + f.id, pre + f.label, f.min, f.max, f.step, f.initial, f.skew);
        }
    }
    // 1.8: append only. Old state/recipes explicitly restore compatibility defaults.
    toggle("source_stereo", "Preserver stereo WAV", true);
    for (int i = 0; i < 8; ++i)
        for (size_t j = 134; j < anks::rackFields.size(); ++j) {
            auto& f = anks::rackFields[j];
            auto pre = "m" + juce::String(i + 1) + "_";
            add(pre + f.id, "Instance " + juce::String(i + 1) + " " + f.label, f.min, f.max, f.step,
                f.initial, f.skew);
        }
    toggle("line_play", "Sequence lecture", false);
    toggle("line_host", "Ancien suivi hote (inactif)", true);
    add("line_bpm", "Sequence tempo", 20, 400, .01f, 120);
    toggle("line_fill", "Ancien Fill (inactif)", false);
    toggle("tone_source", "Source TONE experimentale", false);
    add("tone_preset", "Preset TONE essai", 0, 5, 1, 0);
    add("source_mode", "Source (-1 ancien, 0 WAV, 1 morph)", -1, 1, 1, 0);
    add("osc_morph", "Balayage des formes", 0, 1, .0001f, 0);
    add("osc_tune", "Oscillateur accord demi-tons", -24, 24, .01f, 0);
    add("osc_phase", "Oscillateur phase initiale", 0, 1, .001f, 0);
    for (int i = 1; i <= 8; ++i) {
        auto pre = "m" + juce::String(i) + "_";
        add(pre + "light_kind", "Module leger (-1 autre)", -1, 23, 1, -1);
        for (const auto& f : anks::lightFields)
            add(pre + f.id, "Instance " + juce::String(i) + " " + f.label, f.min, f.max, f.step, f.initial,
                f.skew);
    }
    for (int i = 0; i < 8; ++i) {
        auto pre = "m" + juce::String(i + 1) + "_";
        add(pre + "fx_kind", "FX rack (-1 autre)", -1, 24, 1, -1);
        add(pre + "aw_a_kind", "Effet A", 0, 8, 1, 0);
        add(pre + "aw_b_kind", "Effet B", 0, 8, 1, 0);
        toggle(pre + "aw_a_on", "A actif", true);
        toggle(pre + "aw_b_on", "B actif", true);
        toggle(pre + "aw_reverse", "Ordre B A", false);
        for (const auto& f : anks::fxFields)
            add(pre + f.id, pre + f.label, f.min, f.max, f.step, f.initial);
    }
    for (int i = 0; i < 8; ++i)
        add("macro" + juce::String(i + 1), "Macro " + juce::String(i + 1), 0, 1, .0001f, 0);
    for (int i = 0; i < 6; ++i) {
        auto pre = "loop" + juce::String(i + 1);
        toggle(pre + "_mute", "Boucle muette", false);
        toggle(pre + "_solo", "Boucle solo", false);
    }
    add("loop_level", "Niveau accompagnement dB", -36, 0, .1f, -12);
    toggle("synth_mute", "Couper le synthe (boucles seules)", false);
    // 1.12 : modules de vie DERIVE et BANDE, ajoutes en fin de liste.
    for (int i = 1; i <= 8; ++i) {
        auto pre = "m" + juce::String(i) + "_";
        add(pre + "life_kind", "Module de vie (-1 autre)", -1, 29, 1, -1);
        for (const auto& f : anks::lifeFields)
            add(pre + f.id, "Instance " + juce::String(i) + " " + f.label, f.min, f.max, f.step, f.initial,
                f.skew);
    }
    // 1.12.2 : mode Coupe du sequenceur (la note suivante coupe la source de la precedente).
    toggle("line_choke", "Sequence coupe la note precedente", false);
    // 1.13.0 : emplacements I et J, tous leurs reglages en fin de liste.
    for (int i = 8; i < slotCount; ++i)
        addSlotParameters(l, i);
    // 1.14.0 : sources du chassis (oscillateur B, bruit, sous-oscillateur, wave, enveloppe, pre-ecoute).
    // 1.16.0 : les reglages du chassis ajoutes en 1.16 viennent en fin de liste (plus bas).
    for (size_t i = 0; i < size_t(anks::oa_type); ++i) {
        const auto& f = anks::chassisFields[i];
        add(f.id, f.label, f.min, f.max, f.step, f.initial, f.skew);
    }
    // 1.15.2 : pistes de boucles 7 a 16, puis Play / Stop des 16 pistes (allume au depart).
    for (int i = 6; i < loopCount; ++i) {
        auto pre = "loop" + juce::String(i + 1);
        toggle(pre + "_mute", "Boucle muette", false);
        toggle(pre + "_solo", "Boucle solo", false);
    }
    for (int i = 0; i < loopCount; ++i)
        toggle("loop" + juce::String(i + 1) + "_play", "Boucle " + juce::String(i + 1) + " lecture", true);
    // 1.16.0 : chassis (types, page Base, page Melange, Figer), valeurs d'un nouveau projet.
    for (size_t i = size_t(anks::oa_type); i < anks::chassisFieldCount; ++i) {
        const auto& f = anks::chassisFields[i];
        add(f.id, f.label, f.min, f.max, f.step, anks::newProjectValue(i), f.skew);
    }
    // 1.16.0 : les 16 reglages de chaque type d'oscillateur, pour A puis pour B. Les types de la 1.16.1
    // viennent apres tous ceux de la 1.16.0, pour que les reglages deja automatises gardent leur place.
    const std::pair<int, int> passes[] = {{1, anks::oscFirstPass2},
                                          {anks::oscFirstPass2, anks::oscTypeCount}};
    for (auto [first, last] : passes)
        for (int slot = 0; slot < 2; ++slot)
            for (int t = first; t < last; ++t) {
                const auto& knobs = *anks::oscKnobs(anks::OscType(t));
                const auto prefix = juce::String(slot == 0 ? "Oscillateur A " : "Oscillateur B ") +
                                    juce::String::fromUTF8(anks::oscInfo(anks::OscType(t)).name) + " ";
                for (int k = 0; k < anks::oscKnobCount; ++k) {
                    const auto& f = knobs[size_t(k)];
                    add(oscKnobId(slot, anks::OscType(t), k), prefix + juce::String::fromUTF8(f.label), f.min,
                        f.max, f.step, f.initial, f.skew);
                }
            }
    // 1.16.2 : niveau de la wave a cote des oscillateurs, volume des 16 pistes. (Play / Stop des oscillateurs
    // = le choix Source : 1 = oscillateurs, 0 = wave.)
    add("wave_level", "Niveau wave avec les oscillateurs dB", anks::offDb, 6, .1f, 0);
    for (int i = 0; i < loopCount; ++i)
        add("loop" + juce::String(i + 1) + "_level", "Boucle " + juce::String(i + 1) + " volume dB",
            anks::offDb, 6, .1f, 0);
    for (int i = 0; i < loopCount; ++i)
        add("loop" + juce::String(i + 1) + "_pan", "Boucle balance stereo", -1, 1, .001f, 0);
    add("mix_synth_db", "Mixage synthe volume dB", -60, 6, .1f, 0);
    add("mix_synth_pan", "Mixage synthe balance stereo", -1, 1, .001f, 0);
    toggle("mix_synth_solo", "Mixage synthe solo", false);
    add("mix_master_db", "Mixage master volume dB", -60, 6, .1f, 0);
    toggle("source_exclusive", "Source WAV ou oscillateurs", false);
    for (const auto& field : modular_master::fields)
        if (field.toggle)
            toggle(field.id, field.name, field.initial > .5f);
        else
            add(field.id, field.name, field.minimum, field.maximum, field.step, field.initial);
    toggle("zcr_source", "Source ZCR", false);
    add("zcr_preset", "ZCR preset", 0, mcr7::zcrPresetCount - 1, 1, 0);
    const char* toneNames[] = {"Gain entree", "Grave", "Medium", "Aigu"};
    for (int lane = 0; lane < 18; ++lane)
        for (int field = 0; field < 4; ++field)
            add(consoleParameterId(lane, field), "Console " + juce::String(lane) + " " + toneNames[field],
                field == 0 ? -24.f : -12.f, field == 0 ? 24.f : 12.f, .1f, 0);
    for (int i = 1; i <= loopCount; ++i)
        l.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{"loop" + juce::String(i) + "_sequence_mode", 1},
            "Lecture piste " + juce::String(i),
            juce::StringArray{"Auto (ancien)", "Continue", "Redeclenchement", "Tenue"}, 0));
    for (int i = 0; i < anks::post::Count; ++i) {
        const auto& f = anks::post::fields[size_t(i)];
        add(postRackParameterId(i), "Piste 1 aval " + juce::String(f.label),
            f.min, f.max, f.step, f.initial, f.skew);
    }
    // Frozen 1.16.14 boundary. New A controls must be added after finishLiveParameters().
    l.finishLiveParameters();
    for (int i = 8; i < macroCount; ++i)
        add(macroParameterId(i), "Macro " + juce::String(i + 1), 0, 1, .0001f, 0);
    return l.release();
}
juce::String ModularProcessor::oscKnobId(int slot, anks::OscType type, int knob) {
    return juce::String(slot == 0 ? "oa_" : "ob_") + anks::oscInfo(type).key + "_" +
           juce::String(knob + 1).paddedLeft('0', 2);
}
// Tous les reglages d'un emplacement ajoute en 1.13.0 (I, J), memes noms et plages que A a H.
void ModularProcessor::addSlotParameters(modular_live::ParameterLayout& l, int i) {
    auto add = [&](const juce::String& id, const juce::String& name, float a, float b, float step, float def,
                   float skew = 1) {
        l.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{id, 1}, name, juce::NormalisableRange<float>(a, b, step, skew), def));
    };
    auto toggle = [&](const juce::String& id, const juce::String& name, bool def) {
        l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id, 1}, name, def));
    };
    auto pre = "m" + juce::String(i + 1) + "_", title = "Instance " + juce::String(i + 1) + " ";
    l.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{pre + "type", 1}, title + "module",
        juce::StringArray{"Vide", "Double corps", "Filtre / EQ", "Saturation", "Granulaire", "Delay",
                          "Chorus", "Decalage de frequence", "Freeze spectral", "Semi-modulaire", "Ring mod",
                          "Bitcrusher", "Phaser", "Peigne / Comb"},
        0));
    for (const auto& f : anks::rackFields)
        add(pre + f.id, title + f.label, f.min, f.max, f.step, f.initial, f.skew);
    add(pre + "kind", title + "type etendu (-1 ancien)", -1, 15, 1, -1);
    add(pre + "surge_kind", "Type Surge (-1 autre)", -1, 19, 1, -1);
    add(pre + "light_kind", "Module leger (-1 autre)", -1, 23, 1, -1);
    for (const auto& f : anks::lightFields)
        add(pre + f.id, title + f.label, f.min, f.max, f.step, f.initial, f.skew);
    add(pre + "fx_kind", "FX rack (-1 autre)", -1, 24, 1, -1);
    add(pre + "aw_a_kind", "Effet A", 0, 8, 1, 0);
    add(pre + "aw_b_kind", "Effet B", 0, 8, 1, 0);
    toggle(pre + "aw_a_on", "A actif", true);
    toggle(pre + "aw_b_on", "B actif", true);
    toggle(pre + "aw_reverse", "Ordre B A", false);
    for (const auto& f : anks::fxFields)
        add(pre + f.id, pre + f.label, f.min, f.max, f.step, f.initial);
    add(pre + "life_kind", "Module de vie (-1 autre)", -1, 29, 1, -1);
    for (const auto& f : anks::lifeFields)
        add(pre + f.id, title + f.label, f.min, f.max, f.step, f.initial, f.skew);
}
void ModularProcessor::updateParameters() {
    readRack();
    auto& p = engine.parameters;
    p.toneSource = toneEnabled->load() > .5f;
    p.tonePreset = int(tonePresetPointer->load());
    p.stereoSource = stereoPointer->load() > .5f;
    p.noSource = noSourcePointer->load() > .5f;
    p.polyphony = int(std::lround(polyphonyPointer->load()));
    auto fm = [&](size_t i) {
        return fmPointers[i]->load();
    };
    p.fm.enabled = fm(0) > .5f;
    p.fm.ratio = fm(1);
    p.fm.index = fm(2);
    p.fm.feedback = fm(3);
    p.fm.modAttack = fm(4);
    p.fm.modDecay = fm(5);
    p.fm.modSustain = fm(6);
    p.fm.modRelease = fm(7);
    p.fm.velocity = fm(8);
    p.fm.ampDecay = fm(9);
    p.fm.ampSustain = fm(10);
    for (size_t i = 0; i < 2; ++i) {
        auto get = [&](size_t j) {
            return bodyPointers[i][j]->load();
        };
        auto& b = p.body[i];
        b.decay = get(0);
        b.brightness = get(1);
        b.position = get(2);
        b.detune = get(3);
        b.levelDb = get(4);
        b.enabled = get(5) > 0.5f;
        b.odd = get(6) > 0.5f;
    }
    auto get = [&](size_t j) {
        return sharedPointers[j]->load();
    };
    p.inputDb = get(0);
    p.outputDb = get(1);
    p.bodyMix = get(2);
    p.balance = get(3);
    p.cutoff = get(4);
    p.driveDb = get(5);
    p.attack = get(6);
    p.release = get(7);
    p.root = get(8);
    p.filterOn = get(9) > 0.5f;
    p.driveOn = get(10) > 0.5f;
    p.bodiesOn = get(11) > 0.5f;
    p.useSample = get(12) > 0.5f;
    p.loop = get(13) > 0.5f;
    p.route = int(get(14));
    const int sourceMode = int(sourcePointers[0]->load());
    p.morphSource = sourceMode == 1;
    // 1.16.2 : la wave chargee joue aussi a cote des oscillateurs, a son niveau (page Melange).
    p.waveMix = p.morphSource && source && sourceExclusive->load() < .5f
                    ? dbLevel(waveLevelPointer->load()) : 0;
    p.waveChosen = sourceMode == 0;
    p.oscMorph = sourcePointers[1]->load();
    p.oscTune = sourcePointers[2]->load();
    p.oscPhase = sourcePointers[3]->load();
    for (size_t i = 0; i < anks::chassisFieldCount; ++i)
        p.chassis[i] = chassisPointers[i]->load();
    // 1.16.0 : reglages du type choisi pour A et B, et Ma table.
    for (size_t slot = 0; slot < 2; ++slot) {
        const auto type = anks::oscTypeOf(p.chassis[slot == 0 ? anks::oa_type : anks::ob_type]);
        if (type != anks::OscType::Historique)
            for (size_t k = 0; k < size_t(anks::oscKnobCount); ++k)
                p.oscKnobs[slot][k] = oscPointers[slot][size_t(type)][k]->load();
    }
    p.userTable = userTable.load();
    if (sourceMode >= 0) {
        p.toneSource = false;
        p.fm.enabled = false;
        p.useSample = sourceMode == 0;
        p.noSource = sourceMode == 0 && !source;
    }
    if (zcrEnabled->load() > .5f) {
        p.toneSource = true;
        p.tonePreset = 6 + int(zcrPreset->load());
        p.morphSource = p.useSample = p.noSource = false;
        p.waveMix = 0;
        p.fm.enabled = false;
    }
}
void ModularProcessor::editBodyParameter(size_t index, float value) {
    if (index > 5)
        return;
    const char* ids[] = {"decay", "brightness", "position", "detune", "level", "odd"};
    int mode = int(state.getRawParameterValue("edit")->load());
    for (int b = 0; b < 2; ++b)
        if (mode == 2 || mode == b) {
            auto id = juce::String(b == 0 ? "a_" : "b_") + ids[index];
            auto* p = state.getParameter(id);
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(value));
            p->endChangeGesture();
        }
}
void ModularProcessor::setRouteOrder(const std::array<int, 3>& order) {
    for (size_t i = 0; i < anks::routes.size(); ++i)
        if (anks::routes[i] == order) {
            auto* p = state.getParameter("route");
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(float(i)));
            p->endChangeGesture();
            return;
        }
}
void ModularProcessor::processBlock(juce::AudioBuffer<float>& out, juce::MidiBuffer& midi) {
    AudioBlockTimer timing{*this, out.getNumSamples(), audioRate};
    juce::ScopedNoDenormals guard;
    out.clear();
    // Imports and restores never wait on the audio thread: a contended block is silent.
    const juce::ScopedTryLock lock(getCallbackLock());
    if (!lock.isLocked()) {
        blockedCallbacks.fetch_add(1, std::memory_order_relaxed);
        droppedBlock = true;
        bounce.abort(anks::performance::BounceCapture::Interrupted);
        midi.clear();
        return;
    }
    if (processArrangerAudio(out, midi))
        return;
    auto* b = liveBPublished.load(std::memory_order_acquire);
    const juce::ScopedTryLock liveLock(b ? b->getCallbackLock() : getCallbackLock());
    liveBlockReady = b && liveLock.isLocked();
    if (b && !liveBlockReady && bounceLiveRack.load() == 1)
        bounce.abort(anks::performance::BounceCapture::Interrupted);
    synthMuted = synthMute->load() > .5f;
    if (droppedBlock) {
        engine.panic();
        droppedBlock = false;
    }
    updateParameters();
    // External transport still supplies tempo to effects when the audition line is stopped.
    double bpm = 120, ppq = freePpq;
    bool playing = true;
    if (auto* playHead = getPlayHead())
        if (auto pos = playHead->getPosition()) {
            playing = pos->getIsPlaying();
            if (auto tempo = pos->getBpm())
                if (std::isfinite(*tempo) && *tempo > 0)
                    bpm = *tempo;
            if (auto beat = pos->getPpqPosition())
                if (std::isfinite(*beat))
                    ppq = *beat;
        }
    kinetaktAudio = &kinetaktExchange.read();
    if (kinetaktEnabled != kinetaktAudio->enabled) {
        engine.chokeLine(16);
        linePlayer.reset();
        kinetaktPlayer.reset();
        loopPlayer.stopSequence();
        kinetaktMacros.fill(std::numeric_limits<double>::quiet_NaN());
    }
    kinetaktEnabled = kinetaktAudio->enabled;
    const bool linePlay = lineParams[0]->load() > .5f;
    if (linePlay) {
        bpm = lineParams[1]->load();
        ppq = sequenceBeat();
        playing = true;
    }
    beginLiveBlock(midi, linePlay, bpm, sequenceBeat(), out.getNumSamples());
    const bool capturedMuted = bounceLiveRack.load() == 1 ? !liveBlockReady || b->synthMuted : synthMuted;
    bounce.block(linePlay, double(lineParams[1]->load()), sequenceBeat(), audioRate, capturedMuted);
    if (lineDirty.load()) {
        const juce::SpinLock::ScopedTryLockType guard(lineLock);
        if (guard.isLocked()) {
            lineAudio = lineEdit;
            lineDirty = false;
        }
    }
    currentBpm.store(float(bpm));
    engine.parameters.rack.clockRunning = playing;
    engine.parameters.rack.bpm = bpm;
    engine.parameters.rack.ppq = ppq;
    processMacros(midi, linePlay, sequenceBeat(), out.getNumSamples(), liveBEnabled() ? -2 : 0);
    linePosition.store(linePlay ? float(sequenceBeat()) : -1.f);
    updateMixer();
    updateLiveParameters();
    prepareSequenceLoops();
    loopPlayer.clock(bpm, sequenceBeat());
    loopGain = std::pow(10., loopLevel->load() / 20.);
    freePpq += double(out.getNumSamples()) * bpm / (60 * audioRate);
    engine.beginBlock();
    int cursor = 0;
    liveBlockSamples = 0;
    kinetaktChokeOffset = -1;
    const auto& params = engine.parameters;
    const bool oneShot = params.useSample && source && !params.toneSource && !params.fm.enabled &&
                         !params.noSource && !params.loop;
    const double sourceSeconds = oneShot ? double(source->mono.size()) / source->rate : 0.;
    auto incoming = midi.begin();
    // Small chunks bound the generated event storage, including unusually large host blocks.
    for (int base = 0; base < out.getNumSamples(); base += 1024) {
        const int count = juce::jmin(1024, out.getNumSamples() - base);
        auto& events = kinetaktEvents;
        int used = 0, next = 0;
        auto sink = [&](anks::kinetakt::Event e) {
            if (used < int(events.size()))
                events[size_t(used++)] = e;
        };
        if (kinetaktEnabled) {
            kinetaktPlayer.process(*kinetaktAudio, count, audioRate, bpm, linePlay,
                                   int(std::lround(params.root)), sink);
            while (liveRead.load() != liveWrite.load() && used < int(events.size())) {
                const unsigned at = liveRead.load();
                events[size_t(used++)] = kinetaktLive[at % kinetaktLive.size()].event;
                liveRead.store(at + 1);
            }
            std::sort(events.begin(), events.begin() + used, [](const auto& a, const auto& b) {
                if (a.offset != b.offset)
                    return a.offset < b.offset;
                return a.kind == b.kind ? a.serial < b.serial : a.kind < b.kind;
            });
        } else
            linePlayer.process(lineAudio, count, audioRate, bpm, linePlay, int(std::lround(params.root)),
                               sourceSeconds, [&](anks::simple::Event e) {
                anks::kinetakt::Event event;
                event.offset = e.offset;
                event.track = anks::kinetakt::synthTrack;
                event.note = e.note;
                event.velocity = e.velocity;
                event.origin = e.origin;
                event.kind = e.velocity ? anks::kinetakt::Kind::On : anks::kinetakt::Kind::Off;
                sink(event);
            });
        used = collectLiveEvents(count, base, sequenceBeat() - count * bpm / (60 * audioRate),
                                 bpm, linePlay, used);
        if (liveBlockReady)
            std::sort(events.begin(), events.begin() + used, [](const auto& a, const auto& b) {
                if (a.offset != b.offset)
                    return a.offset < b.offset;
                return a.kind == b.kind ? a.serial < b.serial : a.kind < b.kind;
            });
        while ((incoming != midi.end() && (*incoming).samplePosition < base + count) || next < used) {
            const bool external =
                next == used ||
                (incoming != midi.end() && (*incoming).samplePosition <= base + events[size_t(next)].offset);
            const int pos =
                juce::jlimit(cursor, out.getNumSamples(),
                             external ? (*incoming).samplePosition : base + events[size_t(next)].offset);
            render(out, cursor, pos);
            cursor = pos;
            if (external) {
                kinetaktMidiBeat = sequenceBeat() - (base + count - pos) * bpm / (60 * audioRate);
                handle((*incoming).getMessage());
                ++incoming;
            } else {
                auto event = events[size_t(next++)];
                event.offset = pos;
                applySequenceEvent(event);
            }
        }
    }
    lineCursor.store(linePlay ? (kinetaktEnabled ? kinetaktPlayer.playhead(*kinetaktAudio, 15) % 16
                                                : linePlayer.currentStep()) : -1);
    if (kinetaktEnabled) {
        kinetaktSelectionSeen.store(kinetaktAudio->selection);
        kinetaktSequence.store(kinetaktPlayer.currentSequence());
        kinetaktSongPosition.store(kinetaktPlayer.currentSongPosition());
        kinetaktFinished.store(kinetaktPlayer.songFinished);
        for (int t = 0; t < 16; ++t)
            kinetaktHeads[size_t(t)].store(linePlay ? kinetaktPlayer.playhead(*kinetaktAudio, t) : -1);
    }
    while (incoming != midi.end()) {
        const int pos = juce::jlimit(cursor, out.getNumSamples(), (*incoming).samplePosition);
        render(out, cursor, pos);
        cursor = pos;
        handle((*incoming).getMessage());
        ++incoming;
    }
    render(out, cursor, out.getNumSamples());
    mixPreview(out);
    if (!offlineRender)
        finishMixer(out);
    midi.clear();
    if (liveBlockReady) {
        b->activeVoiceCount.store(b->engine.activeVoices(), std::memory_order_relaxed);
        liveVoiceCountB.store(b->engine.activeVoices(), std::memory_order_relaxed);
        b->liveRenderedSamples.fetch_add(b->liveBlockSamples, std::memory_order_relaxed);
        if (b->engine.clipped)
            clipLatch.store(true);
    }
    liveRenderedSamples.fetch_add(liveBlockSamples, std::memory_order_relaxed);
    activeVoiceCount.store(engine.activeVoices(), std::memory_order_relaxed);
    if (engine.clipped)
        clipLatch.store(true);
}
void ModularProcessor::handle(const juce::MidiMessage& m) {
    if (!liveOwner && liveBEnabled() && m.getChannel() == 2) {
        if (liveBlockReady)
            liveBPublished.load()->handle(m);
        return;
    }
    if (!liveOwner)
        recordSequenceMidi(m);
    if (!liveOwner && routeSequenceMidi(m))
        return;
    const int ch = m.getChannel();
    if (ch < 1 || ch > 16)
        return;
    if (m.isNoteOn()) {
        if (!synthMuted)
            engine.noteOn(m.getNoteNumber(), ch, m.getFloatVelocity());
    } else if (m.isNoteOff())
        engine.noteOff(m.getNoteNumber(), ch);
    else if (m.isPitchWheel())
        engine.pitchBend(ch, (m.getPitchWheelValue() - 8192) / 8192.0 *
                                 engine.parameters.chassis[anks::bend_range]);
    else if (m.isController()) {
        const juce::SpinLock::ScopedTryLockType guard(performanceLock);
        bool mapped = false;
        if (guard.isLocked())
            for (auto& lane : macros)
                if (lane.cc == m.getControllerNumber() && (lane.channel == 0 || lane.channel == ch))
                    mapped = true;
        if (!mapped)
            engine.control(ch, m.getControllerNumber(), m.getControllerValue());
    }
}
void ModularProcessor::render(juce::AudioBuffer<float>& out, int start, int end) {
    for (int i = start; i < end; ++i) {
        auto a = renderLiveA();
        auto b = renderLiveB();
        alignLivePaths(a, b);
        const auto y = mixLivePaths(a, b);
        out.setSample(0, i, float(y.left));
        out.setSample(1, i, float(y.right));
    }
}

juce::String ModularProcessor::decode(const juce::MemoryBlock& b, std::unique_ptr<anks::Sample>& s) {
    return anks::decodeSample(b, s);
}
juce::String ModularProcessor::loadSample(const juce::File& file) {
    if (!file.existsAsFile())
        return "Fichier absent.";
    if (file.getSize() > 16 * 1024 * 1024)
        return "Fichier superieur a 16 Mo.";
    juce::MemoryBlock bytes;
    if (!file.loadFileAsData(bytes))
        return "Lecture impossible.";
    const int written = anks::waveRootNote(bytes);
    auto error = loadSampleBytes(std::move(bytes), file.getFileName());
    if (error.isNotEmpty())
        return error;
    // 1.16.0 : une wave figee par MODULAR porte sa note : la racine est juste, sans detection.
    if (written >= 0) {
        rootStatus.store(1);
        putParameter("root", float(written));
    } else
        detectRoot();
    return error;
}
// 1.14.0 : la racine (note d'origine) est cherchee au chargement d'un WAV. Sans note nette, Do 3 (60).
void ModularProcessor::detectRoot() {
    std::vector<float> mono;
    double rate = 48000;
    {
        const juce::ScopedLock metadataLock(sampleStateLock);
        if (!source)
            return;
        mono = source->mono;
        rate = source->rate;
    }
    const auto found = anks::detectPitch(mono, rate);
    rootStatus.store(found.note >= 0 ? 1 : 2);
    auto* root = state.getParameter("root");
    root->beginChangeGesture();
    root->setValueNotifyingHost(root->convertTo0to1(float(found.note >= 0 ? found.note : 60)));
    root->endChangeGesture();
}
juce::String ModularProcessor::previewFile(const juce::File& file) {
    if (liveOwner)
        return liveOwner->previewFile(file);
    juce::MemoryBlock bytes;
    if (!file.existsAsFile() || file.getSize() > 16 * 1024 * 1024 || !file.loadFileAsData(bytes))
        return "Lecture impossible.";
    std::unique_ptr<anks::Sample> s;
    auto error = anks::decodeSample(bytes, s, 30);
    if (error.isNotEmpty())
        return error;
    auto buffer = std::make_unique<PreviewBuffer>();
    buffer->rate = s->rate;
    buffer->left = s->left.empty() ? s->mono : s->left;
    buffer->right = s->right.empty() ? s->mono : s->right;
    setPreview(std::move(buffer));
    return {};
}
void ModularProcessor::stopPreview() {
    if (liveOwner) {
        liveOwner->stopPreview();
        return;
    }
    setPreview(nullptr);
}
// Le son de pre-ecoute change de main sans verrou bloquant dans le calcul du son : les 4 derniers
// sons restent en memoire, le temps que le calcul du son lache l'ancien.
void ModularProcessor::setPreview(std::unique_ptr<PreviewBuffer> next) {
    auto* raw = next.get();
    {
        const juce::SpinLock::ScopedLockType guard(previewLock);
        pendingPreview = raw;
        previewSerial.fetch_add(1);
    }
    if (next) {
        std::rotate(previewKeep.rbegin(), previewKeep.rbegin() + 1, previewKeep.rend());
        previewKeep[0] = std::move(next);
    }
}
void ModularProcessor::mixPreview(juce::AudioBuffer<float>& out) {
    if (previewSerial.load() != activePreviewSerial) {
        const juce::SpinLock::ScopedTryLockType guard(previewLock);
        if (!guard.isLocked())
            return;
        activePreview = pendingPreview;
        activePreviewSerial = previewSerial.load();
        previewPosition = 0;
    }
    const auto& c = engine.parameters.chassis;
    if (!activePreview || c[anks::preview_on] < .5 || c[anks::preview_level] <= anks::offDb)
        return;
    const float gain = float(anks::dbGain(c[anks::preview_level]));
    const double step = activePreview->rate / std::max(1.0, audioRate);
    const size_t length = activePreview->left.size();
    for (int n = 0; n < out.getNumSamples() && size_t(previewPosition) + 1 < length; ++n) {
        const size_t i = size_t(previewPosition);
        const float t = float(previewPosition - double(i));
        const float l = activePreview->left[i] + (activePreview->left[i + 1] - activePreview->left[i]) * t;
        const float r = activePreview->right[i] + (activePreview->right[i + 1] - activePreview->right[i]) * t;
        out.addSample(0, n, l * gain);
        if (out.getNumChannels() > 1)
            out.addSample(1, n, r * gain);
        previewPosition += step;
    }
}
// Niveau en dB vers un gain ; tout en bas (offDb) = coupe.
double ModularProcessor::dbLevel(float db) {
    return db <= anks::offDb ? 0. : std::pow(10., double(db) / 20.);
}
juce::String ModularProcessor::loadSampleBytes(juce::MemoryBlock bytes, const juce::String& name) {
    std::unique_ptr<anks::Sample> s;
    auto error = decode(bytes, s);
    if (error.isNotEmpty())
        return error;
    {
        const juce::ScopedLock lock(getCallbackLock());
        const juce::ScopedLock metadataLock(sampleStateLock);
        interruptLiveBounce();
        engine.panic();
        source = std::move(s);
        hasWaveSource.store(source != nullptr);
        engine.sample = source.get();
        sourceBytes = std::move(bytes);
        sourceName = name;
        linePlayer.reset();
        loopPlayer.reset();
        lineCursor = -1;
    }
    state.getParameter("source_mode")
        ->setValueNotifyingHost(state.getParameter("source_mode")->convertTo0to1(0));
    putParameter("zcr_source", 0);
    state.getParameter("tone_source")->setValueNotifyingHost(0);
    state.getParameter("source_none")->setValueNotifyingHost(0);
    state.getParameter("fm_on")->setValueNotifyingHost(0);
    state.getParameter("sample")->setValueNotifyingHost(1);
    return {};
}
// 1.16.2 : Clear : la wave est videe. Les notes du synthe s'arretent ; sequenceur et boucles continuent.
void ModularProcessor::chooseZcrSource() {
    putParameter("zcr_source", 1);
}
void ModularProcessor::chooseOscillatorSource() {
    putParameter("zcr_source", 0);
    putParameter("source_exclusive", 1);
    putParameter("source_mode", 1);
}
void ModularProcessor::chooseWaveSource(bool stopOscillator) {
    if (!hasWaveSource.load() && !stopOscillator)
        return;
    putParameter("zcr_source", 0);
    putParameter("source_exclusive", 1);
    putParameter("source_mode", 0);
}
void ModularProcessor::clearSample() {
    const juce::ScopedLock lock(getCallbackLock());
    const juce::ScopedLock metadataLock(sampleStateLock);
    interruptLiveBounce();
    engine.panic();
    engine.sample = nullptr;
    source.reset();
    hasWaveSource.store(false);
    sourceBytes.reset();
    sourceName = juce::String::fromUTF8("Vide (Clear)");
}
juce::String ModularProcessor::sampleLabel() {
    const juce::ScopedLock lock(sampleStateLock);
    return sourceName;
}
void ModularProcessor::getStateInformation(juce::MemoryBlock& dest) {
    const juce::ScopedLock controlLock(controlSuiteLock);
    auto snapshot = state.copyState();
    if (liveMirror)
        liveMirror->snapshot(snapshot);
    snapshot.removeChild(snapshot.getChildWithName("LIVE_RACK_B"), nullptr);
    if (!liveOwner) {
        saveLiveHostValues(snapshot);
        auto b = saveLiveRackB();
        if (b.isValid())
            snapshot.addChild(b, -1, nullptr);
    }
    snapshot.removeChild(snapshot.getChildWithName("CONTROL_SUITES"), nullptr);
    snapshot.addChild(saveControlSuites(), -1, nullptr);
    snapshot.removeChild(snapshot.getChildWithName("MODULE_AB"), nullptr);
    snapshot.addChild(saveModuleComparisons(), -1, nullptr);
    for (int i = 0; i < macroCount; ++i)
        if ((midiVersion[size_t(i)].load() != midiApplied[size_t(i)].load()))
            snapshot.getChildWithProperty("id", "macro" + juce::String(i + 1))
                .setProperty("value", midiValues[size_t(i)].load(), nullptr);
    auto oldLine = snapshot.getChildWithName("LINE_SEQUENCE");
    if (oldLine.isValid())
        snapshot.removeChild(oldLine, nullptr);
    auto simple = snapshot.getChildWithName("SIMPLE_SEQUENCE");
    if (simple.isValid())
        snapshot.removeChild(simple, nullptr);
    snapshot.addChild(saveLine(), -1, nullptr);
    snapshot.removeChild(snapshot.getChildWithName("KINETAKT"), nullptr);
    snapshot.addChild(saveKinetakt(), -1, nullptr);
    auto perf = snapshot.getChildWithName("PERFORMANCE");
    if (perf.isValid())
        snapshot.removeChild(perf, nullptr);
    snapshot.addChild(savePerformance(!liveOwner), -1, nullptr);
    snapshot.setProperty("anksSuiteSchema", 15, nullptr);
    snapshot.setProperty("instrumentVersion", "1.15.0", nullptr);
    {
        juce::StringArray ids;
        for (int id : rackChain())
            ids.add(juce::String(id));
        snapshot.setProperty("rackChain", ids.joinIntoString(","), nullptr);
    }
    {
        const juce::ScopedLock lock(sampleStateLock);
        snapshot.setProperty("sourceName", sourceName, nullptr);
        snapshot.setProperty("audioBase64",
                             sourceBytes.getSize() > 0 ? sourceBytes.toBase64Encoding() : juce::String{},
                             nullptr);
    }
    snapshot.removeChild(snapshot.getChildWithName("ARRANGER"), nullptr);
    snapshot.removeChild(snapshot.getChildWithName("VARIANTS"), nullptr);
    if (!liveOwner && !capturingVariant && variants.enabled())
        snapshot.addChild(saveVariants(snapshot), -1, nullptr);
    if (!liveOwner && !capturingVariant && !arrangement.blocks.empty())
        snapshot.addChild(arrangement.encode(), -1, nullptr);
    auto xml = snapshot.createXml();
    copyXmlToBinary(*xml, dest);
}
void ModularProcessor::setStateInformation(const void* data, int size) {
    restoreState(data, size);
}
// 1.16.0 : un ancien projet n'a pas les reglages du chassis 1.16 ; il prend les valeurs d'avant (melange
// d'avant, sous-oscillateur carre), et sa sync tout-ou-rien devient la sync dosee a fond.
static bool legacyValue(const juce::ValueTree&, const juce::String& id) {
    if (id == "wave_level")
        return true;
    for (size_t i = size_t(anks::oa_type); i < anks::chassisFieldCount; ++i)
        if (id == anks::chassisFields[i].id)
            return true;
    return false;
}
static float legacyChassis(const juce::ValueTree& tree, const juce::String& id) {
    // 1.16.2 : avant, la wave ne s'ajoutait pas aux oscillateurs.
    if (id == "wave_level")
        return float(anks::offDb);
    if (id == "oa_type" || id == "ob_type")
        return 0;
    if (id == "sync_amount")
        return float(tree.getChildWithProperty("id", "osc_sync").getProperty("value", 0)) > .5f ? 1.f : 0.f;
    for (size_t i = size_t(anks::oa_type); i < anks::chassisFieldCount; ++i)
        if (id == anks::chassisFields[i].id)
            return anks::chassisFields[i].initial;
    return 0;
}
bool ModularProcessor::restoreState(const void* data, int size, bool instrumentOnly, int previewTrack) {
    const juce::ScopedLock controlLock(controlSuiteLock);
    if (previewTrack < -1 || previewTrack >= audioTrackCount)
        return false;
    // Limit allocations from corrupt host state before parsing.
    if (size <= 0 || size > 320 * 1024 * 1024)
        return false;
    auto xml = getXmlFromBinary(data, size);
    if (!xml || !xml->hasTagName("ANKS3"))
        return false;
    auto tree = juce::ValueTree::fromXml(*xml);
    modular_variants::Bank restoredVariants;
    const auto variantTree = tree.getChildWithName("VARIANTS");
    if (!instrumentOnly && !liveOwner && !recallingVariant
        && !modular_variants::Bank::decode(variantTree, restoredVariants))
        return false;
    tree.removeChild(variantTree, nullptr);
    modular_arranger::Document restoredArrangement;
    const auto arrangerTree = tree.getChildWithName("ARRANGER");
    if (!instrumentOnly && !liveOwner && !recallingVariant
        && (!modular_arranger::Document::decode(arrangerTree, restoredArrangement)
            || !arrangerReferencesValid(restoredArrangement, restoredVariants)))
        return false;
    tree.removeChild(arrangerTree, nullptr);
    std::unique_ptr<ModularProcessor> stagedLive;
    std::shared_ptr<ModularProcessor> retiredLive;
    const bool replaceLive = !liveOwner && !instrumentOnly;
    auto liveTree = tree.getChildWithName("LIVE_RACK_B");
    if (liveOwner && liveTree.isValid())
        return false;
    if (replaceLive && !stageLiveRackB(liveTree, stagedLive))
        return false;
    tree.removeChild(liveTree, nullptr);
    if (stagedLive && !liveAlignment)
        liveAlignment = std::make_unique<anks::LiveAlignment>();
    std::array<ModuleCompare, slotCount> restoredComparisons{};
    if (!readModuleComparisons(tree.getChildWithName("MODULE_AB"), restoredComparisons))
        return false;
    modular_control::SuiteModel restoredControls;
    if (!decodeControlSuites(tree.getChildWithName("CONTROL_SUITES"), restoredControls))
        return false;
    juce::MemoryBlock bytes;
    std::unique_ptr<anks::Sample> s;
    const auto encoded = tree.getProperty("audioBase64").toString();
    if (encoded.isNotEmpty() &&
        (!bytes.fromBase64Encoding(encoded) || (bytes.getSize() > 0 && decode(bytes, s).isNotEmpty())))
        return false;
    // Append missing new parameters; a legacy state always retains the classic motor.
    for (auto* param : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
            if (!tree.getChildWithProperty("id", ranged->paramID).isValid()) {
                juce::ValueTree v("PARAM");
                v.setProperty("id", ranged->paramID, nullptr);
                v.setProperty("value",
                              legacyValue(tree, ranged->paramID) ? legacyChassis(tree, ranged->paramID)
                              : (ranged->paramID == "source_stereo" || ranged->paramID.endsWith("_dsp_v2") ||
                                 ranged->paramID.endsWith("_grain_mode"))
                                  ? 0.f
                              : ranged->paramID == "source_mode" ? -1.f
                              : ranged->paramID == "rack_on"     ? 0.f
                              : ranged->paramID == "polyphony"
                                  ? 16.f
                                  : ranged->convertFrom0to1(ranged->getDefaultValue()),
                              nullptr);
                tree.addChild(v, -1, nullptr);
            }
    auto restoredSequence = std::make_unique<anks::kinetakt::Project>();
    if (!instrumentOnly && !readKinetakt(tree.getChildWithName("KINETAKT"), *restoredSequence))
        return false;
    if (instrumentOnly)
        preserveAccompaniment(tree);
    const auto simple = tree.getChildWithName("SIMPLE_SEQUENCE");
    if (!instrumentOnly && !simple.isValid()) {
        auto play = tree.getChildWithProperty("id", "line_play");
        play.setProperty("value", 0.f, nullptr);
    }
    auto oldLine = tree.getChildWithName("LINE_SEQUENCE");
    if (oldLine.isValid())
        tree.removeChild(oldLine, nullptr);
    if (!restorePerformance(tree.getChildWithName("PERFORMANCE"),
                            double(tree.getChildWithProperty("id", "line_bpm").getProperty("value", 120)),
                            instrumentOnly || liveOwner != nullptr, instrumentOnly))
        return false;
    const juce::ScopedLock lock(getCallbackLock());
    const juce::ScopedLock metadataLock(sampleStateLock);
    if (instrumentOnly || liveOwner)
        interruptLiveBounce();
    else
        bounce.abort(anks::performance::BounceCapture::Interrupted);
    engine.panic();
    source = std::move(s);
    hasWaveSource.store(source != nullptr);
    engine.sample = source.get();
    if (!instrumentOnly)
        freePpq = 0;
    sourceBytes = std::move(bytes);
    sourceName = tree.getProperty("sourceName", "Importer un WAV pour commencer").toString();
    tree.removeProperty("audioBase64", nullptr);
    tree.removeProperty("sourceName", nullptr);
    const auto savedChain = tree.getProperty("rackChain").toString();
    tree.removeProperty("rackChain", nullptr);
    if (liveMirror)
        liveMirror->restoring.store(true);
    state.replaceState(tree);
    if (liveMirror)
        liveMirror->restoring.store(false);
    if (replaceLive) {
        liveBPublished.store(nullptr, std::memory_order_release);
        retiredLive = std::atomic_exchange(&liveBStorage,
                                           std::shared_ptr<ModularProcessor>(std::move(stagedLive)));
        if (retiredLive) {
            retiredLive->stopTimer();
            retiredLive->liveMirror->suspended.store(true);
        }
        liveVoiceCountB.store(0);
        if (!liveBStorage && editingLiveRack.load() == 1) {
            editingLiveRack.store(0);
            bounceEditing.store(-1);
        }
        if (liveBStorage) {
            liveBStorage->liveMirror->suspended.store(false);
            liveBStorage->liveMirror->sync();
            liveBStorage->acceptInstanceEpochs();
            liveBStorage->bindRestoredMacros();
            if (!offlineRender)
                liveBStorage->startTimerHz(20);
            if (preparedAudio)
                liveBPublished.store(liveBStorage.get(), std::memory_order_release);
        }
    }
    moduleComparisons = std::move(restoredComparisons);
    controlSuites = std::move(restoredControls);
    acceptInstanceEpochs();
    refreshControlInstances();
    bindRestoredMacros();
    restoreChain(savedChain);
    convertDrift();
    if (!instrumentOnly) {
        kinetakt.modularRestore(anks::kinetakt::Project{});
        restoreLine(simple);
        if (bounceEditing.load() < 0)
            restoredSequence->synthRecall.enabled = false;
        kinetakt.modularRestore(*restoredSequence);
        kinetaktPlayer.reset();
        liveRead.store(liveWrite.load());
        recordRead.store(recordWrite.load());
        controllerRead.store(controllerWrite.load());
        linePlayer.reset();
        loopPlayer.stopSequence();
        kinetaktMacros.fill(std::numeric_limits<double>::quiet_NaN());
        masterEffects.prepare(audioRate, readMasterSettings());
    }
    prepareFxBanks();
    if (!instrumentOnly || previewTrack == 0)
        audioPostRack.reset();
    if (!liveOwner && !instrumentOnly)
        liveEditorFocus.store(bounceEditing.load() >= 0 ? editingLiveRack.load() : 0);
    if (!instrumentOnly && !liveOwner && !recallingVariant)
        variants = std::move(restoredVariants);
    if (!instrumentOnly && !liveOwner && !recallingVariant) {
        resetArrangerPlayback();
        arrangement = std::move(restoredArrangement);
        arrangementHistory = {};
    }
    if (previewTrack >= 0) {
        editingLiveRack.store(0);
        bounceEditing.store(previewTrack);
        putParameter("synth_mute", 0);
    }
    return true;
}
bool ModularProcessor::savePreset(const juce::File& file) {
    if (liveOwner)
        return liveOwner->savePreset(file);
    juce::MemoryBlock data;
    getStateInformation(data);
    return file.replaceWithData(data.getData(), data.getSize());
}
bool ModularProcessor::loadPreset(const juce::File& file) {
    if (liveOwner)
        return liveOwner->loadPreset(file);
    if (file.getSize() > 320 * 1024 * 1024)
        return false;
    juce::MemoryBlock data;
    if (!file.loadFileAsData(data))
        return false;
    return restoreState(data.getData(), int(data.getSize()));
}
#ifndef ANKS_MPLUS // l'edition Maschine+ fournit sa propre enveloppe (MPlusProcessor.cpp)
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    auto* modular = new ModularProcessor;
    modular->giveOwnLife();
    return modular;
}
#endif

void ModularProcessor::readRack() {
    auto& r = engine.parameters.rack;
    r.enabled = rackEnabled->load() > .5f;
    r.order = rackOrderIndex();
    r.customChain = true;
    r.chain = rackChain();
    engine.parameters.waveform = int(wavePointer->load());
    for (size_t i = 0; i < anks::rackSlotCount; ++i) {
        auto& p = r.modules[i];
        p.type = moduleType(int(i));
        if (p.type == Module::FxRack) {
            auto& f = fxPointers[i];
            p.fx.kind = {int(f[1]->load()), int(f[2]->load())};
            p.fx.on = {f[3]->load() > .5f, f[4]->load() > .5f};
            p.fx.reverse = f[5]->load() > .5f;
            for (int side = 0; side < 2; ++side)
                for (int n = 0; n < 5; ++n)
                    p.fx.value[side][n] = f[size_t(6 + side * 5 + n)]->load();
        }
        if (anks::isLight(p.type))
            for (size_t j = 0; j < anks::lightFields.size(); ++j)
                if (anks::lightFields[j].group == p.type)
                    p.light.v[j] = lightPointers[i][j]->load();
        if (anks::isLife(p.type))
            for (size_t j = 0; j < anks::lifeFields.size(); ++j)
                if (anks::lifeFields[j].group == p.type)
                    p.life.v[j] = lifePointers[i][j]->load();
        auto v = [&](size_t n) {
            return rackPointers[i][n]->load();
        };
        p.on = v(0) > .5f;
        p.fxFrequency = v(70);
        p.fxFeedback = v(71);
        p.fxBits = v(72);
        p.fxHold = v(73);
        p.fineHz = v(74);
        p.color = v(75);
        p.motionRate = v(76);
        p.motionDepth = v(77);
        p.ringShape = int(v(78));
        p.ringOffset = v(79);
        p.crushJitter = v(80);
        p.crushDither = v(81);
        p.crushDrive = v(82);
        p.filterMorph = v(83);
        p.filterFollow = v(84);
        p.eqShift = v(85);
        p.eqWidth = v(86);
        p.distoBias = v(87);
        p.distoAsym = v(88);
        p.inputHighpass = v(89);
        p.grainSoftness = v(90);
        p.delaySpread = v(91);
        p.delaySaturation = v(92);
        p.chorusDelay = v(93);
        p.chorusWidth = v(94);
        p.chorusBalance = v(95);
        p.chorusFeedback = v(96);
        p.phaserSpread = v(97);
        p.phaserStereo = v(98);
        p.freezeAttack = v(99);
        p.freezeRelease = v(100);
        p.freezeHighpass = v(101);
        p.shiftFeedback = v(102);
        p.genTune = v(103);
        p.genRatio = v(104);
        p.genIndex = v(105);
        p.genFeedback = v(106);
        p.genDecay = v(107);
        p.genSustain = v(108);
        p.wtPosition = v(109);
        p.wtRate = v(110);
        p.wtDepth = v(111);
        p.wtColor = v(112);
        p.sgThreshold = v(113);
        p.sgSpeed = v(114);
        p.sgPitch = v(115);
        p.sgRing = v(116);
        p.sgLow = v(117);
        p.sgHigh = v(118);
        p.sgDrive = v(119);
        p.sgShape = int(v(120));
        p.sgBias = v(121);
        p.sgAsym = v(122);
        p.sgRate = v(123);
        p.sgRotor = v(124);
        p.sgDoppler = v(125);
        p.sgTremolo = v(126);
        p.sgWidth = v(127);
        p.sgFrequency = v(128);
        p.sgOffset2 = v(129);
        p.sgOffset3 = v(130);
        p.sgFeedback = v(131);
        p.sgNoise = v(132);
        p.sgSpread = v(133);
        p.modernDsp = v(134) > .5f;
        p.grainMode = int(v(135));
        p.grainWidth = v(136);
        p.grainScan = v(137);
        p.grainReverse = v(138) > .5f;
        p.grainFreeze = v(139) > .5f;
        p.grainWindow = int(v(140));
        p.fmInputGain = v(141);
        p.fmInputTone = v(142);
        p.mix = v(1);
        p.level = v(2);
        p.balance = v(3);
        p.body[0].decay = v(5);
        p.body[0].brightness = v(6);
        p.body[0].position = v(7);
        p.body[0].detune = v(8);
        p.body[0].level = v(9);
        p.body[0].on = v(10) > .5f;
        p.body[0].odd = v(11) > .5f;
        p.body[1].decay = v(12);
        p.body[1].brightness = v(13);
        p.body[1].position = v(14);
        p.body[1].detune = v(15);
        p.body[1].level = v(16);
        p.body[1].on = v(17) > .5f;
        p.body[1].odd = v(18) > .5f;
        p.filterMode = int(v(19));
        p.cutoff = v(20);
        p.q = v(21);
        p.lfoRate = v(22);
        p.lfoDepth = v(23);
        p.lfoShape = int(v(24));
        p.lfoSync = v(25) > .5f;
        p.lfoBeats = v(26);
        p.eqFrequency[0] = v(27);
        p.eqGain[0] = v(28);
        p.eqQ[0] = v(29);
        p.eqFrequency[1] = v(30);
        p.eqGain[1] = v(31);
        p.eqQ[1] = v(32);
        p.eqFrequency[2] = v(33);
        p.eqGain[2] = v(34);
        p.eqQ[2] = v(35);
        p.eqFrequency[3] = v(36);
        p.eqGain[3] = v(37);
        p.eqQ[3] = v(38);
        p.drive = v(39);
        p.tone = v(40);
        p.grainSize = v(41);
        p.density = v(42);
        p.position = v(43);
        p.scatter = v(44);
        p.pitch = v(45);
        p.time = v(46);
        p.feedback = v(47);
        p.rate = v(48);
        p.depth = v(49);
        p.distoMode = int(v(50));
        p.shiftHz = v(51);
        p.freezeHold = v(52) > .5f;
        p.smCutoff = v(53);
        p.smResonance = v(54);
        p.smDrive = v(55);
        p.smHighpass = v(56) > .5f;
        p.smAttack = v(57);
        p.smDecay = v(58);
        p.smSustain = v(59);
        p.smRelease = v(60);
        p.smDrone = v(61) > .5f;
        p.smLfoRate = v(62);
        p.smLfoShape = v(63) > .5f;
        for (size_t r = 0; r < 2; ++r) {
            p.smSource[r] = int(v(64 + r * 3));
            p.smDestination[r] = int(v(65 + r * 3));
            p.smAmount[r] = v(66 + r * 3);
        }
    }
}

void ModularProcessor::swapRackSlots(int from, int to) {
    if (from < 0 || to < 0 || from >= slotCount || to >= slotCount || from == to)
        return;
    auto chain = rackChain();
    std::swap(chain[size_t(from)], chain[size_t(to)]);
    setRackChain(chain);
}
// L'ordre suit rack_order / rack_order8 tant que ces reglages ne bougent pas (anciens projets, recettes).
void ModularProcessor::syncChain() const {
    const int index = rackOrderIndex();
    int previous = chainLegacy.load();
    if (index == previous || !chainLegacy.compare_exchange_strong(previous, index))
        return;
    auto legacy = anks::legacyChain(index);
    for (size_t i = 0; i < legacy.size(); ++i)
        chainIds[i].store(legacy[i]);
}
std::array<int, anks::rackSlotCount> ModularProcessor::rackChain() const {
    syncChain();
    std::array<int, anks::rackSlotCount> chain{};
    for (size_t i = 0; i < chain.size(); ++i)
        chain[i] = chainIds[i].load();
    return chain;
}
void ModularProcessor::setRackChain(const std::array<int, anks::rackSlotCount>& chain) {
    std::array<bool, anks::rackSlotCount> used{};
    for (int id : chain) {
        if (id < 0 || id >= slotCount || used[size_t(id)])
            return;
        used[size_t(id)] = true;
    }
    std::array<int, 8> first{
        {chain[0], chain[1], chain[2], chain[3], chain[4], chain[5], chain[6], chain[7]}};
    if (chain[8] == 8 && chain[9] == 9)
        for (size_t i = 0; i < anks::rackOrderCount; ++i)
            if (anks::rackOrders()[i] == first) {
                setRackOrder(int(i));
                return;
            }
    syncChain();
    for (size_t i = 0; i < chain.size(); ++i)
        chainIds[i].store(chain[i]);
}
void ModularProcessor::restoreChain(const juce::String& text) {
    chainLegacy.store(-1);
    syncChain();
    auto parts = juce::StringArray::fromTokens(text, ",", "");
    if (parts.size() != slotCount)
        return;
    std::array<int, anks::rackSlotCount> chain{};
    for (int i = 0; i < slotCount; ++i)
        chain[size_t(i)] = parts[i].getIntValue();
    setRackChain(chain);
}
void ModularProcessor::convertLegacy() {
    auto put = [&](juce::String id, float v) {
        auto* p = state.getParameter(id);
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(v));
        p->endChangeGesture();
    };
    for (int i = 0; i < slotCount; ++i)
        for (auto& f : anks::rackFields)
            put("m" + juce::String(i + 1) + "_" + f.id, f.initial);
    for (int i = 0; i < slotCount; ++i) {
        put("m" + juce::String(i + 1) + "_kind", -1);
        put("m" + juce::String(i + 1) + "_surge_kind", -1);
        put("m" + juce::String(i + 1) + "_light_kind", -1);
        put("m" + juce::String(i + 1) + "_life_kind", -1);
    }
    for (int i = 0; i < slotCount; ++i)
        put("m" + juce::String(i + 1) + "_type", float(i == 0 ? 1 : i == 1 ? 2 : i == 2 ? 3 : 0));
    const char* fields[] = {"decay", "brightness", "position", "detune", "level", "on", "odd"};
    for (int b = 0; b < 2; ++b)
        for (auto* f : fields)
            put("m1_b" + juce::String(b + 1) + "_" + f,
                value((juce::String(b == 0 ? "a_" : "b_") + f).toRawUTF8()));
    put("m1_mix", value("mix"));
    put("m1_balance", value("balance"));
    put("m1_on", value("bodies_on"));
    put("m2_cutoff", value("cutoff"));
    put("m2_mix", 1);
    put("m2_on", value("filter_on"));
    put("m3_drive", value("drive"));
    put("m3_tone", 18000);
    put("m3_mix", 1);
    put("m3_on", value("drive_on"));
    auto old = anks::routes[size_t(juce::jlimit(0, 5, int(value("route"))))];
    std::array<int, 8> order{{(old[0] + 1) % 3, (old[1] + 1) % 3, (old[2] + 1) % 3, 3, 4, 5, 6, 7}};
    for (size_t i = 0; i < anks::rackOrderCount; ++i)
        if (anks::rackOrders()[i] == order)
            setRackOrder(int(i));
    put("rack_on", 1);
}
// 1.15.0 : la DERIVE sort du rack. La premiere DERIVE allumee dans l'ordre de la chaine (celle que le moteur
// suivait) passe dans la page Vie du chassis avec ses 7 reglages ; toutes les DERIVE liberent leur place.
// Une macro qui la visait vise la page Vie. Rien n'est change si la page Vie est deja allumee.
void ModularProcessor::convertDrift() {
    auto put = [&](const juce::String& id, float v) {
        auto* p = state.getParameter(id);
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(v));
        p->endChangeGesture();
    };
    auto read = [&](const juce::String& id) {
        return state.getRawParameterValue(id)->load();
    };
    bool moved = read("life_on") > .5f;
    for (int id : rackChain()) {
        if (moduleType(id) != Module::Drift)
            continue;
        const auto pre = "m" + juce::String(id + 1) + "_";
        const bool takes = !moved && read(pre + "on") > .5f;
        if (takes) {
            for (int n = 0; n < 7; ++n)
                put(anks::chassisFields[size_t(anks::lr_amount + n)].id,
                    read(pre + anks::lifeFields[size_t(anks::dr_amount + n)].id));
            put("life_on", read("rack_on") > .5f ? 1.f : 0.f);
            moved = true;
        }
        {
            const juce::SpinLock::ScopedLockType guard(performanceLock);
            for (auto& m : macros)
                if (m.module == id) {
                    m.field = takes ? anks::performance::lifeToChassis(m.field) : -1;
                    m.module = m.field >= 0 ? anks::performance::engineTarget : -1;
                    m.field = std::max(1, m.field);
                }
        }
        setModuleType(id, Module::Empty);
    }
}
// Reglages enregistres dans une recette de chaine : les 10 emplacements, l'ordre, l'entree et la sortie.
bool ModularProcessor::chainParameter(const juce::String& id) {
    for (int i = 1; i <= slotCount; ++i)
        if (id.startsWith("m" + juce::String(i) + "_"))
            return true;
    return id == "rack_order8" || id == "rack_order" || id == "input" || id == "output";
}
bool ModularProcessor::saveRecipe(const juce::File& file, bool module, int identity) {
    const juce::ScopedLock controlLock(controlSuiteLock);
    if (identity < 0 || identity >= slotCount)
        return false;
    auto tree = state.copyState();
    juce::XmlElement xml("ANKS_RECIPE");
    xml.setAttribute("schema", 13);
    xml.setAttribute("kind", module ? "module" : "chain");
    auto controls = saveControlSuites();
    if (module)
        controls.setProperty("moduleSlot", identity, nullptr);
    xml.addChildElement(controls.createXml().release());
    auto comparisons = saveModuleComparisons(module ? identity : -1);
    comparisons.setProperty("moduleSlot", identity, nullptr);
    xml.addChildElement(comparisons.createXml().release());
    if (!module) {
        juce::StringArray ids;
        for (int id : rackChain())
            ids.add(juce::String(id));
        xml.setAttribute("chain", ids.joinIntoString(","));
    }
    auto prefix = "m" + juce::String(identity + 1) + "_";
    for (int i = 0; i < tree.getNumChildren(); ++i) {
        auto c = tree.getChild(i);
        auto id = c.getProperty("id").toString();
        if ((module && id.startsWith(prefix)) || (!module && chainParameter(id))) {
            auto* e = xml.createNewChildElement("PARAM");
            e->setAttribute("id", module ? id.substring(prefix.length()) : id);
            e->setAttribute("value", double(c.getProperty("value")));
        }
    }
    return file.replaceWithText(xml.toString());
}
bool ModularProcessor::loadRecipe(const juce::File& file, bool module, int identity) {
    const juce::ScopedLock controlLock(controlSuiteLock);
    if (identity < 0 || identity >= slotCount || file.getSize() > 1024 * 1024)
        return false;
    auto xml = juce::XmlDocument::parse(file);
    if (!xml || !xml->hasTagName("ANKS_RECIPE") ||
        (xml->getIntAttribute("schema") < 1 || xml->getIntAttribute("schema") > 13) ||
        xml->getStringAttribute("kind") != (module ? "module" : "chain"))
        return false;
    std::vector<std::pair<juce::RangedAudioParameter*, float>> pending;
    const auto* controlXml = xml->getChildByName("CONTROL_SUITES");
    const auto controlTree = controlXml ? juce::ValueTree::fromXml(*controlXml) : juce::ValueTree{};
    modular_control::SuiteModel validatedControls;
    if (!decodeControlSuites(controlTree, validatedControls))
        return false;
    const auto* compareXml = xml->getChildByName("MODULE_AB");
    const auto compareTree = compareXml ? juce::ValueTree::fromXml(*compareXml) : juce::ValueTree{};
    std::array<ModuleCompare, slotCount> incomingComparisons{};
    if (!readModuleComparisons(compareTree, incomingComparisons))
        return false;
    juce::StringArray seen;
    auto prefix = "m" + juce::String(identity + 1) + "_";
    for (auto* e : xml->getChildIterator()) {
        if (e == controlXml || e == compareXml)
            continue;
        auto key = e->getStringAttribute("id");
        if (seen.contains(key))
            return false;
        seen.add(key);
        auto id = module ? prefix + key : key;
        bool allowed = module ? id.startsWith(prefix) : chainParameter(id);
        auto* p = state.getParameter(id);
        double v = e->getDoubleAttribute("value", std::numeric_limits<double>::quiet_NaN());
        if (!allowed || !p || !std::isfinite(v) || v < p->getNormalisableRange().start ||
            v > p->getNormalisableRange().end)
            return false;
        pending.emplace_back(p, float(v));
    }
    // Append new controls at their defaults when loading earlier recipe schemas.
    if (xml->getIntAttribute("schema") < 4) {
        size_t first = xml->getIntAttribute("schema") == 1   ? 50
                       : xml->getIntAttribute("schema") == 2 ? 51
                                                             : 70;
        for (int i = 0; i < (module ? 1 : 4); ++i)
            for (size_t j = first; j < 74; ++j) {
                auto& f = anks::rackFields[j];
                auto key = module ? juce::String(f.id) : "m" + juce::String(i + 1) + "_" + f.id;
                if (!seen.contains(key))
                    pending.emplace_back(state.getParameter(module ? prefix + key : key), f.initial);
            }
    }
    if (!module && xml->getIntAttribute("schema") < 4)
        for (int i = 4; i < 6; ++i) {
            auto pre = "m" + juce::String(i + 1) + "_";
            pending.emplace_back(state.getParameter(pre + "type"), 0.f);
            for (size_t j = 0; j < 74; ++j) {
                auto& f = anks::rackFields[j];
                pending.emplace_back(state.getParameter(pre + f.id), f.initial);
            }
        }
    // Earlier recipes lack the new neutral controls, including those of slots E/F.
    if (xml->getIntAttribute("schema") < 5)
        for (int i = 0; i < (module ? 1 : 6); ++i)
            for (size_t j = 74; j < 103; ++j) {
                auto& f = anks::rackFields[j];
                auto key = module ? juce::String(f.id) : "m" + juce::String(i + 1) + "_" + f.id;
                if (!seen.contains(key))
                    pending.emplace_back(state.getParameter(module ? prefix + key : key), f.initial);
            }
    if (xml->getIntAttribute("schema") < 6) {
        for (int i = 0; i < (module ? 1 : 8); ++i) {
            auto pre = module ? prefix : "m" + juce::String(i + 1) + "_";
            auto append = [&](juce::String suffix, float value) {
                auto key = module ? suffix : pre + suffix;
                if (!seen.contains(key))
                    pending.emplace_back(state.getParameter(pre + suffix), value);
            };
            append("kind", -1);
            for (size_t j = 103; j < 113; ++j)
                append(anks::rackFields[j].id, anks::rackFields[j].initial);
            if (!module && i >= 6) {
                append("type", 0);
                for (size_t j = 0; j < 103; ++j)
                    append(anks::rackFields[j].id, anks::rackFields[j].initial);
            }
        }
        if (!module && !seen.contains("rack_order8"))
            pending.emplace_back(state.getParameter("rack_order8"), -1.f);
    }
    if (xml->getIntAttribute("schema") < 7)
        for (int i = 0; i < (module ? 1 : 8); ++i) {
            auto pre = module ? prefix : "m" + juce::String(i + 1) + "_";
            auto append = [&](juce::String suffix, float value) {
                auto key = module ? suffix : pre + suffix;
                if (!seen.contains(key))
                    pending.emplace_back(state.getParameter(pre + suffix), value);
            };
            append("surge_kind", -1);
            for (size_t j = 113; j < 134; ++j)
                append(anks::rackFields[j].id, anks::rackFields[j].initial);
        }
    if (xml->getIntAttribute("schema") < 8)
        for (int i = 0; i < (module ? 1 : 8); ++i) {
            auto pre = module ? prefix : "m" + juce::String(i + 1) + "_";
            for (size_t j = 134; j < anks::rackFields.size(); ++j) {
                auto& f = anks::rackFields[j];
                auto key = module ? juce::String(f.id) : pre + f.id;
                if (!seen.contains(key))
                    pending.emplace_back(state.getParameter(pre + f.id),
                                         (j == 134 || j == 135) ? 0.f : f.initial);
            }
        }
    if (xml->getIntAttribute("schema") < 9)
        for (int i = 0; i < (module ? 1 : 8); ++i) {
            auto pre = module ? prefix : "m" + juce::String(i + 1) + "_";
            auto append = [&](const char* id, float value) {
                auto key = module ? juce::String(id) : pre + id;
                if (!seen.contains(key))
                    pending.emplace_back(state.getParameter(pre + id), value);
            };
            append("light_kind", -1);
            for (const auto& f : anks::lightFields)
                append(f.id, f.initial);
        }
    if (xml->getIntAttribute("schema") < 10)
        for (int i = 0; i < (module ? 1 : 8); ++i) {
            auto pre = module ? prefix : "m" + juce::String(i + 1) + "_";
            for (int n = 0; n < 16; ++n) {
                const char* keys[] = {"fx_kind", "aw_a_kind", "aw_b_kind", "aw_a_on", "aw_b_on", "aw_reverse",
                                      "aw_a1",   "aw_a2",     "aw_a3",     "aw_a4",   "aw_a5",   "aw_b1",
                                      "aw_b2",   "aw_b3",     "aw_b4",     "aw_b5"};
                auto key = module ? juce::String(keys[n]) : pre + keys[n];
                if (!seen.contains(key)) {
                    auto* p = state.getParameter(pre + keys[n]);
                    pending.emplace_back(p, p->convertFrom0to1(p->getDefaultValue()));
                }
            }
        }
    // Schema 11 (1.12.0) : modules de vie. Schema 12 (1.12.3) : reglages du KICK en fin de tableau.
    if (xml->getIntAttribute("schema") < 12)
        for (int i = 0; i < (module ? 1 : 8); ++i) {
            auto pre = module ? prefix : "m" + juce::String(i + 1) + "_";
            auto append = [&](const char* id, float value) {
                auto key = module ? juce::String(id) : pre + id;
                if (!seen.contains(key))
                    pending.emplace_back(state.getParameter(pre + id), value);
            };
            append("life_kind", -1);
            for (const auto& f : anks::lifeFields)
                append(f.id, f.initial);
        }
    // Schema 13 (1.13.0) : une chaine ancienne n'a pas I et J ; ils arrivent vides.
    if (!module && xml->getIntAttribute("schema") < 13)
        for (auto* param : getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(param))
                if ((r->paramID.startsWith("m9_") || r->paramID.startsWith("m10_")) &&
                    !seen.contains(r->paramID))
                    pending.emplace_back(r, r->convertFrom0to1(r->getDefaultValue()));
    const int per =
        int(anks::rackFields.size() + 4 + anks::lightFields.size() + 16 + 1 + anks::lifeFields.size());
    const int required = module ? per : slotCount * per + 4;
    if (int(pending.size()) != required)
        return false;
    std::array<int, anks::rackSlotCount> previousTypes;
    for (int i = 0; i < slotCount; ++i)
        previousTypes[size_t(i)] = moduleType(i);
    const juce::ScopedLock lock(getCallbackLock());
    engine.panic();
    for (auto& entry : pending) {
        entry.first->beginChangeGesture();
        entry.first->setValueNotifyingHost(entry.first->convertTo0to1(entry.second));
        entry.first->endChangeGesture();
    }
    state.getParameter("rack_on")->setValueNotifyingHost(1);
    if (!module)
        restoreChain(xml->getStringAttribute("chain"));
    convertDrift();
    restoreControlRecipe(controlTree, module, identity);
    importModuleComparisons(incomingComparisons, module, identity,
                            int(compareTree.getProperty("moduleSlot", identity)));
    {
        const juce::SpinLock::ScopedLockType guard(performanceLock);
        for (auto& m : macros)
            if (m.module >= 0 && m.module < slotCount &&
                previousTypes[size_t(m.module)] != moduleType(m.module))
                m.module = -1;
    }
    prepareFxBanks();
    return true;
}

int ModularProcessor::rackOrderIndex() const {
    int extended = int(rackOrder8->load());
    return extended >= 0 ? juce::jlimit(0, anks::rackOrderCount - 1, extended)
                         : juce::jlimit(0, 719, int(rackOrder->load()));
}
int ModularProcessor::moduleType(int identity) const {
    if (liveMirror && liveMirror->suspended.load())
        return storedModuleType(identity);
    int life = int(lifeKinds[size_t(identity)]->load());
    if (anks::isLife(life))
        return life;
    if (fxPointers[size_t(identity)][0]->load() == 24)
        return 24;
    int light = int(lightKinds[size_t(identity)]->load());
    if (light >= 20)
        return light;
    int surge = int(surgeKinds[size_t(identity)]->load());
    if (surge >= Module::SurgeWaveshaper)
        return surge;
    int kind = int(rackKinds[size_t(identity)]->load());
    return kind >= Module::Fm ? kind : int(rackTypes[size_t(identity)]->load());
}
void ModularProcessor::setModuleType(int identity, int type) {
    const juce::ScopedLock controlLock(controlSuiteLock);
    if (identity < 0 || identity >= slotCount || type < 0 || type > Module::Last)
        return;
    const bool newKick = type == Module::Kick && moduleType(identity) != Module::Kick;
    if (moduleType(identity) != type) {
        controlSuites.update(identity, type, juce::Uuid().toString().toStdString());
        const juce::SpinLock::ScopedLockType guard(performanceLock);
        for (auto& m : macros)
            if (m.module == identity)
                m.module = -1;
    }
    auto prefix = "m" + juce::String(identity + 1) + "_";
    auto put = [&](juce::String id, float value) {
        auto* p = state.getParameter(id);
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(value));
        p->endChangeGesture();
    };
    put(prefix + "type", float(type < Module::Fm ? type : 0));
    put(prefix + "kind", float(type == Module::Fm || type == Module::Wavetable ? type : -1));
    put(prefix + "surge_kind",
        float(type >= Module::SurgeWaveshaper && type <= Module::SurgeCombulator ? type : -1));
    put(prefix + "light_kind",
        float(type >= Module::LowPassGate && type <= Module::EnvelopeFollower ? type : -1));
    put(prefix + "fx_kind", float(type == Module::FxRack ? 24 : -1));
    put(prefix + "life_kind", float(anks::isLife(type) ? type : -1));
    observedEpochs[size_t(identity)] = instanceEpochs[size_t(identity)].load();
    // KICK choisi : il sonne tout de suite en corps seul (Mix au maximum).
    if (newKick)
        put(prefix + "mix", 1);
    prepareFxBanks();
    updateLatency();
}
void ModularProcessor::setRackOrder(int order) {
    auto put = [&](const char* id, float value) {
        auto* p = state.getParameter(id);
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(value));
        p->endChangeGesture();
    };
    if (order < 720) {
        put("rack_order", float(order));
        put("rack_order8", -1);
    } else
        put("rack_order8", float(order));
    chainLegacy.store(-1);
    syncChain();
}

std::array<juce::String, 8> ModularProcessor::modulationTargetLabels(int identity) const {
    std::array<juce::String, 8> labels;
    int next = -1;
    bool seen = false;
    for (int id : rackChain()) {
        if (seen) {
            next = id;
            break;
        }
        if (id == identity)
            seen = true;
    }
    if (next < 0) {
        labels.fill("Aucun module suivant");
        return labels;
    }
    anks::RackParameters p;
    p.type = moduleType(next);
    auto pre = "m" + juce::String(next + 1) + "_";
    p.filterMode = int(state.getRawParameterValue(pre + "filter_mode")->load());
    p.grainMode = int(state.getRawParameterValue(pre + "grain_mode")->load());
    p.modernDsp = state.getRawParameterValue(pre + "dsp_v2")->load() > .5f;
    p.inputConnected = moduleHasInput(next);
    auto targets = anks::mainTargets(p);
    for (int i = 0; i < 8; ++i)
        labels[size_t(i)] =
            targets[size_t(i)].field ? juce::String(targets[size_t(i)].field->label) : "Indisponible";
    return labels;
}
bool ModularProcessor::moduleHasInput(int identity) const {
    const int mode = int(sourcePointers[0]->load());
    bool connected = zcrEnabled->load() > .5f || mode == 1 || (mode == 0 ? hasWaveSource.load()
                                             : state.getRawParameterValue("tone_source")->load() > .5f ||
                                                   state.getRawParameterValue("source_none")->load() < .5f ||
                                                   state.getRawParameterValue("fm_on")->load() > .5f);
    for (int id : rackChain()) {
        if (id == identity)
            return connected;
        if (anks::makesSound(moduleType(id)) &&
            state.getRawParameterValue("m" + juce::String(id + 1) + "_on")->load() > .5f)
            connected = true;
    }
    return connected;
}

void ModularProcessor::updateLatency() {
    int latency = 0;
    for (int i = 0; i < slotCount; ++i)
        if (moduleHasInput(i)) {
            int type = moduleType(i);
            latency += anks::surgeLatency(type);
            if (state.getRawParameterValue("m" + juce::String(i + 1) + "_dsp_v2")->load() > .5f)
                latency += type == Module::FrequencyShifter ? 63 : type == Module::SpectralFreeze ? 1024 : 0;
        }
    if (state.getRawParameterValue("rack_on")->load() < .5f)
        latency = 0;
    rackLatency.store(latency);
    if (!liveOwner && liveBEnabled())
        if (auto b = std::atomic_load(&liveBStorage))
            latency = std::max(latency, b->rackLatency.load());
    liveReportedLatency.store(latency);
    if (latency != getLatencySamples())
        setLatencySamples(latency);
}
void ModularProcessor::timerCallback() {
    serviceArrangerPreparation();
    if (liveMirror)
        liveMirror->sync();
    if (!liveOwner && liveBEnabled() && !liveBPublished.load())
        liveRackB();
    if (!liveOwner)
        serviceBounce();
    prepareFxBanks();
    for (int i = 0; i < macroCount; ++i)
        if (auto version = midiVersion[i].load(); version != midiApplied[i].load()) {
            auto* p = state.getParameter("macro" + juce::String(i + 1));
            p->setValueNotifyingHost(midiValues[i].load());
            midiApplied[i].store(version);
        }
    serviceSequence();
    updateLatency();
}

anks::simple::Pattern ModularProcessor::sequencePattern() const {
    if (kinetakt.modularProject().enabled) {
        anks::simple::Pattern result;
        const auto& p = kinetakt.modularProject();
        const auto& track = p.patterns[size_t(p.sequence)].tracks[15];
        const int root = int(value("root"));
        const int first = sequenceFirstStep();
        for (int i = 0; i < 16; ++i) {
            const auto& step = track.steps[size_t(first + i)];
            result.steps[size_t(i)] = {step.trig, step.note < 0 ? 0 : step.note - root, step.velocity};
        }
        return result;
    }
    const juce::SpinLock::ScopedLockType guard(lineLock);
    return lineEdit;
}
void ModularProcessor::setSequencePattern(const anks::simple::Pattern& p) {
    if (kinetakt.modularProject().enabled) {
        auto& project = kinetakt.modularProject();
        auto& track = project.patterns[size_t(project.sequence)].tracks[15];
        const int root = int(value("root"));
        const int first = sequenceFirstStep();
        for (int i = 0; i < 16; ++i) {
            auto& target = track.steps[size_t(first + i)];
            const auto& step = p.steps[size_t(i)];
            target.trig = step.on;
            target.velocity = std::clamp(step.velocity, 1, 127);
            target.note = step.transpose == 0 ? -1 : std::clamp(root + step.transpose, 0, 127);
        }
        kinetakt.modularPublish();
        return;
    }
    const juce::SpinLock::ScopedLockType guard(lineLock);
    lineEdit = p;
    for (auto& s : lineEdit.steps) {
        s.transpose = juce::jlimit(-12, 12, s.transpose);
        s.velocity = juce::jlimit(1, 127, s.velocity);
    }
    lineDirty.store(true);
}
juce::ValueTree ModularProcessor::saveLine() const {
    auto p = sequencePattern();
    juce::ValueTree t("SIMPLE_SEQUENCE");
    t.setProperty("version", 1, nullptr);
    for (auto& s : p.steps) {
        juce::ValueTree x("STEP");
        x.setProperty("on", s.on, nullptr);
        x.setProperty("transpose", s.transpose, nullptr);
        x.setProperty("velocity", s.velocity, nullptr);
        t.addChild(x, -1, nullptr);
    }
    return t;
}
void ModularProcessor::restoreLine(const juce::ValueTree& t) {
    anks::simple::Pattern p;
    if (t.isValid()) {
        for (auto& s : p.steps)
            s.on = false;
        for (int i = 0; i < juce::jmin(16, t.getNumChildren()); ++i) {
            auto x = t.getChild(i);
            p.steps[size_t(i)] = {bool(x.getProperty("on", false)),
                                  juce::jlimit(-12, 12, int(x.getProperty("transpose", 0))),
                                  juce::jlimit(1, 127, int(x.getProperty("velocity", 127)))};
        }
    }
    setSequencePattern(p);
}

#include "KinetaktIO.h"

#include "PerformanceIO.h"
#include "FreezeIO.h"

#include "MasterIO.h"

#include "MixerIO.h"
#include "ConsoleToneIO.h"

#include "FactoryIO.h"
#include "BounceStateIO.h"
#include "ControlSuiteIO.h"
#include "ModuleControlIO.h"
#include "ModuleCompareIO.h"
#include "PostRackIO.h"
#include "LiveRackIO.h"
#include "VariantIO.h"
#include "VariantTrackIO.h"

#include "ArrangerIO.h"
