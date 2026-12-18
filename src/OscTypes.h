#pragma once
#include <array>
#include <cstddef>
namespace anks {
// 1.16.0 : types d'oscillateur des emplacements A et B du chassis. Les numeros sont enregistres dans les
// projets (reglages oa_type et ob_type) : un nouveau type s'ajoute toujours a la fin, jamais au milieu.
enum class OscType : int {
    Historique,
    Analogique,
    TableOnde,
    Fm,
    Formant,
    Bruit,
    NumeriqueSale,
    Excitation
};
inline constexpr int oscTypeCount = int(OscType::Excitation) + 1;
// Cout pour le processeur, affiche dans le menu des types.
enum class OscCost {
    Leger,
    Moyen,
    Lourd
};
// Les noms sont en UTF-8 (accents) : l'interface les lit avec juce::String::fromUTF8.
struct OscTypeInfo {
    const char* name;
    const char* key; // partie du nom des reglages : oa_<key>_01 ... oa_<key>_16
    OscCost cost;
    bool phase; // lit une phase : la sync et la FM de B vers A agissent
};
inline constexpr std::array<OscTypeInfo, oscTypeCount> oscTypes{{
    {"Historique", "hi", OscCost::Leger, true},
    {"Analogique", "an", OscCost::Leger, true},
    {"Table d'onde", "wt", OscCost::Leger, true},
    {"FM", "fm", OscCost::Leger, true},
    {"Formant", "fo", OscCost::Leger, true},
    {"Bruit", "nz", OscCost::Leger, false},
    {"Numérique sale", "ns", OscCost::Leger, true},
    {"Excitation", "ex", OscCost::Leger, false},
}};
inline OscType oscTypeOf(double value) {
    const int n = int(value + .5);
    return n >= 0 && n < oscTypeCount ? OscType(n) : OscType::Historique;
}
inline const OscTypeInfo& oscInfo(OscType t) {
    return oscTypes[size_t(t)];
}
} // namespace anks
