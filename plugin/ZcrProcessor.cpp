// MODULAR ZCR, le moteur complet de la RMC7 : voir ZcrProcessor.h.
#include "ZcrProcessor.h"

namespace zcr {
using namespace mcr7;
namespace {

juce::StringArray words(const char* list) {
    return juce::StringArray::fromTokens(list, "|", "");
}

// Les mots de la RMC7, en court et en francais quand il y a la place.
juce::String shown(const ParamDef& def, int value) {
    const auto text = formatParam(def, value);
    if (text == "ON")
        return "Oui";
    if (text == "OFF")
        return "Non";
    return text;
}

Snapshot photograph(const ToneData& tone) {
    Snapshot s;
    for (int i = 0; i < ToneP::Count; ++i)
        s.common[size_t(i)] = tone.common.get(i);
    for (int part = 0; part < kNumPartials; ++part)
        for (int i = 0; i < PartialP::Count; ++i)
            s.partial[size_t(part)][size_t(i)] = tone.getP(part, i);
    s.effect = tone.mfx.type.load();
    for (int i = 0; i < kMfxParams; ++i)
        s.effectValue[size_t(i)] = tone.mfx.get(i);
    return s;
}

void restore(const Snapshot& s, ToneData& tone) {
    for (int i = 0; i < ToneP::Count; ++i)
        tone.set(i, s.common[size_t(i)]);
    for (int part = 0; part < kNumPartials; ++part)
        for (int i = 0; i < PartialP::Count; ++i)
            tone.setP(part, i, s.partial[size_t(part)][size_t(i)]);
    tone.mfx.type = s.effect;
    for (int i = 0; i < kMfxParams; ++i)
        tone.mfx.p[size_t(i)] = s.effectValue[size_t(i)];
}

// Les reglages propres a chaque source, dans l'ordre des potards Source 1 a 7.
struct SourceKnob {
    int id;
    const char* name;
};
const std::vector<SourceKnob>& sourceKnobs(int type) {
    using namespace PartialP;
    static const std::vector<std::vector<SourceKnob>> all{
        {{VaWave, "Onde"}, {PulseWidth, "Impuls."}, {PwmDepth, "PWM"}, {OscGain, "Gain"}},
        {},
        {{SsawDetune, "Desacc."}, {OscGain, "Gain"}},
        {{NoiseColor, "Bruit"}, {OscGain, "Gain"}},
        {{FmRatio, "Rapport"},
         {FmIndex, "Intens."},
         {FmFeedback, "Retour"},
         {FmEnvDepth, "Env"},
         {FmDecay, "Declin"},
         {FmFine, "Fin"},
         {OscGain, "Gain"}},
        {{WtTable, "Table"}, {WtPos, "Position"}, {WtLfo, "LFO 1"}, {WtEnv, "Env"}, {OscGain, "Gain"}},
        {{PlkExcite, "Frappe"},
         {PlkBright, "Brill."},
         {PlkDecay, "Duree"},
         {PlkStiff, "Raideur"},
         {OscGain, "Gain"}},
        {{MetModel, "Modele"},
         {MetDecay, "Duree"},
         {MetBright, "Brill."},
         {MetInharm, "Inharm."},
         {OscGain, "Gain"}}};
    return all[size_t(juce::jlimit(0, int(all.size()) - 1, type))];
}
// La source PCM attend un fichier : elle n'est pas proposee.
constexpr int offeredSources[] = {Choices::OscVA, Choices::OscSuperSaw, Choices::OscNoise, Choices::OscFM,
                                  Choices::OscWT, Choices::OscPluck,    Choices::OscMetal};
int placeOfSource(int type) {
    for (int i = 0; i < int(std::size(offeredSources)); ++i)
        if (offeredSources[i] == type)
            return i;
    return 0;
}
} // namespace

const Bank& Bank::shared() {
    static const Bank bank = [] {
        Bank made;
        auto tone = std::make_unique<ToneData>();
        for (int i = 0; i < numTonePresets(); ++i) {
            applyTonePreset(*tone, i);
            made.sounds.push_back(photograph(*tone));
            made.names.push_back(board::plain(juce::String::fromUTF8(tonePresetName(i))));
            const auto group = board::plain(juce::String::fromUTF8(tonePresetCategory(i)));
            auto found = std::find_if(made.families.begin(), made.families.end(),
                                      [&](const Family& f) { return f.name == group; });
            if (found == made.families.end())
                found = made.families.insert(made.families.end(), Family{group, {}});
            found->sounds.push_back(i);
        }
        return made;
    }();
    return bank;
}

Processor::Processor() : board::Processor(false, "MODULAR ZCR"), track(std::make_unique<Track>()) {
    track->resetSound();
    loadSound(0, 0);
    addSoundPage();
    addShapePage();
    addEffectPage();
    addLinkPage();
    addLayerPages();
    addEnvelopePages();
    addMotionPages();
    addMatrixPages();
}

int Processor::current() const {
    const auto& sounds = Bank::shared().families[size_t(family.load())].sounds;
    return sounds[size_t(juce::jlimit(0, int(sounds.size()) - 1, sound.load()))];
}

void Processor::loadSound(int newFamily, int newPlace) {
    const auto& families = Bank::shared().families;
    family = juce::jlimit(0, int(families.size()) - 1, newFamily);
    sound = juce::jlimit(0, int(families[size_t(family.load())].sounds.size()) - 1, newPlace);
    restore(Bank::shared().sounds[size_t(current())], track->tone);
    // On travaille d'abord la premiere couche allumee.
    layer = 0;
    for (int part = kNumPartials - 1; part >= 0; --part)
        if (track->tone.getP(part, PartialP::Switch))
            layer = part;
}

void Processor::addValue(const char* id, const char* name, const Def& def, std::function<int()> get,
                         std::function<void(int)> set) {
    const int count = def.max - def.min + 1, low = def.min;
    const auto* shape = &def;
    add({id, name, count <= 30 ? count : 0, [get, low, count] { return board::place(get() - low, count); },
         [get, set, low, count](float v) {
             const int value = low + board::choice(v, count);
             if (value != get())
                 set(value);
         },
         [shape, low, count](float v) {
             return shown(*shape, low + board::choice(v, count));
         }});
}

void Processor::addCommon(const char* id, const char* name, int index) {
    addValue(
        id, name, toneDefs[index], [this, index] { return track->tone.common.get(index); },
        [this, index](int value) { track->tone.set(index, value); });
}

void Processor::addPartial(const char* id, const char* name, int index) {
    addValue(
        id, name, partialDefs[index], [this, index] { return partial(index); },
        [this, index](int value) { setPartial(index, value); });
}

void Processor::addList(const char* id, const char* name, juce::StringArray list, std::function<int()> get,
                        std::function<void(int)> set) {
    const int count = list.size();
    add({id, name, count, [get, count] { return board::place(get(), count); },
         [get, set, count](float v) {
             const int value = board::choice(v, count);
             if (value != get())
                 set(value);
         },
         [list, count](float v) {
             return list[board::choice(v, count)];
         }});
}

// Page 1 : la famille, et le son juste a cote.
void Processor::addSoundPage() {
    juce::StringArray groups;
    for (const auto& each : Bank::shared().families)
        groups.add(each.name);
    addList(
        "famille", "Famille", groups, [this] { return family.load(); },
        [this](int value) { loadSound(value, 0); });
    const auto size = [this] {
        return int(Bank::shared().families[size_t(family.load())].sounds.size());
    };
    add({"son", "Son", 0, [this, size] { return board::place(sound, size()); },
         [this, size](float v) {
             const int value = board::choice(v, size());
             if (value != sound)
                 loadSound(family, value);
         },
         [this, size](float v) {
             const auto& bank = Bank::shared();
             const int value = board::choice(v, size());
             return bank.names[size_t(bank.families[size_t(family.load())].sounds[size_t(value)])];
         }});
    addCommon("level", "Niveau", ToneP::Level);
    addCommon("octave", "Octave", ToneP::Octave);
    addCommon("monoPoly", "Mono/Poly", ToneP::MonoPoly);
    addList(
        "unisson", "Unisson", words("Non|2|3|4|5|6|7|8"),
        [this] {
            return track->tone.common.get(ToneP::UnisonSw) ? track->tone.common.get(ToneP::UnisonSize) - 1
                                                           : 0;
        },
        [this](int value) {
            track->tone.set(ToneP::UnisonSw, value > 0);
            if (value > 0)
                track->tone.set(ToneP::UnisonSize, value + 1);
        });
    addCommon("uniDetune", "Desaccord", ToneP::UnisonDetune);
    static const Def glide{"", "", "", 0, 1023, 0, Fmt::Number};
    addValue(
        "glisse", "Glisse", glide,
        [this] {
            return track->tone.common.get(ToneP::PortaSw) ? track->tone.common.get(ToneP::PortaTime) : 0;
        },
        [this](int value) {
            track->tone.set(ToneP::PortaSw, value > 0);
            if (value > 0)
                track->tone.set(ToneP::PortaTime, value);
        });
}

// Page 2 : ces potards agissent sur les 4 couches a la fois.
void Processor::addShapePage() {
    addCommon("cutOfs", "Filtre", ToneP::CutoffOfs);
    addCommon("resOfs", "Resonance", ToneP::ResoOfs);
    addCommon("attOfs", "Attaque", ToneP::AttackOfs);
    addCommon("decOfs", "Declin", ToneP::DecayOfs);
    addCommon("susOfs", "Maintien", ToneP::SustainOfs);
    addCommon("relOfs", "Relache", ToneP::ReleaseOfs);
    addCommon("drvOfs", "Drive", ToneP::DriveOfs);
    addCommon("toneOfs", "Couleur", ToneP::ToneOfs);
}

void Processor::addEffectPage() {
    juce::StringArray kinds;
    for (int i = 0; i < Mfx::NumTypes; ++i)
        kinds.add(i == 0 ? juce::String("Aucun") : juce::String(Mfx::info(i).name));
    auto& slot = track->tone.mfx;
    addList(
        "mfx", "Multi-FX", kinds, [&slot] { return slot.type.load(); },
        [&slot](int value) { Mfx::setType(slot, value); });
    static const char* ids[] = {"fx1", "fx2", "fx3", "fx4", "fx5", "fx6", "fx7", "fx8", "fx9", "fx10"};
    static const char* names[] = {"FX 1", "FX 2", "FX 3", "FX 4", "FX 5",
                                  "FX 6", "FX 7", "FX 8", "FX 9", "FX 10"};
    for (int i = 0; i < kMfxParams; ++i) {
        const auto def = [&slot, i]() -> const Def* {
            const auto& info = Mfx::info(slot.type.load());
            return i < info.numParams ? &info.params[i] : nullptr;
        };
        add({ids[i], names[i], 0,
             [&slot, i, def] {
                 const auto* d = def();
                 return d ? board::place(slot.get(i) - d->min, d->max - d->min + 1) : 0.f;
             },
             [&slot, i, def](float v) {
                 if (const auto* d = def())
                     Mfx::setParam(slot, i, d->min + board::choice(v, d->max - d->min + 1));
             },
             [def](float v) {
                 const auto* d = def();
                 return d ? juce::String(d->name).upToFirstOccurrenceOf(" (", false, false) + " " +
                                shown(*d, d->min + board::choice(v, d->max - d->min + 1))
                          : juce::String("-");
             }});
    }
    // Le reste de la page 4 : le mouvement general du son.
    addCommon("fenvOfs", "Env filtre", ToneP::FenvDepthOfs);
    addCommon("lfoRateOfs", "LFO vit.", ToneP::LfoRateOfs);
    addCommon("lfoPchOfs", "LFO haut.", ToneP::LfoPitchOfs);
    addCommon("lfoFltOfs", "LFO filtre", ToneP::LfoFilterOfs);
    addCommon("lfoAmpOfs", "LFO volume", ToneP::LfoAmpOfs);
}

void Processor::addLinkPage() {
    addCommon("struct12", "Lien 1-2", ToneP::Struct12);
    addCommon("xmod12", "XMod 1-2", ToneP::Xmod12);
    addCommon("ring12", "Ring 1-2", ToneP::Ring12);
    addCommon("struct34", "Lien 3-4", ToneP::Struct34);
    addCommon("xmod34", "XMod 3-4", ToneP::Xmod34);
    addCommon("ring34", "Ring 3-4", ToneP::Ring34);
    addCommon("uniSpread", "Largeur", ToneP::UnisonSpread);
    addCommon("analogFeel", "Analogique", ToneP::AnalogFeel);
}

void Processor::addSourceKnob(int place) {
    static const char* ids[] = {"src1", "src2", "src3", "src4", "src5", "src6", "src7"};
    static const char* names[] = {"Source 1", "Source 2", "Source 3", "Source 4",
                                  "Source 5", "Source 6", "Source 7"};
    const auto which = [this, place]() -> const SourceKnob* {
        const auto& list = sourceKnobs(partial(PartialP::OscType));
        return place < int(list.size()) ? &list[size_t(place)] : nullptr;
    };
    add({ids[place], names[place], 0,
         [this, which] {
             const auto* k = which();
             if (k == nullptr)
                 return 0.f;
             const auto& d = partialDefs[k->id];
             return board::place(partial(k->id) - d.min, d.max - d.min + 1);
         },
         [this, which](float v) {
             if (const auto* k = which()) {
                 const auto& d = partialDefs[k->id];
                 setPartial(k->id, d.min + board::choice(v, d.max - d.min + 1));
             }
         },
         [which](float v) {
             const auto* k = which();
             if (k == nullptr)
                 return juce::String("-");
             const auto& d = partialDefs[k->id];
             return juce::String(k->name) + " " + shown(d, d.min + board::choice(v, d.max - d.min + 1));
         }});
}

// A partir d'ici, tout agit sur la couche choisie par le potard Couche.
void Processor::addLayerPages() {
    using namespace PartialP;
    addList(
        "couche", "Couche", words("1|2|3|4"), [this] { return layer.load(); },
        [this](int value) { layer = value; });
    addPartial("sw", "Allumee", Switch);
    addList(
        "oscType", "Source", words("Analogique|SuperSaw|Bruit|FM|Table|Corde|Metal"),
        [this] { return placeOfSource(partial(OscType)); },
        [this](int value) { setPartial(OscType, offeredSources[value]); });
    addPartial("ampLvl", "Niveau", AmpLevel);
    addPartial("coarse", "Hauteur", Coarse);
    addPartial("fine", "Fin", Fine);
    addPartial("ampPan", "Pan", AmpPan);
    addPartial("ampVel", "Velocite", AmpVelSens);
    for (int place = 0; place < 7; ++place)
        addSourceKnob(place);
    addPartial("penvDpt", "Chute", PenvDepth);
    addList(
        "filtre", "Filtre", words("Aucun|P-bas|Bande|P-haut|Pic|Peigne|Formant|JP|M|P"),
        [this] { return partial(FltModel) == Choices::ModelVCF ? 7 + partial(VcfType) : partial(TvfType); },
        [this](int value) {
            setPartial(FltModel, value >= 7 ? Choices::ModelVCF : Choices::ModelTVF);
            setPartial(value >= 7 ? VcfType : TvfType, value >= 7 ? value - 7 : value);
        });
    addPartial("cutoff", "Coupure", Cutoff);
    addPartial("reso", "Resonance", Reso);
    addPartial("slope", "Pente", FltSlope);
    addPartial("hpf", "Coupe-bas", HpfCutoff);
    addPartial("keyfol", "Clavier", Keyfollow);
    addPartial("drvType", "Satur.", DriveType);
    addPartial("drive", "Drive", Drive);
}

void Processor::addEnvelopePages() {
    using namespace PartialP;
    addPartial("aenvT1", "Vol T1 att", AenvT1);
    addPartial("aenvL1", "Vol N1", AenvL1);
    addPartial("aenvT2", "Vol T2", AenvT2);
    addPartial("aenvL2", "Vol N2", AenvL2);
    addPartial("aenvT3", "Vol T3", AenvT3);
    addPartial("aenvL3", "Vol N3 mnt", AenvL3);
    addPartial("aenvT4", "Vol T4 rel", AenvT4);
    addPartial("fenvDpt", "Flt dose", FenvDepth);
    addPartial("fenvT1", "Flt T1 att", FenvT1);
    addPartial("fenvL1", "Flt N1", FenvL1);
    addPartial("fenvT2", "Flt T2", FenvT2);
    addPartial("fenvL2", "Flt N2", FenvL2);
    addPartial("fenvT3", "Flt T3", FenvT3);
    addPartial("fenvL3", "Flt N3 mnt", FenvL3);
    addPartial("fenvT4", "Flt T4 rel", FenvT4);
    addPartial("fenvVel", "Flt veloc.", FenvVelSens);
    addPartial("penvT1", "Haut T1", PenvT1);
    addPartial("penvL1", "Haut N1", PenvL1);
    addPartial("penvT2", "Haut T2", PenvT2);
    addPartial("penvL2", "Haut N2", PenvL2);
    addPartial("penvT3", "Haut T3", PenvT3);
    addPartial("penvL3", "Haut N3", PenvL3);
    addPartial("penvT4", "Haut T4", PenvT4);
    addPartial("penvVel", "Haut vel.", PenvVelSens);
    addPartial("fenvL0", "Flt N0", FenvL0);
    addPartial("fenvL4", "Flt N4", FenvL4);
    addPartial("penvL0", "Haut N0", PenvL0);
    addPartial("penvL4", "Haut N4", PenvL4);
    addPartial("eqLow", "EQ grave", EqLow);
    addPartial("eqMid", "EQ medium", EqMid);
    addPartial("eqHigh", "EQ aigu", EqHigh);
    addCommon("pan", "Pan gen.", ToneP::Pan);
}

// La vitesse d'un LFO : libre, ou en valeur de note quand il suit le tempo.
void Processor::addRateKnob(const char* id, const char* name, int base) {
    const auto which = [this, base] {
        return partial(base + 1) ? base + 3 : base + 2;
    };
    add({id, name, 0,
         [this, which] {
             const auto& d = partialDefs[which()];
             return board::place(partial(which()) - d.min, d.max - d.min + 1);
         },
         [this, which](float v) {
             const auto& d = partialDefs[which()];
             setPartial(which(), d.min + board::choice(v, d.max - d.min + 1));
         },
         [which](float v) {
             const auto& d = partialDefs[which()];
             return shown(d, d.min + board::choice(v, d.max - d.min + 1));
         }});
}

void Processor::addMotionPages() {
    using namespace PartialP;
    static const char* ids[2][8] = {
        {"l1wave", "l1sync", "l1rate", "l1delay", "l1pitch", "l1flt", "l1amp", "l1pan"},
        {"l2wave", "l2sync", "l2rate", "l2delay", "l2pitch", "l2flt", "l2amp", "l2pan"}};
    static const char* names[2][8] = {{"LFO1 onde", "LFO1 tempo", "LFO1 vit.", "LFO1 ret.", "LFO1 haut.",
                                       "LFO1 filt", "LFO1 vol.", "LFO1 pan"},
                                      {"LFO2 onde", "LFO2 tempo", "LFO2 vit.", "LFO2 ret.", "LFO2 haut.",
                                       "LFO2 filt", "LFO2 vol.", "LFO2 pan"}};
    for (int l = 0; l < 2; ++l) {
        const int base = l ? int(L2Wave) : int(L1Wave);
        addPartial(ids[l][0], names[l][0], base);
        addPartial(ids[l][1], names[l][1], base + 1);
        addRateKnob(ids[l][2], names[l][2], base);
        for (int i = 3; i < 8; ++i)
            addPartial(ids[l][i], names[l][i], base + 1 + i);
    }
    addList(
        "pas", "LFO a pas", words("1|2"), [this] { return stepLfo.load(); },
        [this](int value) { stepLfo = value; });
    static const char* stepIds[] = {"slen", "snote", "scurve", "spitch", "sflt", "samp", "span", "sv1",
                                    "sv2",  "sv3",   "sv4",    "sv5",    "sv6",  "sv7",  "sv8",  "sv9",
                                    "sv10", "sv11",  "sv12",   "sv13",   "sv14", "sv15", "sv16"};
    static const char* stepNames[] = {
        "Nb de pas", "Duree pas", "Courbe", "Pas haut.", "Pas filtre", "Pas vol.", "Pas pan", "Pas 1",
        "Pas 2",     "Pas 3",     "Pas 4",  "Pas 5",     "Pas 6",      "Pas 7",    "Pas 8",   "Pas 9",
        "Pas 10",    "Pas 11",    "Pas 12", "Pas 13",    "Pas 14",     "Pas 15",   "Pas 16"};
    for (int i = 0; i < 23; ++i) {
        const auto index = [this, i] {
            return S1Len + stepLfo.load() * kStepStride + i;
        };
        addValue(
            stepIds[i], stepNames[i], partialDefs[S1Len + i], [this, index] { return partial(index()); },
            [this, index](int value) { setPartial(index(), value); });
    }
}

void Processor::addMatrixPages() {
    using namespace PartialP;
    addCommon("mx1src", "Mod 1 src", ToneP::Mx1Src);
    addCommon("mx1dst", "Mod 1 vers", ToneP::Mx1Dst);
    addCommon("mx1sns", "Mod 1 dose", ToneP::Mx1Sens);
    addCommon("coarse0", "Hauteur", ToneP::Coarse);
    addCommon("mx2src", "Mod 2 src", ToneP::Mx2Src);
    addCommon("mx2dst", "Mod 2 vers", ToneP::Mx2Dst);
    addCommon("mx2sns", "Mod 2 dose", ToneP::Mx2Sens);
    addCommon("fine0", "Fin", ToneP::Fine);
    addCommon("mx3src", "Mod 3 src", ToneP::Mx3Src);
    addCommon("mx3dst", "Mod 3 vers", ToneP::Mx3Dst);
    addCommon("mx3sns", "Mod 3 dose", ToneP::Mx3Sens);
    addCommon("bendRange", "Molette", ToneP::BendRange);
    addCommon("mx4src", "Mod 4 src", ToneP::Mx4Src);
    addCommon("mx4dst", "Mod 4 vers", ToneP::Mx4Dst);
    addCommon("mx4sns", "Mod 4 dose", ToneP::Mx4Sens);
    addPartial("keyLo", "Note basse", KeyLo);
    addPartial("keyHi", "Note haute", KeyHi);
    addPartial("velLo", "Velo mini", VelLo);
    addPartial("velHi", "Velo maxi", VelHi);
}

void Processor::prepareToPlay(double rate, int) {
    engine.prepare(rate);
    effect.prepare(rate);
}

void Processor::handle(const juce::MidiMessage& m) {
    if (m.isNoteOn())
        engine.noteOn(m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())
        engine.noteOff(m.getNoteNumber());
    else if (m.isPitchWheel())
        engine.pitchBend(float(m.getPitchWheelValue() - 8192) / 8192.f);
    else if (m.isChannelPressure())
        engine.aftertouch(float(m.getChannelPressureValue()) / 127.f);
    else if (m.isControllerOfType(1))
        engine.modWheel(float(m.getControllerValue()) / 127.f);
    else if (m.isControllerOfType(74))
        engine.cc74(float(m.getControllerValue()) / 127.f);
    else if (m.isAllNotesOff() || m.isAllSoundOff())
        engine.allNotesOff();
}

void Processor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) {
    const juce::ScopedNoDenormals noDenormals;
    sync();
    audio.clear();
    const int count = audio.getNumSamples();
    if (audio.getNumChannels() < 2 || count == 0)
        return;
    const auto now = clock();
    engine.update(*track, now.tempo);
    auto* left = audio.getWritePointer(0);
    auto* right = audio.getWritePointer(1);
    int done = 0;
    for (const auto event : midi) {
        const int at = juce::jlimit(done, count, event.samplePosition);
        if (at > done)
            engine.render(left, right, done, at - done);
        done = at;
        handle(event.getMessage());
    }
    if (count > done)
        engine.render(left, right, done, count - done);
    effect.process(left, right, count, track->tone.mfx, now.tempo, now.quarters,
                   getSampleRate() * 60 / now.tempo);
}

