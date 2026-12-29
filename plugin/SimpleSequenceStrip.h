#pragma once
#include "PluginProcessor.h"
class SequenceValue final : public juce::Slider {
    double wheel = 0;

public:
    void wheelStep(float delta) {
        wheel += delta * 10;
        while (std::abs(wheel) >= .999) {
            const int n = wheel > 0 ? 1 : -1;
            setValue(getValue() + n, juce::sendNotificationSync);
            wheel -= n;
        }
    }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& d) override {
        wheelStep(d.deltaY);
    }
};
class SimpleStepPad final : public juce::TextButton {
    double wheel = 0;

public:
    std::function<void()> toggle;
    std::function<void(int)> transpose;
    bool active = false, selected = false, playing = false;
    int number = 0, value = 0, velocity = 127;
    void paintButton(juce::Graphics& g, bool hover, bool) override {
        g.fillAll(juce::Colour(active ? 0xff342026 : 0xff19191e));
        g.setColour(juce::Colour(selected ? 0xffe33d49 : hover ? 0xff80616a : 0xff44353a));
        g.drawRect(getLocalBounds(), selected ? 2 : 1);
        g.setColour(juce::Colour(active ? 0xffe33d49 : 0xff655960));
        g.drawRect(5, 5, 11, 11);
        if (active)
            g.fillRect(7, 7, 7, 7);
        g.setColour(juce::Colour(active ? 0xffded6c7 : 0xffa09995));
        g.setFont(11);
        g.drawText(juce::String(number + 1), 22, 2, getWidth() - 26, 16, juce::Justification::centredRight);
        g.drawText((value > 0 ? "+" : "") + juce::String(value) + " st", 2, 18, getWidth() - 4, 14,
                   juce::Justification::centred);
        g.setFont(9);
        g.drawText("v" + juce::String(velocity), 2, 31, getWidth() - 4, 10, juce::Justification::centred);
        if (playing) {
            g.setColour(juce::Colour(0xffd7b75d));
            g.fillRect(2, getHeight() - 3, getWidth() - 4, 2);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if (juce::Rectangle<int>(2, 2, 18, 18).contains(e.getPosition())) {
            if (toggle)
                toggle();
        } else
            juce::TextButton::mouseDown(e);
    }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& d) override {
        wheel += d.deltaY * 10;
        while (std::abs(wheel) >= .999) {
            const int n = wheel > 0 ? 1 : -1;
            if (transpose)
                transpose(n);
            wheel -= n;
        }
    }
};
class SimpleSequenceStrip final : public juce::Component, private juce::Timer {
    ModularProcessor& processor;
    int selected = 0;
    bool updating = false;
    juce::TextButton play, original, expand;
    juce::ToggleButton enabled, choke;
    SequenceValue tempo, value, velocity;
    juce::Label tempoLabel, selection, valueLabel, velocityLabel, hint;
    std::array<SimpleStepPad, 16> pads;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> playA, chokeA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tempoA;
    void edit(const std::function<void(anks::simple::Step&)>& fn) {
        if (updating)
            return;
        auto p = processor.sequencePattern();
        fn(p.steps[size_t(selected)]);
        processor.setSequencePattern(p);
        refresh();
    }
    void choose(int i) {
        selected = i;
        refresh();
    }
    void refresh() {
        updating = true;
        auto p = processor.sequencePattern();
        const auto& s = p.steps[size_t(selected)];
        selection.setText("Pas " + juce::String(processor.sequenceFirstStep() + selected + 1), juce::dontSendNotification);
        value.setValue(s.transpose, juce::dontSendNotification);
        velocity.setValue(s.velocity, juce::dontSendNotification);
        enabled.setToggleState(s.on, juce::dontSendNotification);
        play.setButtonText(processor.state.getRawParameterValue("line_play")->load() > .5f ? "STOP" : "PLAY");
        for (int i = 0; i < 16; ++i) {
            auto& b = pads[size_t(i)];
            b.number = processor.sequenceFirstStep() + i;
            b.active = p.steps[size_t(i)].on;
            b.selected = i == selected;
            b.playing = i == processor.lineCursor.load();
            b.value = p.steps[size_t(i)].transpose;
            b.velocity = p.steps[size_t(i)].velocity;
            b.repaint();
        }
        updating = false;
    }
    void timerCallback() override {
        if (isShowing())
            refresh();
    }

public:
    explicit SimpleSequenceStrip(ModularProcessor& p) : processor(p) {
        setComponentID("simple_sequence_strip");
        addAndMakeVisible(play);
        play.setComponentID("line_play");
        play.setClickingTogglesState(true);
        playA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, "line_play",
                                                                                       play);
        for (auto* l : {&tempoLabel, &selection, &valueLabel, &velocityLabel, &hint}) {
            addAndMakeVisible(*l);
            l->setFont(juce::Font{juce::FontOptions{11.f}});
        }
        tempoLabel.setText("Tempo", juce::dontSendNotification);
        valueLabel.setText("Value / st", juce::dontSendNotification);
        velocityLabel.setText("Velo", juce::dontSendNotification);
        hint.setFont(juce::Font{juce::FontOptions{10.f}});
        hint.setText("Clic : selection / carre : ON / molette : demi-ton", juce::dontSendNotification);
        for (auto* s : {&tempo, &value, &velocity}) {
            addAndMakeVisible(*s);
            s->setSliderStyle(juce::Slider::IncDecButtons);
            s->setTextBoxStyle(juce::Slider::TextBoxLeft, false, 60, 24);
            s->setIncDecButtonsMode(juce::Slider::incDecButtonsDraggable_AutoDirection);
        }
        tempo.setComponentID("line_bpm");
        tempo.setRange(20, 400, 1);
        tempoA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state, "line_bpm",
                                                                                        tempo);
        value.setComponentID("simple_value");
        value.setRange(-12, 12, 1);
        value.setTooltip(
            "Decalage du pas selectionne en demi-tons. Zero conserve la hauteur du WAV a sa racine. Une cran de molette = un demi-ton.");
        value.textFromValueFunction = [](double n) {
            return (n > 0 ? "+" : "") + juce::String(int(n));
        };
        value.valueFromTextFunction = [](const juce::String& t) {
            return double(t.getIntValue());
        };
        velocity.setComponentID("simple_velocity");
        velocity.setRange(1, 127, 1);
        velocity.setTooltip("127 : niveau complet. Les valeurs inferieures reduisent la velocite du pas.");
        value.onValueChange = [this] {
            edit([&](auto& s) { s.transpose = int(value.getValue()); });
        };
        velocity.onValueChange = [this] {
            edit([&](auto& s) { s.velocity = int(velocity.getValue()); });
        };
        addAndMakeVisible(enabled);
        enabled.setButtonText("ON");
        enabled.setComponentID("simple_active");
        enabled.onClick = [this] {
            edit([&](auto& s) { s.on = enabled.getToggleState(); });
        };
        addAndMakeVisible(original);
        original.setButtonText("Hauteur d'origine");
        original.setComponentID("simple_original");
        original.onClick = [this] {
            edit([](auto& s) { s.transpose = 0; });
        };
        addAndMakeVisible(choke);
        choke.setButtonText("Coupe");
        choke.setComponentID("line_choke");
        choke.setTooltip("Chaque nouveau pas coupe la source de la note precedente (fondu 5 ms) ; "
                         "reverb, echo et resonance finissent de sonner. Pour une boucle propre, sans "
                         "superposition. Le clavier et le MIDI d'Ableton restent polyphoniques.");
        chokeA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, "line_choke",
                                                                                        choke);
        for (int i = 0; i < 16; ++i) {
            auto& b = pads[size_t(i)];
            addAndMakeVisible(b);
            b.number = i;
            b.setComponentID("simple_step_" + juce::String(i));
            b.setTooltip(
                "Clic : selectionner. Petit carre : activer / couper. Molette : un demi-ton par cran.");
            b.onClick = [this, i] {
                choose(i);
            };
            b.toggle = [this, i] {
                choose(i);
                edit([](auto& s) { s.on = !s.on; });
            };
            b.transpose = [this, i](int n) {
                choose(i);
                edit([n](auto& s) { s.transpose = juce::jlimit(-12, 12, s.transpose + n); });
            };
        }
        addAndMakeVisible(expand);
        expand.setButtonText("Kinetakt");
        expand.setComponentID("open_kinetakt");
        expand.onClick = [this] { processor.chassis().sequencerViewRequested.store(true); };
        if (processor.isLiveChild()) {
            expand.setButtonText("16 pas B");
            expand.setEnabled(false);
        }
        refresh();
        startTimerHz(15);
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff111114));
        g.setColour(juce::Colour(0xff433137));
        g.drawRect(getLocalBounds());
    }
    void resized() override {
        play.setBounds(8, 4, 68, 24);
        tempoLabel.setBounds(84, 4, 44, 24);
        tempo.setBounds(130, 4, 100, 24);
        selection.setBounds(240, 4, 60, 24);
        valueLabel.setBounds(308, 4, 62, 24);
        value.setBounds(373, 4, 100, 24);
        velocityLabel.setBounds(481, 4, 38, 24);
        velocity.setBounds(521, 4, 105, 24);
        enabled.setBounds(634, 4, 65, 24);
        original.setBounds(707, 4, 122, 24);
        choke.setBounds(838, 4, 82, 24);
        expand.setBounds(getWidth() - 110, 4, 102, 24);
        hint.setVisible(false);
        // 1.13.0 : 16 pas sur toute la largeur du bandeau (1080 px).
        const int pad = (getWidth() - 16) / 16;
        for (int i = 0; i < 16; ++i)
            pads[size_t(i)].setBounds(8 + i * pad, 40, pad - 5, getHeight() - 48);
    }
};
