// Les potards de chaque brique : voir BrickKnobs.h.
#include "BrickKnobs.h"

namespace brick {
using P = anks::RackParameters;

// La note remplace le clavier : un effet ne recoit pas les notes jouees sur l'instrument.
Sheet bodySheet() {
    return {"Double corps",
            {{"note", "Note", Unit::Note,
              [](P&, float) {
              }},
             {"b1_decay", "Reson. 1", Unit::Seconds,
              [](P& p, float v) {
                  p.body[0].decay = v;
              }},
             {"b2_decay", "Reson. 2", Unit::Seconds,
              [](P& p, float v) {
                  p.body[1].decay = v;
              }},
             {"b2_detune", "Accord 2", Unit::Cents,
              [](P& p, float v) {
                  p.body[1].detune = v;
              }},
             {"b1_brightness", "Brill. 1", Unit::Percent,
              [](P& p, float v) {
                  p.body[0].brightness = v;
              }},
             {"balance", "Balance", Unit::Percent,
              [](P& p, float v) {
                  p.balance = v;
              }},
             mixKnob(),
             levelKnob(),
             {"b1_detune", "Accord 1", Unit::Cents,
              [](P& p, float v) {
                  p.body[0].detune = v;
              }},
             {"b2_brightness", "Brill. 2", Unit::Percent,
              [](P& p, float v) {
                  p.body[1].brightness = v;
              }},
             {"b1_position", "Posit. 1", Unit::Percent,
              [](P& p, float v) {
                  p.body[0].position = v;
              }},
             {"b2_position", "Posit. 2", Unit::Percent,
              [](P& p, float v) {
                  p.body[1].position = v;
              }},
             {"b1_level", "Niveau 1", Unit::Decibel,
              [](P& p, float v) {
                  p.body[0].level = v;
              }},
             {"b2_level", "Niveau 2", Unit::Decibel,
              [](P& p, float v) {
                  p.body[1].level = v;
              }},
             {"b1_odd", "Impair 1", Unit::List, [](P& p, float v) { p.body[0].odd = v > .5f; }, "Non|Oui"},
             {"b2_odd", "Impair 2", Unit::List, [](P& p, float v) { p.body[1].odd = v > .5f; }, "Non|Oui"},
             {"b1_on", "Corps 1", Unit::List, [](P& p, float v) { p.body[0].on = v > .5f; }, "Coupe|Actif"},
             {"b2_on", "Corps 2", Unit::List, [](P& p, float v) { p.body[1].on = v > .5f; }, "Coupe|Actif"}},
            // Les corps resonnent tres fort sur un synthe entier : ils partent plus bas que dans le rack.
            {{"b1_level", -20}, {"b2_level", -20}}};
}

Sheet grainSheet() {
    return {
        "Granulaire",
        {{"grain_size", "Grain", Unit::Seconds,
          [](P& p, float v) {
              p.grainSize = v;
          }},
         {"density", "Densite", Unit::Plain,
          [](P& p, float v) {
              p.density = v;
          }},
         {"position", "Recul", Unit::Seconds,
          [](P& p, float v) {
              p.position = v;
          }},
         {"scatter", "Dispers.", Unit::Percent,
          [](P& p, float v) {
              p.scatter = v;
          }},
         {"pitch", "Hauteur", Unit::Semitones,
          [](P& p, float v) {
              p.pitch = v;
          }},
         {"grain_freeze", "Geler", Unit::List, [](P& p, float v) { p.grainFreeze = v > .5f; }, "Non|Oui"},
         mixKnob(),
         levelKnob(),
         {"grain_mode", "Mode", Unit::List, [](P& p, float v) { p.grainMode = int(v + .5f); },
          "Classique|Direct|Nuage|Synchro"},
         {"grain_scan", "Parcours", Unit::Plain,
          [](P& p, float v) {
              p.grainScan = v;
          }},
         {"grain_width", "Largeur", Unit::Percent,
          [](P& p, float v) {
              p.grainWidth = v;
          }},
         {"grain_softness", "Douceur", Unit::Percent,
          [](P& p, float v) {
              p.grainSoftness = v;
          }},
         {"grain_window", "Fenetre", Unit::List, [](P& p, float v) { p.grainWindow = int(v + .5f); },
          "Ronde|Triangle|Plateau"},
         {"grain_reverse", "Envers", Unit::List, [](P& p, float v) { p.grainReverse = v > .5f; }, "Non|Oui"}},
        {}};
}

static std::vector<Knob> eqKnobs() {
    return {{"eq1_freq", "Freq. 1", Unit::Hertz,
             [](P& p, float v) {
                 p.eqFrequency[0] = v;
             }},
            {"eq2_freq", "Freq. 2", Unit::Hertz,
             [](P& p, float v) {
                 p.eqFrequency[1] = v;
             }},
            {"eq3_freq", "Freq. 3", Unit::Hertz,
             [](P& p, float v) {
                 p.eqFrequency[2] = v;
             }},
            {"eq4_freq", "Freq. 4", Unit::Hertz,
             [](P& p, float v) {
                 p.eqFrequency[3] = v;
             }},
            {"eq1_gain", "Gain 1", Unit::Decibel,
             [](P& p, float v) {
                 p.eqGain[0] = v;
             }},
            {"eq2_gain", "Gain 2", Unit::Decibel,
             [](P& p, float v) {
                 p.eqGain[1] = v;
             }},
            {"eq3_gain", "Gain 3", Unit::Decibel,
             [](P& p, float v) {
                 p.eqGain[2] = v;
             }},
            {"eq4_gain", "Gain 4", Unit::Decibel, [](P& p, float v) {
                 p.eqGain[3] = v;
             }}};
}

Sheet filterSheet() {
    Sheet sheet{"Filtre",
                {{"filter_mode", "Mode", Unit::List, [](P& p, float v) { p.filterMode = int(v + .5f); },
                  "Passe-bas|Passe-haut|Bande|Rejet|EQ 4 bandes"},
                 {"cutoff", "Frequence", Unit::Hertz,
                  [](P& p, float v) {
                      p.cutoff = v;
                  }},
                 {"q", "Resonance", Unit::Plain,
                  [](P& p, float v) {
                      p.q = v;
                  }},
                 {"lfo_depth", "LFO dose", Unit::Plain,
                  [](P& p, float v) {
                      p.lfoDepth = v;
                  }},
                 {"lfo_rate", "LFO vit.", Unit::Hertz,
                  [](P& p, float v) {
                      p.lfoRate = v;
                  }},
                 {"filter_follow", "Suivi", Unit::Plain,
                  [](P& p, float v) {
                      p.filterFollow = v;
                  }},
                 mixKnob(),
                 levelKnob(),
                 {"filter_morph", "Morph", Unit::Percent,
                  [](P& p, float v) {
                      p.filterMorph = v;
                  }},
                 {"lfo_shape", "LFO forme", Unit::List, [](P& p, float v) { p.lfoShape = int(v + .5f); },
                  "Sinus|Triangle"},
                 {"lfo_sync", "LFO sync", Unit::List, [](P& p, float v) { p.lfoSync = v > .5f; }, "Non|Oui"},
                 {"lfo_beats", "LFO temps", Unit::Plain,
                  [](P& p, float v) {
                      p.lfoBeats = v;
                  }},
                 {"eq1_q", "EQ Q 1", Unit::Plain,
                  [](P& p, float v) {
                      p.eqQ[0] = v;
                  }},
                 {"eq2_q", "EQ Q 2", Unit::Plain,
                  [](P& p, float v) {
                      p.eqQ[1] = v;
                  }},
                 {"eq3_q", "EQ Q 3", Unit::Plain,
                  [](P& p, float v) {
                      p.eqQ[2] = v;
                  }},
                 {"eq4_q", "EQ Q 4", Unit::Plain,
                  [](P& p, float v) {
                      p.eqQ[3] = v;
                  }}},
                {{"mix", 1}}};
    for (const auto& knob : eqKnobs())
        sheet.knobs.push_back(knob);
    sheet.knobs.push_back({"eq_shift", "EQ depl.", Unit::Semitones, [](P& p, float v) {
                               p.eqShift = v;
                           }});
    sheet.knobs.push_back({"eq_width", "EQ larg.", Unit::Plain, [](P& p, float v) {
                               p.eqWidth = v;
                           }});
    return sheet;
}

Sheet driveSheet() {
    return {"Saturation",
            {{"disto_mode", "Type", Unit::List, [](P& p, float v) { p.distoMode = int(v + .5f); },
              "Doux|Dur|Repli"},
             {"drive", "Drive", Unit::Decibel,
              [](P& p, float v) {
                  p.drive = v;
              }},
             {"tone", "Couleur", Unit::Hertz,
              [](P& p, float v) {
                  p.tone = v;
              }},
             {"input_hp", "Coupe-bas", Unit::Hertz,
              [](P& p, float v) {
                  p.inputHighpass = v;
              }},
             {"disto_bias", "Biais", Unit::Percent,
              [](P& p, float v) {
                  p.distoBias = v;
              }},
             {"disto_asym", "Asymetrie", Unit::Percent,
              [](P& p, float v) {
                  p.distoAsym = v;
              }},
             mixKnob(),
             levelKnob()},
            {{"mix", 1}}};
}

Sheet crushSheet() {
    return {"Bitcrusher",
            {{"fx_bits", "Bits", Unit::Plain,
              [](P& p, float v) {
                  p.fxBits = v;
              }},
             {"fx_hold", "Reduction", Unit::Plain,
              [](P& p, float v) {
                  p.fxHold = v;
              }},
             {"crush_drive", "Entree", Unit::Decibel,
              [](P& p, float v) {
                  p.crushDrive = v;
              }},
             {"color", "Couleur", Unit::Hertz,
              [](P& p, float v) {
                  p.color = v;
              }},
             {"crush_jitter", "Instable", Unit::Percent,
              [](P& p, float v) {
                  p.crushJitter = v;
              }},
             {"crush_dither", "Dither", Unit::Percent,
              [](P& p, float v) {
                  p.crushDither = v;
              }},
             mixKnob(),
             levelKnob()},
            {{"mix", 1}}};
}

Sheet sheetOf(int type) {
    namespace Module = anks::Module;
    if (type == Module::Resonator)
        return bodySheet();
    if (type == Module::Granular)
        return grainSheet();
    if (type == Module::Filter)
        return filterSheet();
    if (type == Module::Saturation)
        return driveSheet();
    return crushSheet();
}

} // namespace brick
