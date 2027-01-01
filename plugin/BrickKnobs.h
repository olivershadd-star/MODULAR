#pragma once
// MODULAR BRIQUE (1.17.6) : les 23 briques et leurs reglages, dans l'ordre des potards.
// Les plages viennent de src/RackSchema.h, src/LightSchema.h et src/LifeSchema.h ; le calcul du son est celui
// du rack (src/RackDsp.h), inchange. Les identifiants servent a la sauvegarde : ne jamais les renommer.
#include <cstddef>
#include <vector>
#include "RackTypes.h"

namespace brick {

enum class Unit {
    Percent,
    Hertz,
    Decibel,
    Seconds,
    Cents,
    Semitones,
    Plain,
    Note,
    List
};

struct Field {
    const char* id;
    const char* name;
    Unit unit;
    void (*apply)(anks::RackParameters&, float);
    const char* list = "";
};

struct Start {
    const char* id;
    float value;
};

struct Sheet {
    int type;
    const char* name;
    std::vector<Field> fields; // sans Melange ni Sortie, communs a toutes les briques
    std::vector<Start> starts; // valeurs de depart propres a un effet pose derriere un synthe entier
};

inline constexpr int lowestNote = 24, highestNote = 84, startNote = 45;

const std::vector<Sheet>& sheets();
const anks::RackField* fieldOf(const char* id);

} // namespace brick
