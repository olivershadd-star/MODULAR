#pragma once
#include "OscTypes.h"
#include <array>
#include <cstddef>
namespace anks {
// 1.16.0 : les 16 reglages (page Forme) de chaque type d'oscillateur. Chaque type a ses propres reglages
// du plug-in (oa_an_01 ... ob_ex_16) : changer de type puis revenir retrouve les valeurs, et Ableton les
// automatise comme les autres. Le type Historique garde les anciens reglages (osc_morph, oa_width...).
// Les noms sont en UTF-8 (accents) : l'interface les lit avec juce::String::fromUTF8.
enum class OscUnit {
    Percent,
    Bipolar,
    Hz,
    Cents,
    Ms,
    Seconds,
    Count,
    Choice,
    Semis,
    Db,
    Ratio
};
struct OscKnob {
    const char* label;
    float min, max, step, initial, skew;
    OscUnit unit;
    const char* const* names = nullptr; // noms des choix (unite Choice)
};
inline constexpr int oscKnobCount = 16;
using OscKnobs = std::array<OscKnob, oscKnobCount>;
using OscValues = std::array<double, oscKnobCount>;
namespace oscnames {
inline constexpr const char* pwmShape[] = {"Sinus", "Hasard doux"};
inline constexpr const char* tables[] = {"Classique", "Scie > carré", "Impulsion", "Sync",    "Repli",
                                         "Formant",   "Growl",        "Métal",     "Digital", "Creux",
                                         "Crush",     "Réso",         "Bruit",     "Ma table"};
inline constexpr int tableCount = 14;
inline constexpr const char* motion[] = {"Triangle", "Hasard", "Un passage"};
inline constexpr const char* reading[] = {"Lissée", "Escalier"};
inline constexpr const char* fmRatios[] = {"0,5",  "1",    "1,5",  "2",    "2,5",  "3",    "3,5",  "4",
                                           "5",    "6",    "7",    "8",    "9",    "11",   "13",   "1,41",
                                           "1,73", "2,24", "2,76", "3,14", "3,59", "4,19", "5,40", "7,13"};
inline constexpr double fmRatioValues[] = {0.5, 1,  1.5,  2,    2.5,  3,    3.5,  4,    5,    6,    7,   8, 9,
                                           11,  13, 1.41, 1.73, 2.24, 2.76, 3.14, 3.59, 4.19, 5.40, 7.13};
inline constexpr const char* fmRouting[] = {"M1 > P", "M2 > M1 > P", "M1 + M2 > P"};
inline constexpr const char* yesNo[] = {"Non", "Oui"};
inline constexpr const char* fmShape[] = {"Sinus", "Triangle", "Scie"};
inline constexpr const char* formantModel[] = {"Formant", "VOSIM", "Voyelles"};
inline constexpr const char* noiseColor[] = {"Blanc", "Rose", "Brun", "Crépitement", "Métal"};
inline constexpr const char* dirtyShape[] = {"Scie",  "Impulsion", "Triangle",
                                             "Sinus", "Escalier",  "Chiptune"};
inline constexpr const char* arpeggio[] = {
    "Aucun", "Octave", "Quinte", "Tierce majeure", "Tierce mineure", "Accord majeur", "Accord mineur"};
inline constexpr const char* exciteType[] = {"Clic",       "Impulsion", "Coup de bruit",
                                             "Coup de FM", "Balayage",  "Claques"};
} // namespace oscnames
// Analogique : triangle > scie > carre, largeur sur toute la course (forme variable facon Plaits).
inline constexpr OscKnobs analogKnobs{{
    {"Forme", 0, 1, .001f, .5f, 1, OscUnit::Percent},
    {"Largeur", .05f, .95f, .001f, .5f, 1, OscUnit::Percent},
    {"PWM vitesse", .02f, 20, .01f, .5f, .3f, OscUnit::Hz},
    {"PWM quantité", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"PWM forme", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Repli", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Asymétrie", -1, 1, .001f, 0, 1, OscUnit::Bipolar},
    {"Brillance", 0, 1, .001f, 1, 1, OscUnit::Percent},
    {"Saturation", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Unisson voix", 1, 4, 1, 1, 1, OscUnit::Count},
    {"Unisson écart", 0, 50, .1f, 12, 1, OscUnit::Cents},
    {"Unisson phases", 0, 1, .001f, 1, 1, OscUnit::Percent},
    {"Env vers Forme", -1, 1, .001f, 0, 1, OscUnit::Bipolar},
    {"Env vers Largeur", -1, 1, .001f, 0, 1, OscUnit::Bipolar},
    {"Instabilité", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Dérive de forme", 0, 1, .001f, 0, 1, OscUnit::Percent},
}};
// Table d'onde : 12 tables calculees de RMC7, la table classique de MODULAR et la table de l'utilisateur.
inline constexpr OscKnobs tableKnobs{{
    {"Table", 0, 13, 1, 1, 1, OscUnit::Choice, oscnames::tables},
    {"Position", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Mouvement vitesse", .02f, 10, .01f, .3f, .3f, OscUnit::Hz},
    {"Mouvement quantité", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Mouvement forme", 0, 2, 1, 0, 1, OscUnit::Choice, oscnames::motion},
    {"Env vers Position", -1, 1, .001f, 0, 1, OscUnit::Bipolar},
    {"Lecture", 0, 1, 1, 0, 1, OscUnit::Choice, oscnames::reading},
    {"Inclinaison horizontale", -1, 1, .001f, 0, 1, OscUnit::Bipolar},
    {"Inclinaison verticale", -1, 1, .001f, 0, 1, OscUnit::Bipolar},
    {"Formant", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Saturation", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Repli", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Brillance", 0, 1, .001f, 1, 1, OscUnit::Percent},
    {"Unisson voix", 1, 4, 1, 1, 1, OscUnit::Count},
    {"Unisson écart", 0, 50, .1f, 12, 1, OscUnit::Cents},
    {"Unisson phases", 0, 1, .001f, 1, 1, OscUnit::Percent},
}};
// FM : une porteuse (P) et deux modulateurs (M1, M2), une enveloppe propre a l'intensite.
inline constexpr OscKnobs fmKnobs{{
    {"Rapport M1", 0, 23, 1, 3, 1, OscUnit::Choice, oscnames::fmRatios},
    {"Rapport fin M1", -100, 100, .1f, 0, 1, OscUnit::Cents},
    {"Intensité M1", 0, 8, .001f, 1.5f, .6f, OscUnit::Ratio},
    {"Rapport M2", 0, 23, 1, 1, 1, OscUnit::Choice, oscnames::fmRatios},
    {"Intensité M2", 0, 8, .001f, 0, .6f, OscUnit::Ratio},
    {"Branchement", 0, 2, 1, 0, 1, OscUnit::Choice, oscnames::fmRouting},
    {"Retour", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Fréquence fixe M1", 0, 1, 1, 0, 1, OscUnit::Choice, oscnames::yesNo},
    {"Attaque intensité", 0, 2, .001f, 0, .4f, OscUnit::Seconds},
    {"Déclin intensité", .005f, 8, .001f, .6f, .4f, OscUnit::Seconds},
    {"Maintien intensité", 0, 1, .001f, 1, 1, OscUnit::Percent},
    {"Vélocité vers intensité", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Forme du modulateur", 0, 2, 1, 0, 1, OscUnit::Choice, oscnames::fmShape},
    {"Suivi clavier intensité", -1, 1, .001f, 0, 1, OscUnit::Bipolar},
    {"Brillance", 0, 1, .001f, 1, 1, OscUnit::Percent},
    {"Phase des opérateurs", 0, 1, .001f, 0, 1, OscUnit::Percent},
}};
// Formant : formant simple, VOSIM (deux formants) ou trois formants de voyelles (a, e, i, o, u).
inline constexpr OscKnobs formantKnobs{{
    {"Modèle", 0, 2, 1, 2, 1, OscUnit::Choice, oscnames::formantModel},
    {"Formant 1", 100, 4000, 1, 700, .3f, OscUnit::Hz},
    {"Formant 2", 100, 5000, 1, 1200, .3f, OscUnit::Hz},
    {"Voyelle", 0, 4, .001f, 0, 1, OscUnit::Ratio},
    {"Largeur des formants", 0, 1, .001f, .5f, 1, OscUnit::Percent},
    {"Suivi de la note", 0, 1, .001f, .3f, 1, OscUnit::Percent},
    {"Forme de la fenêtre", 0, 1, .001f, .5f, 1, OscUnit::Percent},
    {"Brillance", 0, 1, .001f, 1, 1, OscUnit::Percent},
    {"Mouvement voyelle vitesse", .02f, 10, .01f, .4f, .3f, OscUnit::Hz},
    {"Mouvement voyelle quantité", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Env vers Voyelle", -1, 1, .001f, 0, 1, OscUnit::Bipolar},
    {"Env vers Formant 1", -1, 1, .001f, 0, 1, OscUnit::Bipolar},
    {"Souffle", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Unisson voix", 1, 4, 1, 1, 1, OscUnit::Count},
    {"Unisson écart", 0, 50, .1f, 12, 1, OscUnit::Cents},
    {"Saturation", 0, 1, .001f, 0, 1, OscUnit::Percent},
}};
// Bruit : cinq couleurs, filtre qui peut suivre la note, bruit echantillonne (horloge).
inline constexpr OscKnobs noiseKnobs{{
    {"Couleur", 0, 4, 1, 0, 1, OscUnit::Choice, oscnames::noiseColor},
    {"Filtre centre", 20, 18000, 1, 2000, .25f, OscUnit::Hz},
    {"Filtre largeur", 0, 1, .001f, 1, 1, OscUnit::Percent},
    {"Filtre résonance", 0, 1, .001f, .2f, 1, OscUnit::Percent},
    {"Suivi de la note", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Horloge", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Corrélation", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Densité du crépitement", 0, 1, .001f, .3f, 1, OscUnit::Percent},
    {"Hauteur du métal", .25f, 4, .001f, 1, .5f, OscUnit::Ratio},
    {"Étirement du métal", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Env vers filtre", -1, 1, .001f, 0, 1, OscUnit::Bipolar},
    {"Mouvement filtre vitesse", .02f, 10, .01f, .3f, .3f, OscUnit::Hz},
    {"Mouvement filtre quantité", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Coupe-bas", 20, 2000, 1, 20, .3f, OscUnit::Hz},
    {"Coupe-haut", 500, 20000, 1, 20000, .3f, OscUnit::Hz},
    {"Gain", -12, 12, .1f, 0, 1, OscUnit::Db},
}};
// Numerique sale : formes volontairement non lissees, repli, masque de bits, reduction de bits.
inline constexpr OscKnobs dirtyKnobs{{
    {"Forme", 0, 5, 1, 0, 1, OscUnit::Choice, oscnames::dirtyShape},
    {"Repli", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Masque de bits", 0, 255, 1, 0, 1, OscUnit::Count},
    {"Seuil", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Réduction de bits", 1, 16, 1, 16, 1, OscUnit::Count},
    {"Réduction de fréquence", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Marches", 2, 64, 1, 16, 1, OscUnit::Count},
    {"Largeur", .05f, .95f, .001f, .5f, 1, OscUnit::Percent},
    {"Arpège", 0, 6, 1, 0, 1, OscUnit::Choice, oscnames::arpeggio},
    {"Arpège vitesse", 1, 60, .1f, 15, .5f, OscUnit::Hz},
    {"Env vers Masque", -1, 1, .001f, 0, 1, OscUnit::Bipolar},
    {"Env vers Repli", -1, 1, .001f, 0, 1, OscUnit::Bipolar},
    {"Mouvement vitesse", .02f, 10, .01f, .3f, .3f, OscUnit::Hz},
    {"Mouvement quantité", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Coupe-haut", 500, 20000, 1, 20000, .3f, OscUnit::Hz},
    {"Gain", -12, 12, .1f, 0, 1, OscUnit::Db},
}};
// Excitation : le marteau du Double corps. Un coup court a chaque note, une tenue en option.
inline constexpr OscKnobs exciteKnobs{{
    {"Type", 0, 5, 1, 2, 1, OscUnit::Choice, oscnames::exciteType},
    {"Durée", .5f, 200, .1f, 5, .4f, OscUnit::Ms},
    {"Couleur", 0, 1, .001f, .7f, 1, OscUnit::Percent},
    {"Hauteur du coup", -48, 48, .01f, 0, 1, OscUnit::Semis},
    {"Chute de hauteur", 0, 48, .01f, 12, 1, OscUnit::Semis},
    {"Temps de chute", 1, 500, .1f, 30, .4f, OscUnit::Ms},
    {"Nombre de claques", 1, 6, 1, 1, 1, OscUnit::Count},
    {"Écart entre claques", 2, 40, .1f, 10, 1, OscUnit::Ms},
    {"Hasard des claques", 0, 1, .001f, .3f, 1, OscUnit::Percent},
    {"Déclin des claques", 1, 100, .1f, 8, .5f, OscUnit::Ms},
    {"Tenue", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Couleur de la tenue", 0, 1, .001f, .5f, 1, OscUnit::Percent},
    {"Vélocité vers couleur", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Vélocité vers durée", 0, 1, .001f, 0, 1, OscUnit::Percent},
    {"Coupe-bas", 20, 2000, 1, 20, .3f, OscUnit::Hz},
    {"Coupe-haut", 500, 20000, 1, 20000, .3f, OscUnit::Hz},
}};
// Reglages d'un type ; nullptr pour Historique (il garde ses anciens reglages).
inline const OscKnobs* oscKnobs(OscType t) {
    switch (t) {
        case OscType::Analogique:
            return &analogKnobs;
        case OscType::TableOnde:
            return &tableKnobs;
        case OscType::Fm:
            return &fmKnobs;
        case OscType::Formant:
            return &formantKnobs;
        case OscType::Bruit:
            return &noiseKnobs;
        case OscType::NumeriqueSale:
            return &dirtyKnobs;
        case OscType::Excitation:
            return &exciteKnobs;
        case OscType::Historique:
            break;
    }
    return nullptr;
}
// Reglage principal (Forme) et secondaire (Largeur) de chaque type, vises par la Poly Mod (-1 : aucun).
struct OscMainKnobs {
    int shape, width;
};
inline OscMainKnobs oscMainKnobs(OscType t) {
    switch (t) {
        case OscType::Analogique:
            return {0, 1};
        case OscType::TableOnde:
            return {1, 7};
        case OscType::Fm:
            return {2, 4};
        case OscType::Formant:
            return {1, 3};
        case OscType::Bruit:
            return {1, 2};
        case OscType::NumeriqueSale:
            return {1, 7};
        case OscType::Excitation:
            return {2, 1};
        case OscType::Historique:
            break;
    }
    return {-1, -1};
}
inline OscValues oscDefaults(OscType t) {
    OscValues v{};
    if (const auto* k = oscKnobs(t))
        for (size_t i = 0; i < size_t(oscKnobCount); ++i)
            v[i] = (*k)[i].initial;
    return v;
}
} // namespace anks
