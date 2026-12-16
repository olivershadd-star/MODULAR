#pragma once
#include "RackSchema.h"
#include <array>
#include <cstddef>
namespace anks {
// Reglages des modules de « vie » (1.12) : DERIVE et BANDE.
// Tableau separe des modules legers : les numeros des macros deja enregistres ne bougent pas.
enum LifeField : int {
    dr_amount,
    dr_speed,
    dr_character,
    dr_pitch,
    dr_modules,
    dr_start,
    dr_spread,
    tp_push,
    tp_warmth,
    tp_speed,
    tp_wow,
    tp_flutter,
    tp_hiss,
    tp_bass,
    tp_worn,
    lifeFieldCount
};
// Groupes 25 et 26 = Module::Drift et Module::Tape (voir RackTypes.h ;
// ce fichier est inclus avant la declaration des noms).
inline constexpr int lifeDriftGroup = 25;
inline constexpr int lifeTapeGroup = 26;
inline constexpr std::array<RackField, lifeFieldCount> lifeFields{{
    {"dr_amount", "Quantite", 0.0f, 1.0f, 0.001f, 0.3f, lifeDriftGroup, 0.5f},
    {"dr_speed", "Vitesse s", 0.5f, 30.0f, 0.01f, 5.0f, lifeDriftGroup, 0.4f},
    {"dr_character", "Caractere", 0.0f, 2.0f, 1.0f, 2.0f, lifeDriftGroup, 1.0f},
    {"dr_pitch", "Hauteur cents", 0.0f, 50.0f, 0.01f, 10.0f, lifeDriftGroup, 0.5f},
    {"dr_modules", "Modules", 0.0f, 1.0f, 0.001f, 0.3f, lifeDriftGroup, 0.5f},
    {"dr_start", "Depart aleatoire", 0.0f, 1.0f, 0.001f, 1.0f, lifeDriftGroup, 1.0f},
    {"dr_spread", "Ecart entre voix", 0.0f, 1.0f, 0.001f, 0.6f, lifeDriftGroup, 1.0f},
    {"tp_push", "Pousser dB", -12.0f, 18.0f, 0.01f, 0.0f, lifeTapeGroup, 1.0f},
    {"tp_warmth", "Chaleur", 0.0f, 1.0f, 0.001f, 0.3f, lifeTapeGroup, 1.0f},
    {"tp_speed", "Vitesse bande", 0.0f, 3.0f, 1.0f, 2.0f, lifeTapeGroup, 1.0f},
    {"tp_wow", "Wow", 0.0f, 1.0f, 0.0001f, 0.05f, lifeTapeGroup, 0.35f},
    {"tp_flutter", "Flutter", 0.0f, 1.0f, 0.0001f, 0.05f, lifeTapeGroup, 0.35f},
    {"tp_hiss", "Souffle", 0.0f, 1.0f, 0.001f, 0.05f, lifeTapeGroup, 0.4f},
    {"tp_bass", "Grave intact", 0.0f, 1.0f, 1.0f, 1.0f, lifeTapeGroup, 1.0f},
    {"tp_worn", "Abime", 0.0f, 1.0f, 0.001f, 0.0f, lifeTapeGroup, 0.5f},
}};
struct LifeParameters {
    std::array<double, lifeFieldCount> v{};
    LifeParameters() {
        for (std::size_t i = 0; i < v.size(); ++i)
            v[i] = lifeFields[i].initial;
    }
    double operator[](int i) const { return v[std::size_t(i)]; }
    double& operator[](int i) { return v[std::size_t(i)]; }
};
inline bool isLife(int t) {
    return t == lifeDriftGroup || t == lifeTapeGroup;
}
} // namespace anks
