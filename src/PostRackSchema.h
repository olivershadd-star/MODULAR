#pragma once
#include "RackSchema.h"
namespace anks::post {
inline constexpr const char* prefix = "loop1_post_";
enum Field {
    Enabled, Reverse, ToneKind, ToneOn, FilterMode, Cutoff, Q, LfoRate, LfoDepth, Morph, Follow,
    Drive, Tone, Bias, Asym, Highpass, DistoMode, ToneMix, ToneLevel,
    FxOn, FxAKind, FxBKind, FxAOn, FxBOn, A1, A2, A3, A4, A5, B1, B2, B3, B4, B5,
    FxMix, FxLevel, FxReverse, Count
};
inline constexpr std::array<RackField, Count> fields{{
    {"enabled", "Rack aval actif", 0, 1, 1, 0, 0, 1},
    {"reverse", "Inverser modules", 0, 1, 1, 0, 0, 1},
    {"tone_kind", "Traitement", 0, 2, 1, 1, 0, 1},
    {"tone_on", "Traitement actif", 0, 1, 1, 1, 0, 1},
    {"filter_mode", "Filtre mode", 0, 3, 1, 0, 0, 1},
    {"cutoff", "Frequence Hz", 40, 16000, 1, 6000, 0, .35f},
    {"q", "Resonance", .5f, 4, .001f, .707f, 0, 1},
    {"lfo_rate", "LFO Hz", .01f, 20, .001f, .5f, 0, .4f},
    {"lfo_depth", "LFO oct.", 0, 5, .001f, 0, 0, 1},
    {"filter_morph", "Morphologie", -1, 1, .001f, 0, 0, 1},
    {"filter_follow", "Suivi entree", -4, 4, .001f, 0, 0, 1},
    {"drive", "Drive dB", 0, 24, .01f, 0, 0, 1},
    {"tone", "Tonalite Hz", 200, 16000, 1, 6000, 0, .35f},
    {"disto_bias", "Biais", -.5f, .5f, .001f, 0, 0, 1},
    {"disto_asym", "Asymetrie", -.9f, .9f, .001f, 0, 0, 1},
    {"input_hp", "Coupe-bas Hz", 20, 2000, 1, 20, 0, .35f},
    {"disto_mode", "Saturation mode", 0, 2, 1, 0, 0, 1},
    {"tone_mix", "Mix traitement", 0, 1, .001f, 1, 0, 1},
    {"tone_level", "Sortie traitement dB", -24, 12, .1f, 0, 0, 1},
    {"fx_on", "FX Rack actif", 0, 1, 1, 1, 0, 1},
    {"fx_a_kind", "Effet A", 0, 8, 1, 6, 0, 1},
    {"fx_b_kind", "Effet B", 0, 8, 1, 0, 0, 1},
    {"fx_a_on", "Effet A actif", 0, 1, 1, 1, 0, 1},
    {"fx_b_on", "Effet B actif", 0, 1, 1, 1, 0, 1},
    {"fx_a1", "Effet A1", 0, 1, .0001f, .5f, 0, 1},
    {"fx_a2", "Effet A2", 0, 1, .0001f, .5f, 0, 1},
    {"fx_a3", "Effet A3", 0, 1, .0001f, 0, 0, 1},
    {"fx_a4", "Effet A4", 0, 1, .0001f, 0, 0, 1},
    {"fx_a5", "Effet A5", 0, 1, .0001f, 0, 0, 1},
    {"fx_b1", "Effet B1", 0, 1, .0001f, .5f, 0, 1},
    {"fx_b2", "Effet B2", 0, 1, .0001f, .5f, 0, 1},
    {"fx_b3", "Effet B3", 0, 1, .0001f, .5f, 0, 1},
    {"fx_b4", "Effet B4", 0, 1, .0001f, .5f, 0, 1},
    {"fx_b5", "Effet B5", 0, 1, .0001f, .5f, 0, 1},
    {"fx_mix", "Mix FX Rack", 0, 1, .001f, .5f, 0, 1},
    {"fx_level", "Sortie FX Rack dB", -24, 12, .1f, 0, 0, 1},
    {"fx_reverse", "Inverser effets A B", 0, 1, 1, 0, 0, 1}
}};
} // namespace anks::post
