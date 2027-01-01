#pragma once
// MODULAR BRIQUE (1.17.6) : la multibrique de la Maschine+. Le potard 1 choisit la brique, les autres la
// reglent. Pour une chaine, on pose plusieurs MODULAR BRIQUE a la suite : la Maschine les empile et les deplace.
#include "BrickKnobs.h"
#include "Engine.h"
#include "KnobBoard.h"
#include <array>

namespace brick {

// Un effet ne recoit pas les notes : les briques qui attendent une frappe suivent les attaques du son.
class Trigger {
public:
    void prepare(double rate);
    bool next(double level); // vrai sur une nouvelle attaque
    bool held() const { return open; }

private:
    double fast = 0, slow = 0, up = 1, down = 0, drift = 0;
    int wait = 0, guard = 1;
    bool open = false;
};

class Processor final : public board::Processor {
public:
    static constexpr int generic = 24; // potards libres, apres Brique et avec Melange et Sortie
    Processor();
    void prepareToPlay(double rate, int block) override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    bool resting() const { return asleep; }
    int current() const { return chosen.load(); }
    void choose(int index) { chosen = juce::jlimit(0, int(sheets().size()) - 1, index); }

private:
    // Chaque brique garde ses reglages quand on passe a une autre : champs, puis Melange et Sortie.
    struct Memory {
        std::array<std::atomic<float>, generic + 2> value;
    };
    static constexpr int mixPlace = generic, levelPlace = generic + 1;
    void resetMemory();
    void addKnobs();
    board::Line genericLine(int place);
    board::Line commonLine(int place);
    anks::RackParameters read(int index, double& hz) const;
    void configure(int index);
    void render(juce::AudioBuffer<float>&, float step);
    bool quiet(const juce::AudioBuffer<float>&) const;

    std::vector<Memory> memory;
    std::atomic<int> chosen{0};
    std::unique_ptr<anks::StereoRackModule> dsp;
    Trigger trigger;
    double rate = 44100;
    int playing = -1, silent = 0, hush = 0;
    float gain = 0;
    bool asleep = false, waits = false, leaving = false;
};

juce::String describe(const Field&, float value);

} // namespace brick
