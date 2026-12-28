#pragma once
#include "ConsoleWidgets.h"
// Console de performance : les pistes restent les memes dans les deux vues.
class MixerStrip final : public juce::Component, private juce::Timer {
public:
    MixerStrip(ModularProcessor& p, int index) : processor(p), lane(index) {
        setComponentID("mixer_strip_" + juce::String(lane));
        const auto prefix = "loop" + juce::String(lane) + "_";
        const auto gainId = lane == 0 ? juce::String("mix_synth_db")
                           : lane == 17 ? juce::String("mix_master_db") : prefix + "level";
        setupSlider(gain, gainId, false);
        gain.setLookAndFeel(&faderLook);
        setupTone();
        addAndMakeVisible(stereoMeter);
        if (lane != 17) {
            setupSlider(pan, lane == 0 ? juce::String("mix_synth_pan") : prefix + "pan", true);
            setupButton(mute, lane == 0 ? juce::String("synth_mute") : prefix + "mute", "M");
            setupButton(solo, lane == 0 ? juce::String("mix_synth_solo") : prefix + "solo", "S");
        }
        addAndMakeVisible(name);
        name.setJustificationType(juce::Justification::centred);
        name.addMouseListener(this, false);
        name.setFont(juce::Font{juce::FontOptions{12.f}});
        startTimerHz(20);
        timerCallback();
    }
    ~MixerStrip() override {
        name.removeMouseListener(this);
        gain.setLookAndFeel(nullptr);
    }
    void mouseDoubleClick(const juce::MouseEvent& e) override {
        if (lane > 0 && lane <= ModularProcessor::audioTrackCount && e.y < 46)
            processor.requestSampleEditor(lane - 1);
    }
    void resized() override {
        name.setBounds(4, 6, getWidth() - 8, 40);
        const int half = (getWidth() - 12) / 2;
        tone[0].setBounds(4, 56, half, 56);
        pan.setBounds(8 + half, 56, half, 56);
        for (int i = 1; i < 4; ++i)
            tone[size_t(i)].setBounds(8, 126 + (i - 1) * 66, getWidth() - 16, 56);
        mute.setBounds(4, 316, half, 24);
        solo.setBounds(8 + half, 316, half, 24);
        gain.setBounds(4, 360, getWidth() - 53, getHeight() - 368);
        stereoMeter.setBounds(getWidth() - 47, 342, 43, getHeight() - 350);
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(lane == 17 ? 0xff30242a : 0xff1d1b20));
        g.fillRect(getLocalBounds().reduced(2));
        g.setColour(juce::Colour(0xff51414a));
        g.drawRect(getLocalBounds().reduced(2));
        g.setColour(juce::Colour(0xffb7aaa0));
        g.setFont(9);
        g.drawText("ENTREE", 3, 43, getWidth() / 2 - 3, 12, juce::Justification::centred);
        if (lane != 17)
            g.drawText("PAN", getWidth() / 2, 43, getWidth() / 2 - 3, 12,
                       juce::Justification::centred);
        const char* labels[] = {"GRAVE · 120 Hz", "MEDIUM · 1 kHz", "AIGU · 6 kHz"};
        for (int i = 0; i < 3; ++i)
            g.drawText(juce::String::fromUTF8(labels[i]), 4, 112 + i * 66, getWidth() - 8, 12,
                       juce::Justification::centred);
        g.drawText("SORTIE dB", 3, 344, getWidth() - 51, 12, juce::Justification::centred);
    }

private:
    ModularProcessor& processor;
    int lane;
    ConsoleFaderLook faderLook;
    ConsoleMeter stereoMeter;
    std::array<juce::Slider, 4> tone;
    juce::Slider gain, pan;
    juce::TextButton mute, solo;
    juce::Label name;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliders;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttons;
    void setupSlider(juce::Slider& slider, const juce::String& id, bool rotary) {
        addAndMakeVisible(slider);
        slider.setComponentID(id);
        slider.setSliderStyle(rotary ? juce::Slider::RotaryHorizontalVerticalDrag
                                     : juce::Slider::LinearVertical);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 18);
        slider.setDoubleClickReturnValue(true, 0);
        sliders.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.state, id, slider));
    }
    void setupTone() {
        const char* tips[] = {"Gain d'entree avant l'egaliseur", "Grave : plateau 120 Hz",
                              "Medium : cloche 1 kHz", "Aigu : plateau 6 kHz"};
        for (int field = 0; field < 4; ++field) {
            setupSlider(tone[size_t(field)], ModularProcessor::consoleParameterId(lane, field), true);
            tone[size_t(field)].setTooltip(tips[field]);
        }
        gain.setTooltip("Fader de sortie en dB ; double-clic : 0 dB");
    }
    void setupButton(juce::TextButton& button, const juce::String& id, const char* text) {
        addAndMakeVisible(button);
        button.setComponentID(id);
        button.setButtonText(text);
        button.setClickingTogglesState(true);
        buttons.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            processor.state, id, button));
    }
    void timerCallback() override {
        if (!isShowing())
            return;
        processor.mixerPeaks[size_t(lane)].exchange(0);
        stereoMeter.update(processor.mixerLeftPeaks[size_t(lane)].exchange(0),
                           processor.mixerRightPeaks[size_t(lane)].exchange(0));
        const auto text = lane == 0 ? juce::String("SYNTHE") : lane == 17 ? juce::String("MASTER")
                          : juce::String(lane) + "\n" + processor.loopLabel(lane - 1);
        name.setText(text, juce::dontSendNotification);
        name.setTooltip(text);
        repaint();
    }
};
class MixerPanel final : public juce::Component {
public:
    explicit MixerPanel(ModularProcessor& p) : sequence(p) {
        setComponentID("mixer_view");
        for (int i = 0; i < 17; ++i) {
            strips[size_t(i)] = std::make_unique<MixerStrip>(p, i == 16 ? 17 : i);
            addAndMakeVisible(*strips[size_t(i)]);
        }
        addAndMakeVisible(sequence);
    }
    void resized() override {
        const int w = getWidth() / 17;
        for (int i = 0; i < 17; ++i)
            strips[size_t(i)]->setBounds(i * w, 0, w, getHeight() - 120);
        sequence.setBounds(4, getHeight() - 110, getWidth() - 8, 102);
    }
private:
    std::array<std::unique_ptr<MixerStrip>, 17> strips;
    SimpleSequenceStrip sequence;
};
