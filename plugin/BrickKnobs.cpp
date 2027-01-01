// Les 23 briques de MODULAR BRIQUE : voir BrickKnobs.h.
#include "BrickKnobs.h"
#include <cmath>
#include <cstring>

namespace brick {
namespace {
using P = anks::RackParameters;
namespace M = anks::Module;
using U = Unit;

// Ecrit un reglage simple du module.
template <auto Member> void put(P& p, float v) {
    using Type = std::remove_reference_t<decltype(p.*Member)>;
    if constexpr (std::is_same_v<Type, bool>)
        p.*Member = v > .5f;
    else if constexpr (std::is_same_v<Type, int>)
        p.*Member = int(std::lround(v));
    else
        p.*Member = v;
}
template <int Index> void light(P& p, float v) {
    p.light[Index] = v;
}
template <int Index> void life(P& p, float v) {
    p.life[Index] = v;
}
template <int Body, auto Member> void body(P& p, float v) {
    auto& b = p.body[std::size_t(Body)];
    using Type = std::remove_reference_t<decltype(b.*Member)>;
    if constexpr (std::is_same_v<Type, bool>)
        b.*Member = v > .5f;
    else
        b.*Member = v;
}
template <int Band> void eqFrequency(P& p, float v) {
    p.eqFrequency[std::size_t(Band)] = v;
}
template <int Band> void eqGain(P& p, float v) {
    p.eqGain[std::size_t(Band)] = v;
}
template <int Band> void eqWidth(P& p, float v) {
    p.eqQ[std::size_t(Band)] = v;
}
template <int Patch> void patchSource(P& p, float v) {
    p.smSource[std::size_t(Patch)] = int(std::lround(v));
}
template <int Patch> void patchTarget(P& p, float v) {
    p.smDestination[std::size_t(Patch)] = int(std::lround(v));
}
template <int Patch> void patchAmount(P& p, float v) {
    p.smAmount[std::size_t(Patch)] = v;
}
void note(P&, float) {}
constexpr const char* yes = "Non|Oui";

Sheet filter() {
    return {M::Filter,
            "Filtre",
            {{"cutoff", "Freq", U::Hertz, put<&P::cutoff>},
             {"q", "Reson", U::Plain, put<&P::q>},
             {"filter_mode", "Mode", U::List, put<&P::filterMode>, "P-bas|P-haut|Bande|Rejet|EQ"},
             {"lfo_depth", "LFO", U::Plain, put<&P::lfoDepth>},
             {"lfo_rate", "LFO vit", U::Hertz, put<&P::lfoRate>},
             {"filter_follow", "Suivi", U::Plain, put<&P::filterFollow>},
             {"filter_morph", "Morph", U::Percent, put<&P::filterMorph>},
             {"lfo_shape", "LFO", U::List, put<&P::lfoShape>, "Sinus|Triangle"},
             {"lfo_sync", "LFO sync", U::List, put<&P::lfoSync>, yes},
             {"lfo_beats", "LFO tps", U::Plain, put<&P::lfoBeats>},
             {"eq_shift", "EQ depl", U::Semitones, put<&P::eqShift>},
             {"eq_width", "EQ larg", U::Plain, put<&P::eqWidth>},
             {"eq1_freq", "EQ1", U::Hertz, eqFrequency<0>},
             {"eq1_gain", "EQ1", U::Decibel, eqGain<0>},
             {"eq1_q", "EQ1 Q", U::Plain, eqWidth<0>},
             {"eq2_freq", "EQ2", U::Hertz, eqFrequency<1>},
             {"eq2_gain", "EQ2", U::Decibel, eqGain<1>},
             {"eq2_q", "EQ2 Q", U::Plain, eqWidth<1>},
             {"eq3_freq", "EQ3", U::Hertz, eqFrequency<2>},
             {"eq3_gain", "EQ3", U::Decibel, eqGain<2>},
             {"eq3_q", "EQ3 Q", U::Plain, eqWidth<2>},
             {"eq4_freq", "EQ4", U::Hertz, eqFrequency<3>},
             {"eq4_gain", "EQ4", U::Decibel, eqGain<3>},
             {"eq4_q", "EQ4 Q", U::Plain, eqWidth<3>}},
            {{"mix", 1}}};
}

Sheet semiModular() {
    constexpr const char* sources = "Rien|LFO|Env|Suivi";
    constexpr const char* targets = "Filtre|Volume";
    return {M::SemiModular,
            "Semi-modul.",
            {{"sm_cutoff", "Freq", U::Hertz, put<&P::smCutoff>},
             {"sm_resonance", "Reson", U::Percent, put<&P::smResonance>},
             {"sm_patch1_amount", "Dose 1", U::Percent, patchAmount<0>},
             {"sm_decay", "Declin", U::Seconds, put<&P::smDecay>},
             {"sm_drive", "Drive", U::Decibel, put<&P::smDrive>},
             {"sm_attack", "Attaque", U::Seconds, put<&P::smAttack>},
             {"sm_sustain", "Maint.", U::Percent, put<&P::smSustain>},
             {"sm_release", "Relach", U::Seconds, put<&P::smRelease>},
             {"sm_lfo_rate", "LFO vit", U::Hertz, put<&P::smLfoRate>},
             {"sm_patch2_amount", "Dose 2", U::Percent, patchAmount<1>},
             {"sm_highpass", "P-haut", U::List, put<&P::smHighpass>, yes},
             {"sm_drone", "Drone", U::List, put<&P::smDrone>, yes},
             {"sm_lfo_shape", "LFO", U::List, put<&P::smLfoShape>, "Sinus|Triangle"},
             {"sm_patch1_source", "Src 1", U::List, patchSource<0>, sources},
             {"sm_patch1_dest", "Vers 1", U::List, patchTarget<0>, targets},
             {"sm_patch2_source", "Src 2", U::List, patchSource<1>, sources},
             {"sm_patch2_dest", "Vers 2", U::List, patchTarget<1>, targets}},
            {{"mix", 1}}};
}

Sheet lowPassGate() {
    return {M::LowPassGate,
            "Porte LPG",
            {{"lg_decay", "Declin", U::Seconds, light<anks::lg_decay>},
             {"lg_tone", "Ouvert.", U::Hertz, light<anks::lg_tone>},
             {"lg_couple", "Couplage", U::Percent, light<anks::lg_couple>},
             {"lg_bias", "Mini", U::Percent, light<anks::lg_bias>},
             {"lg_attack", "Attaque", U::Seconds, light<anks::lg_attack>},
             {"lg_mode", "Mode", U::List, light<anks::lg_mode>, "Frappe|Tenu"},
             {"lg_drive", "Drive", U::Decibel, light<anks::lg_drive>},
             {"lg_bleed", "Fuite", U::Percent, light<anks::lg_bleed>},
             {"lg_response", "Courbe", U::Plain, light<anks::lg_response>},
             {"lg_resonance", "Reson", U::Plain, light<anks::lg_resonance>}},
            {{"mix", 1}}};
}

Sheet saturation() {
    return {M::Saturation,
            "Saturation",
            {{"drive", "Drive", U::Decibel, put<&P::drive>},
             {"disto_mode", "Type", U::List, put<&P::distoMode>, "Doux|Dur|Repli"},
             {"tone", "Couleur", U::Hertz, put<&P::tone>},
             {"input_hp", "C-bas", U::Hertz, put<&P::inputHighpass>},
             {"disto_bias", "Biais", U::Percent, put<&P::distoBias>},
             {"disto_asym", "Asym", U::Percent, put<&P::distoAsym>}},
            {{"mix", 1}}};
}

Sheet powerMemory() {
    return {M::PowerMemory,
            "Sat. memoire",
            {{"ps_drive", "Drive", U::Decibel, light<anks::ps_drive>},
             {"ps_sag", "Affaiss", U::Percent, light<anks::ps_sag>},
             {"ps_attack", "Decharge", U::Seconds, light<anks::ps_attack>},
             {"ps_recover", "Reprise", U::Seconds, light<anks::ps_recover>},
             {"ps_color", "Couleur", U::Hertz, light<anks::ps_color>},
             {"ps_sensitivity", "Sensib", U::Decibel, light<anks::ps_sensitivity>},
             {"ps_bias", "Biais", U::Percent, light<anks::ps_bias>},
             {"ps_curve", "Courbe", U::Plain, light<anks::ps_curve>},
             {"ps_floor", "Reserve", U::Percent, light<anks::ps_floor>},
             {"ps_hpf", "C-bas", U::Hertz, light<anks::ps_hpf>},
             {"ps_stereo", "Lien G/D", U::Percent, light<anks::ps_stereo>}},
            {{"mix", 1}}};
}

Sheet waveshaper() {
    return {M::SurgeWaveshaper,
            "Waveshaper",
            {{"sg_drive", "Drive", U::Decibel, put<&P::sgDrive>},
             {"sg_shape", "Forme", U::List, put<&P::sgShape>, "Doux|Dur|Asym|Sinus|Repli|Redress|Fuzz|Cheby"},
             {"sg_high", "C-haut", U::Hertz, put<&P::sgHigh>},
             {"sg_low", "C-bas", U::Hertz, put<&P::sgLow>},
             {"sg_bias", "Biais", U::Percent, put<&P::sgBias>},
             {"sg_asym", "Asym", U::Percent, put<&P::sgAsym>}},
            {{"mix", 1}, {"sg_drive", 4}}};
}

Sheet crusher() {
    return {M::BitCrusher,
            "Bitcrusher",
            {{"fx_bits", "Bits", U::Plain, put<&P::fxBits>},
             {"fx_hold", "Reduc", U::Plain, put<&P::fxHold>},
             {"crush_drive", "Entree", U::Decibel, put<&P::crushDrive>},
             {"color", "Couleur", U::Hertz, put<&P::color>},
             {"crush_jitter", "Instable", U::Percent, put<&P::crushJitter>},
             {"crush_dither", "Dither", U::Percent, put<&P::crushDither>}},
            {{"mix", 1}}};
}

Sheet slewTexture() {
    return {M::SlewTexture,
            "Texture",
            {{"sl_rise", "Montee", U::Percent, light<anks::sl_rise>},
             {"sl_fall", "Descente", U::Percent, light<anks::sl_fall>},
             {"sl_focus", "Separ.", U::Hertz, light<anks::sl_focus>},
             {"sl_drive", "Entree", U::Decibel, light<anks::sl_drive>},
             {"sl_color", "Couleur", U::Hertz, light<anks::sl_color>},
             {"sl_bass", "Graves", U::Percent, light<anks::sl_bass>},
             {"sl_follow", "Suivi", U::Percent, light<anks::sl_follow>},
             {"sl_asym", "Asym", U::Percent, light<anks::sl_asym>},
             {"sl_hpf", "C-bas", U::Hertz, light<anks::sl_hpf>},
             {"sl_stereo", "Stereo", U::Percent, light<anks::sl_stereo>}},
            {{"mix", 1}, {"sl_rise", .7f}, {"sl_fall", .7f}}};
}

Sheet tape() {
    return {M::Tape,
            "Bande",
            {{"tp_push", "Pousser", U::Decibel, life<anks::tp_push>},
             {"tp_warmth", "Chaleur", U::Percent, life<anks::tp_warmth>},
             {"tp_wow", "Pleurage", U::Percent, life<anks::tp_wow>},
             {"tp_flutter", "Scintil", U::Percent, life<anks::tp_flutter>},
             {"tp_worn", "Abimee", U::Percent, life<anks::tp_worn>},
             {"tp_hiss", "Souffle", U::Percent, life<anks::tp_hiss>},
             {"tp_speed", "Vitesse", U::List, life<anks::tp_speed>, "6.5k|10k|15k|19.5k"},
             {"tp_bass", "Grave int", U::List, life<anks::tp_bass>, yes}},
            {{"mix", 1}, {"tp_push", 6}}};
}

Sheet granular() {
    return {M::Granular,
            "Granulaire",
            {{"grain_size", "Grain", U::Seconds, put<&P::grainSize>},
             {"density", "Densite", U::Plain, put<&P::density>},
             {"position", "Recul", U::Seconds, put<&P::position>},
             {"scatter", "Dispers", U::Percent, put<&P::scatter>},
             {"pitch", "Haut.", U::Semitones, put<&P::pitch>},
             {"grain_freeze", "Geler", U::List, put<&P::grainFreeze>, yes},
             {"grain_mode", "Mode", U::List, put<&P::grainMode>, "Class.|Direct|Nuage|Synchro"},
             {"grain_scan", "Parcours", U::Plain, put<&P::grainScan>},
             {"grain_width", "Largeur", U::Percent, put<&P::grainWidth>},
             {"grain_softness", "Douceur", U::Percent, put<&P::grainSoftness>},
             {"grain_window", "Fenetre", U::List, put<&P::grainWindow>, "Ronde|Triang.|Plateau"},
             {"grain_reverse", "Envers", U::List, put<&P::grainReverse>, yes}},
            {}};
}

Sheet spectralFreeze() {
    return {M::SpectralFreeze,
            "Gel spectral",
            {{"freeze_hold", "Geler", U::List, put<&P::freezeHold>, yes},
             {"color", "Couleur", U::Hertz, put<&P::color>},
             {"freeze_attack", "Entree", U::Seconds, put<&P::freezeAttack>},
             {"freeze_release", "Sortie", U::Seconds, put<&P::freezeRelease>},
             {"freeze_hp", "C-bas", U::Hertz, put<&P::freezeHighpass>}},
            {}};
}

Sheet delay() {
    return {M::Delay,
            "Delai",
            {{"time", "Temps", U::Seconds, put<&P::time>},
             {"feedback", "Retour", U::Percent, put<&P::feedback>},
             {"tone", "Couleur", U::Hertz, put<&P::tone>},
             {"delay_sat", "Satur", U::Percent, put<&P::delaySaturation>},
             {"delay_spread", "Ecart", U::Percent, put<&P::delaySpread>},
             {"input_hp", "C-bas", U::Hertz, put<&P::inputHighpass>}},
            {{"mix", .35f}}};
}

Sheet resonator() {
    return {M::Resonator,
            "Double corps",
            {{"note", "Note", U::Note, note},
             {"b1_decay", "Res 1", U::Seconds, body<0, &anks::RackBody::decay>},
             {"b2_decay", "Res 2", U::Seconds, body<1, &anks::RackBody::decay>},
             {"b2_detune", "Acc 2", U::Cents, body<1, &anks::RackBody::detune>},
             {"balance", "Balance", U::Percent, put<&P::balance>},
             {"b1_brightness", "Brill 1", U::Percent, body<0, &anks::RackBody::brightness>},
             {"b2_brightness", "Brill 2", U::Percent, body<1, &anks::RackBody::brightness>},
             {"b1_detune", "Acc 1", U::Cents, body<0, &anks::RackBody::detune>},
             {"b1_position", "Pos 1", U::Percent, body<0, &anks::RackBody::position>},
             {"b2_position", "Pos 2", U::Percent, body<1, &anks::RackBody::position>},
             {"b1_level", "Niv 1", U::Decibel, body<0, &anks::RackBody::level>},
             {"b2_level", "Niv 2", U::Decibel, body<1, &anks::RackBody::level>},
             {"b1_odd", "Impair 1", U::List, body<0, &anks::RackBody::odd>, yes},
             {"b2_odd", "Impair 2", U::List, body<1, &anks::RackBody::odd>, yes},
             {"b1_on", "Corps 1", U::List, body<0, &anks::RackBody::on>, yes},
             {"b2_on", "Corps 2", U::List, body<1, &anks::RackBody::on>, yes}},
            {{"b1_level", -20}, {"b2_level", -20}}};
}

Sheet comb() {
    return {M::Comb,
            "Peigne",
            {{"fx_frequency", "Freq", U::Hertz, put<&P::fxFrequency>},
             {"fx_feedback", "Retour", U::Percent, put<&P::fxFeedback>},
             {"color", "Couleur", U::Hertz, put<&P::color>},
             {"motion_depth", "Mouv.", U::Percent, put<&P::motionDepth>},
             {"motion_rate", "Mouv vit", U::Hertz, put<&P::motionRate>},
             {"fine_hz", "Fin", U::Hertz, put<&P::fineHz>}},
            {{"fx_feedback", .7f}, {"mix", .6f}}};
}

Sheet combulator() {
    return {M::SurgeCombulator,
            "Combulator",
            {{"sg_frequency", "Freq", U::Hertz, put<&P::sgFrequency>},
             {"sg_feedback", "Reson", U::Percent, put<&P::sgFeedback>},
             {"sg_offset2", "Peigne 2", U::Semitones, put<&P::sgOffset2>},
             {"sg_offset3", "Peigne 3", U::Semitones, put<&P::sgOffset3>},
             {"sg_noise", "Bruit", U::Percent, put<&P::sgNoise>},
             {"sg_spread", "Ecart", U::Percent, put<&P::sgSpread>}},
            {{"mix", .6f}}};
}

Sheet chorus() {
    return {M::Chorus,
            "Chorus",
            {{"rate", "Vitesse", U::Hertz, put<&P::rate>},
             {"depth", "Profond.", U::Percent, put<&P::depth>},
             {"chorus_delay", "Retard", U::Seconds, put<&P::chorusDelay>},
             {"chorus_feedback", "Retour", U::Percent, put<&P::chorusFeedback>},
             {"chorus_width", "Largeur", U::Percent, put<&P::chorusWidth>},
             {"chorus_balance", "Repart.", U::Percent, put<&P::chorusBalance>}},
            {{"mix", .5f}}};
}

Sheet phaser() {
    return {M::Phaser,
            "Phaser",
            {{"rate", "Vitesse", U::Hertz, put<&P::rate>},
             {"depth", "Profond.", U::Percent, put<&P::depth>},
             {"fx_frequency", "Freq", U::Hertz, put<&P::fxFrequency>},
             {"fx_feedback", "Retour", U::Percent, put<&P::fxFeedback>},
             {"phaser_spread", "Etalem.", U::Percent, put<&P::phaserSpread>},
             {"phaser_stereo", "Stereo", U::Percent, put<&P::phaserStereo>}},
            {{"mix", .5f}, {"fx_frequency", 600}, {"depth", .6f}}};
}

Sheet rotary() {
    return {M::SurgeRotary,
            "Rotary",
            {{"sg_rate", "Rotation", U::Hertz, put<&P::sgRate>},
             {"sg_doppler", "Doppler", U::Percent, put<&P::sgDoppler>},
             {"sg_tremolo", "Tremolo", U::Percent, put<&P::sgTremolo>},
             {"sg_drive", "Drive", U::Decibel, put<&P::sgDrive>},
             {"sg_rotor", "Rotor", U::Plain, put<&P::sgRotor>},
             {"sg_width", "Largeur", U::Percent, put<&P::sgWidth>}},
            {}};
}

Sheet ringMod() {
    return {M::RingMod,
            "Ring mod",
            {{"fx_frequency", "Freq", U::Hertz, put<&P::fxFrequency>},
             {"ring_shape", "Onde", U::List, put<&P::ringShape>, "Sinus|Triangle|Carre"},
             {"ring_offset", "Vers AM", U::Percent, put<&P::ringOffset>},
             {"color", "Couleur", U::Hertz, put<&P::color>},
             {"motion_depth", "Mouv.", U::Percent, put<&P::motionDepth>},
             {"motion_rate", "Mouv vit", U::Hertz, put<&P::motionRate>},
             {"fine_hz", "Fin", U::Hertz, put<&P::fineHz>}},
            {{"mix", .5f}}};
}

Sheet shifter() {
    return {M::FrequencyShifter,
            "Decal. freq",
            {{"shift_hz", "Decal.", U::Hertz, put<&P::shiftHz>},
             {"shift_feedback", "Retour", U::Percent, put<&P::shiftFeedback>},
             {"color", "Couleur", U::Hertz, put<&P::color>},
             {"motion_depth", "Mouv.", U::Percent, put<&P::motionDepth>},
             {"motion_rate", "Mouv vit", U::Hertz, put<&P::motionRate>},
             {"fine_hz", "Fin", U::Hertz, put<&P::fineHz>}},
            {{"mix", .5f}}};
}

Sheet treemonster() {
    return {M::SurgeTreemonster,
            "Treemonster",
            {{"sg_pitch", "Haut.", U::Semitones, put<&P::sgPitch>},
             {"sg_ring", "Anneau", U::Percent, put<&P::sgRing>},
             {"sg_threshold", "Seuil", U::Decibel, put<&P::sgThreshold>},
             {"sg_speed", "Suivi", U::Percent, put<&P::sgSpeed>},
             {"sg_low", "C-bas", U::Hertz, put<&P::sgLow>},
             {"sg_high", "C-haut", U::Hertz, put<&P::sgHigh>}},
            {{"mix", .6f}}};
}

Sheet frequencyModulation() {
    return {M::Fm,
            "FM",
            {{"note", "Note", U::Note, note},
             {"gen_ratio", "Rapport", U::Plain, put<&P::genRatio>},
             {"gen_index", "Intens.", U::Plain, put<&P::genIndex>},
             {"gen_feedback", "Retour", U::Percent, put<&P::genFeedback>},
             {"fm_input_gain", "Entree", U::Decibel, put<&P::fmInputGain>},
             {"fm_input_tone", "Filtre", U::Hertz, put<&P::fmInputTone>},
             {"gen_tune", "Accord", U::Semitones, put<&P::genTune>},
             {"gen_sustain", "Maint.", U::Percent, put<&P::genSustain>},
             {"gen_decay", "Declin", U::Seconds, put<&P::genDecay>}},
            {{"mix", .5f}}};
}

Sheet wavetable() {
    return {M::Wavetable,
            "Table d'onde",
            {{"note", "Note", U::Note, note},
             {"wt_position", "Position", U::Percent, put<&P::wtPosition>},
             {"gen_index", "Intens.", U::Plain, put<&P::genIndex>},
             {"wt_color", "Couleur", U::Hertz, put<&P::wtColor>},
             {"wt_depth", "Mouv.", U::Percent, put<&P::wtDepth>},
             {"wt_rate", "Mouv vit", U::Hertz, put<&P::wtRate>},
             {"gen_tune", "Accord", U::Semitones, put<&P::genTune>}},
            {{"mix", .5f}}};
}
} // namespace

// L'ordre est celui du potard Brique. Une nouvelle brique s'ajoute a la fin : les projets retiennent le rang.
const std::vector<Sheet>& sheets() {
    static const std::vector<Sheet> all{filter(),         semiModular(),
                                        lowPassGate(),    saturation(),
                                        powerMemory(),    waveshaper(),
                                        crusher(),        slewTexture(),
                                        tape(),           granular(),
                                        spectralFreeze(), delay(),
                                        resonator(),      comb(),
                                        combulator(),     chorus(),
                                        phaser(),         rotary(),
                                        ringMod(),        shifter(),
                                        treemonster(),    frequencyModulation(),
                                        wavetable()};
    return all;
}

const anks::RackField* fieldOf(const char* id) {
    for (const auto& field : anks::rackFields)
        if (std::strcmp(field.id, id) == 0)
            return &field;
    for (const auto& field : anks::lightFields)
        if (std::strcmp(field.id, id) == 0)
            return &field;
    for (const auto& field : anks::lifeFields)
        if (std::strcmp(field.id, id) == 0)
            return &field;
    return nullptr;
}

} // namespace brick