void Processor::getStateInformation(juce::MemoryBlock& data) {
    juce::XmlElement xml("MODULARZCR");
    xml.setAttribute("famille", Bank::shared().families[size_t(family.load())].name);
    xml.setAttribute("son", Bank::shared().names[size_t(current())]);
    xml.setAttribute("couche", layer.load());
    for (int i = 0; i < ToneP::Count; ++i)
        xml.setAttribute("t_" + juce::String(toneDefs[i].id), track->tone.common.get(i));
    for (int part = 0; part < kNumPartials; ++part) {
        auto* child = xml.createNewChildElement("COUCHE");
        for (int i = 0; i < PartialP::Count; ++i)
            child->setAttribute(partialDefs[i].id, track->tone.getP(part, i));
    }
    xml.setAttribute("fx", track->tone.mfx.type.load());
    for (int i = 0; i < kMfxParams; ++i)
        xml.setAttribute("fx" + juce::String(i + 1), track->tone.mfx.get(i));
    copyXmlToBinary(xml, data);
}

void Processor::setStateInformation(const void* data, int size) {
    const auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || !xml->hasTagName("MODULARZCR"))
        return;
    const auto& bank = Bank::shared();
    for (size_t f = 0; f < bank.families.size(); ++f)
        for (size_t s = 0; s < bank.families[f].sounds.size(); ++s)
            if (bank.families[f].name == xml->getStringAttribute("famille") &&
                bank.names[size_t(bank.families[f].sounds[s])] == xml->getStringAttribute("son"))
                loadSound(int(f), int(s));
    for (int i = 0; i < ToneP::Count; ++i) {
        const auto id = "t_" + juce::String(toneDefs[i].id);
        track->tone.set(i, xml->getIntAttribute(id, track->tone.common.get(i)));
    }
    int part = 0;
    for (const auto* child : xml->getChildWithTagNameIterator("COUCHE")) {
        if (part >= kNumPartials)
            break;
        for (int i = 0; i < PartialP::Count; ++i)
            track->tone.setP(part, i, child->getIntAttribute(partialDefs[i].id, track->tone.getP(part, i)));
        ++part;
    }
    Mfx::setType(track->tone.mfx, juce::jlimit(0, int(Mfx::NumTypes) - 1, xml->getIntAttribute("fx")));
    for (int i = 0; i < kMfxParams; ++i)
        Mfx::setParam(track->tone.mfx, i, xml->getIntAttribute("fx" + juce::String(i + 1)));
    layer = juce::jlimit(0, kNumPartials - 1, xml->getIntAttribute("couche"));
    reload();
}

} // namespace zcr

#ifdef ANKS_ZCR
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new zcr::Processor;
}
#endif
