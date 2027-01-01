#pragma once
// Briques MODULAR pour la Maschine+ (1.17.4) : un module du rack = un effet VST3 separe.
// Ici, seulement la liste des potards de chaque brique, dans l'ordre des pages de la Maschine (8 par page).
// Ne jamais changer l'ordre ni les identifiants : les sons Maschine enregistres retrouvent leurs potards ainsi.
// Les plages viennent de src/RackSchema.h ; le calcul du son est celui du rack (src/RackDsp.h), inchange.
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

struct Knob {
    const char* id;
    const char* name;
    Unit unit;
    void (*apply)(anks::RackParameters&, float);
    const char* list = "";
};

// Valeur de depart propre a la brique, quand celle du rack ne convient pas a un effet place seul.
struct Start {
    const char* id;
    float value;
};

struct Sheet {
    const char* name;
    std::vector<Knob> knobs;
    std::vector<Start> starts;
};

inline constexpr int lowestNote = 24, highestNote = 84, startNote = 45;

// Le melange et la sortie ferment toujours la premiere page.
inline Knob mixKnob() {
    return {"mix", "Melange", Unit::Percent, [](anks::RackParameters& p, float v) {
                p.mix = v;
            }};
}
inline Knob levelKnob() {
    return {"level", "Sortie", Unit::Decibel, [](anks::RackParameters& p, float v) {
                p.level = v;
            }};
}

Sheet bodySheet();
Sheet grainSheet();
Sheet filterSheet();
Sheet driveSheet();
Sheet crushSheet();
Sheet sheetOf(int type);

} // namespace brick
