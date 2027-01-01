#pragma once
// Une brique de MODULAR seule, en effet stereo pour la Maschine+ (1.17.4). La Maschine empile les effets d'un
// son et les deplace : c'est elle qui fait le rack. Pas de fenetre, la Maschine montre les potards.
#include "BrickKnobs.h"
#include "Engine.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace brick {

class Processor final : public juce::AudioProcessor {
public:
    explicit Processor(int moduleType);
    const juce::String getName() const override { return sheet.name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Depart"; }
    void changeProgramName(int, const juce::String&) override {}
    bool hasEditor() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void prepareToPlay(double rate, int block) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    bool resting() const { return asleep; }

private:
    struct Live {
        juce::RangedAudioParameter* parameter;
        Knob knob;
    };
    void addKnob(const Knob&);
    anks::RackParameters read(double& hz) const;
    void configure();
    bool quiet(const juce::AudioBuffer<float>&) const;

    const int type;
    const Sheet sheet;
    std::vector<Live> knobs;
    std::unique_ptr<anks::StereoRackModule> dsp;
    double rate = 44100;
    int silent = 0;
    bool first = true, asleep = false;
};

juce::String describe(Unit, float value);

} // namespace brick
