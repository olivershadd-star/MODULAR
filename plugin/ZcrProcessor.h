#pragma once
// MODULAR ZCR (1.17.6) : le moteur complet de la RMC7 en instrument pour la Maschine+. 328 sons, 4 couches,
// multi-FX. Le sequenceur, les pistes et le mixage restent le travail de la Maschine.
#include "KnobBoard.h"
#include "Core/Presets.h"
#include "Core/Project.h"
#include "Engine/Mfx.h"
#include "Engine/ToneEngine.h"
#include <array>

namespace zcr {

// Un son de la banque, prepare d'avance : le charger ne fait que copier des nombres.
struct Snapshot {
    std::array<int, mcr7::ToneP::Count> common{};
    std::array<std::array<int, mcr7::PartialP::Count>, mcr7::kNumPartials> partial{};
    int effect = 0;
    std::array<int, mcr7::kMfxParams> effectValue{};
};

struct Bank {
    struct Family {
        juce::String name;
        std::vector<int> sounds;
    };
    std::vector<Snapshot> sounds;
    std::vector<juce::String> names;
    std::vector<Family> families;
    static const Bank& shared();
};

class Processor final : public board::Processor {
public:
    Processor();
    void prepareToPlay(double rate, int block) override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    void loadSound(int family, int place);
    mcr7::ToneData& tone() { return track->tone; }
    int editedLayer() const { return layer.load(); }

private:
    using Def = mcr7::ParamDef;
    int current() const;
    int partial(int id) const { return track->tone.getP(layer, id); }
    void setPartial(int id, int value) { track->tone.setP(layer, id, value); }
    void addValue(const char* id, const char* name, const Def& def, std::function<int()> get,
                  std::function<void(int)> set);
    void addCommon(const char* id, const char* name, int index);
    void addPartial(const char* id, const char* name, int index);
    void addList(const char* id, const char* name, juce::StringArray words, std::function<int()> get,
                 std::function<void(int)> set);
    void addSoundPage();
    void addShapePage();
    void addEffectPage();
    void addLinkPage();
    void addLayerPages();
    void addEnvelopePages();
    void addMotionPages();
    void addMatrixPages();
    void addSourceKnob(int place);
    void addRateKnob(const char* id, const char* name, int base);
    void handle(const juce::MidiMessage&);

    std::unique_ptr<mcr7::Track> track;
    mcr7::ToneEngine engine;
    mcr7::MfxUnit effect;
    std::atomic<int> family{0}, sound{0}, layer{0}, stepLfo{0};
};

} // namespace zcr
