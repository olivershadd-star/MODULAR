#pragma once
#include <array>
#include <cstddef>
namespace anks {
// 1.14.0 : reglages du chassis (sources). Tous partent d'une valeur neutre : un ancien projet sonne pareil.
// L'oscillateur A garde ses anciens reglages (osc_morph, osc_tune, osc_phase) ; ceux-ci s'y ajoutent.
enum ChassisField : std::size_t {
    oa_octave,
    oa_fine,
    oa_width,
    oa_level,
    ob_morph,
    ob_octave,
    ob_tune,
    ob_fine,
    ob_width,
    ob_level,
    ob_phase,
    noise_level,
    noise_color,
    sub_level,
    osc_sync,
    osc_thick,
    glide,
    wv_start,
    wv_end,
    wv_reverse,
    wv_fade_in,
    wv_fade_out,
    wv_gain,
    wv_tune,
    wv_fine,
    env_decay,
    env_sustain,
    preview_level,
    preview_on,
    // 1.15.0 : la Vie du chassis (interrupteur, vie du rack = l'ancienne DERIVE, vie de la source),
    // la hauteur de tout le synthe (transposition, plage du bend) et la molette de modulation.
    life_on,
    lr_amount,
    lr_speed,
    lr_character,
    lr_pitch,
    lr_modules,
    lr_start,
    lr_spread,
    ls_drift,
    ls_speed,
    ls_phase,
    ls_env,
    ls_level,
    transpose,
    bend_range,
    mod_wheel,
    chassisFieldCount
};
struct ChassisFieldInfo {
    const char *id, *label;
    float min, max, step, initial, skew;
};
// Un niveau a -60 dB ou moins est coupe (rien n'est calcule).
inline constexpr float offDb = -60;
inline constexpr std::array<ChassisFieldInfo, chassisFieldCount> chassisFields{{
    {"oa_octave", "Oscillateur A octave", -3, 3, 1, 0, 1},
    {"oa_fine", "Oscillateur A accord fin (centiemes)", -100, 100, .1f, 0, 1},
    {"oa_width", "Oscillateur A largeur %", 5, 95, .1f, 50, 1},
    {"oa_level", "Oscillateur A niveau dB", offDb, 0, .1f, 0, 1},
    {"ob_morph", "Oscillateur B forme", 0, 1, .0001f, .6667f, 1},
    {"ob_octave", "Oscillateur B octave", -3, 3, 1, 0, 1},
    {"ob_tune", "Oscillateur B accord demi-tons", -12, 12, .01f, 0, 1},
    {"ob_fine", "Oscillateur B accord fin (centiemes)", -100, 100, .1f, 0, 1},
    {"ob_width", "Oscillateur B largeur %", 5, 95, .1f, 50, 1},
    {"ob_level", "Oscillateur B niveau dB", offDb, 0, .1f, offDb, 1},
    {"ob_phase", "Oscillateur B phase de depart", 0, 1, .001f, 0, 1},
    {"noise_level", "Bruit niveau dB", offDb, 0, .1f, offDb, 1},
    {"noise_color", "Bruit couleur (blanc - rose)", 0, 1, .001f, 0, 1},
    {"sub_level", "Sous-oscillateur niveau dB", offDb, 0, .1f, offDb, 1},
    {"osc_sync", "Sync B sur A", 0, 1, 1, 0, 1},
    {"osc_thick", "Epaisseur A-B (centiemes)", 0, 50, .1f, 0, 1},
    {"glide", "Glisse s", 0, 2, .001f, 0, .4f},
    {"wv_start", "Wave debut", 0, 1, .0001f, 0, 1},
    {"wv_end", "Wave fin", 0, 1, .0001f, 1, 1},
    {"wv_reverse", "Wave a l'envers", 0, 1, 1, 0, 1},
    {"wv_fade_in", "Wave fondu d'entree ms", 0, 500, 1, 0, .5f},
    {"wv_fade_out", "Wave fondu de sortie ms", 0, 500, 1, 0, .5f},
    {"wv_gain", "Wave gain dB", -24, 24, .1f, 0, 1},
    {"wv_tune", "Wave accord demi-tons", -24, 24, .01f, 0, 1},
    {"wv_fine", "Wave accord fin (centiemes)", -100, 100, .1f, 0, 1},
    {"env_decay", "Enveloppe decay s", .001f, 10, .001f, .3f, .3f},
    {"env_sustain", "Enveloppe sustain", 0, 1, .001f, 1, 1},
    {"preview_level", "Pre-ecoute volume dB", offDb, 0, .1f, -6, 1},
    {"preview_on", "Pre-ecoute", 0, 1, 1, 1, 1},
    {"life_on", "Vie", 0, 1, 1, 0, 1},
    // Vie du rack : memes plages et memes valeurs de depart que les reglages dr_ de la DERIVE (LifeSchema.h).
    {"lr_amount", "Vie du rack quantite", 0, 1, .001f, .3f, .5f},
    {"lr_speed", "Vie du rack vitesse s", .5f, 30, .01f, 5, .4f},
    {"lr_character", "Vie du rack caractere", 0, 2, 1, 2, 1},
    {"lr_pitch", "Vie du rack hauteur cents", 0, 50, .01f, 10, .5f},
    {"lr_modules", "Vie du rack modules", 0, 1, .001f, .3f, .5f},
    {"lr_start", "Vie du rack depart aleatoire", 0, 1, .001f, 1, 1},
    {"lr_spread", "Vie du rack ecart entre voix", 0, 1, .001f, .6f, 1},
    {"ls_drift", "Vie de la source derive (centiemes)", 0, 25, .01f, 0, .5f},
    {"ls_speed", "Vie de la source vitesse s", 1, 120, .01f, 12, .4f},
    {"ls_phase", "Vie de la source depart au hasard", 0, 1, .001f, 0, 1},
    {"ls_env", "Vie de la source variation enveloppe", 0, 1, .001f, 0, 1},
    {"ls_level", "Vie de la source variation niveau", 0, 1, .001f, 0, 1},
    {"transpose", "Transposition demi-tons", -24, 24, 1, 0, 1},
    {"bend_range", "Plage du bend demi-tons", 0, 24, 1, 2, 1},
    {"mod_wheel", "Molette de modulation (destination)", 0, 13, 1, 0, 1},
}};
// Destinations de la molette de modulation (reglage mod_wheel) : 0 = rien, 1 a 5 = reglages du chassis,
// 6 a 13 = macros 1 a 8.
inline constexpr std::array<int, 6> wheelFields{{-1, lr_amount, ls_drift, ob_level, noise_level, glide}};
inline constexpr int wheelFirstMacro = 6;
// Ecart maximal de la vie de la source (variation d'enveloppe et de niveau) : +-15 % au maximum.
inline constexpr double sourceLifeSpread = .15;
inline std::array<double, chassisFieldCount> chassisDefaults() {
    std::array<double, chassisFieldCount> values{};
    for (std::size_t i = 0; i < chassisFieldCount; ++i)
        values[i] = chassisFields[i].initial;
    return values;
}
} // namespace anks
