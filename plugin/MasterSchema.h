#pragma once
#include "MasterDynamics.h"
#include <array>
namespace modular_master {
enum Field { Bypass, Input, Compressor, Threshold, Ratio, Attack, Release, Knee, Makeup, Mix,
             Sidechain, Limiter, LimitInput, Ceiling, LimitRelease, Count };
struct FieldInfo {
    const char* id;
    const char* name;
    float minimum, maximum, step, initial;
    bool toggle = false;
};
inline constexpr std::array<FieldInfo, Count> fields{{
    {"master_bypass", "Mastering bypass", 0, 1, 1, 0, true},
    {"master_input_db", "Mastering entree dB", -24, 12, .1f, 0},
    {"master_comp_on", "Master compression active", 0, 1, 1, 0, true},
    {"master_comp_threshold", "Master compression seuil dB", -60, 0, .1f, -18},
    {"master_comp_ratio", "Master compression ratio", 1, 20, .1f, 3},
    {"master_comp_attack", "Master compression attaque ms", .1f, 100, .1f, 10},
    {"master_comp_release", "Master compression relachement ms", 10, 1000, 1, 150},
    {"master_comp_knee", "Master compression coude dB", 0, 12, .1f, 6},
    {"master_comp_makeup", "Master compression compensation dB", -12, 24, .1f, 0},
    {"master_comp_mix", "Master compression melange", 0, 1, .001f, 1},
    {"master_comp_sidechain", "Master compression detecteur coupe bas Hz", 0, 300, 1, 20},
    {"master_lim_on", "Master limiteur actif", 0, 1, 1, 0, true},
    {"master_lim_input", "Master limiteur entree dB", -12, 12, .1f, 0},
    {"master_lim_ceiling", "Master limiteur plafond dBFS", -12, -.1f, .1f, -1},
    {"master_lim_release", "Master limiteur relachement ms", 5, 1000, 1, 100}
}};
enum Meter { InputPeak, BeforeLimiterPeak, OutputPeak, CompressorReduction, LimiterReduction, MeterCount };
} // namespace modular_master
