#pragma once
// Console de performance : les pistes restent les memes dans les deux vues.
class MixerStrip final : public juce::Component, private juce::Timer {
public:
    MixerStrip(ModularProcessor& p, int index) : processor(p), lane(index) {
        setComponentID("mixer_strip_" + juce::String(lane));
        const auto prefix = "loop" + juce::String(lane) + "_";
        const auto gainId = lane == 0 ? juce::String("mix_synth_db")
                           : lane == 17 ? juce::String("mix_master_db") : prefix + "level";
        setupSlider(gain, gainId, false);
        if (lane != 17) {
            setupSlider(pan, lane == 0 ? juce::String("mix_synth_pan") : prefix + "pan", true);
            setupButton(mute, lane == 0 ? juce::String("synth_mute") : prefix + "mute", "M");
            setupButton(solo, lane == 0 ? juce::String("mix_synth_solo") : prefix + "solo", "S");
        }
        addAndMakeVisible(name);
        name.setJustificationType(juce::Justification::centred);
        name.setFont(juce::Font{juce::FontOptions{12.f}});
        startTimerHz(20);
        timerCallback();
    }
    void resized() override {
        name.setBounds(4, 8, getWidth() - 8, 52);
        pan.setBounds(12, 72, getWidth() - 24, 70);
        const int half = (getWidth() - 18) / 2;
        mute.setBounds(6, 154, half, 28);
        solo.setBounds(12 + half, 154, half, 28);
        gain.setBounds(6, 202, getWidth() - 30, getHeight() - 218);
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(lane == 17 ? 0xff30242a : 0xff1d1b20));
        g.fillRect(getLocalBounds().reduced(2));
        g.setColour(juce::Colour(0xff51414a));
        g.drawRect(getLocalBounds().reduced(2));
        auto meter = juce::Rectangle<float>(float(getWidth() - 19), 214.f,
                                                 9.f, float(getHeight() - 264));
        g.setColour(juce::Colour(0xff0f1012));
        g.fillRect(meter);
        const float db = juce::Decibels::gainToDecibels(peak, -60.f);
        const float fraction = juce::jlimit(0.f, 1.f, (db + 60) / 60);
        g.setColour(peak >= 1 ? juce::Colour(0xffed5265) : juce::Colour(0xffd5b75e));
        g.fillRect(meter.removeFromBottom(meter.getHeight() * fraction));
        g.setColour(juce::Colour(0xffb7aaa0));
        g.setFont(10);
        g.drawText("PAN", 4, 60, getWidth() - 8, 14, juce::Justification::centred);
        g.drawText("dB", 4, 188, getWidth() - 8, 14, juce::Justification::centred);
    }
private:
    ModularProcessor& processor;
    int lane;
    float peak = 0;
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
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 62, 22);
        slider.setDoubleClickReturnValue(true, 0);
        sliders.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.state, id, slider));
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
        peak = std::max(peak * .86f, processor.mixerPeaks[size_t(lane)].exchange(0));
        const auto text = lane == 0 ? juce::String("SYNTHE") : lane == 17 ? juce::String("MASTER")
                          : juce::String(lane) + "\n" + processor.loopLabel(lane - 1);
        name.setText(text, juce::dontSendNotification);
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
