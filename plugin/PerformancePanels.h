#pragma once
class MacroSettingsPanel final : public juce::Component {
    ModularProcessor& processor;
    int index;
    juce::ComboBox module, target, mode, shape;
    juce::ToggleButton sync;
    std::array<juce::Slider, 5> knobs;
    std::array<juce::Label, 9> labels;
    bool updating = false;
    void fill() {
        auto m = processor.macroInfo(index).settings;
        updating = true;
        target.clear(juce::dontSendNotification);
        if (m.module >= 0)
            for (auto& f : processor.macroTargets(m.module))
                target.addItem(f.second, f.first + 1);
        target.setSelectedId(m.field + 1, juce::dontSendNotification);
        updating = false;
    }
    void save() {
        if (updating)
            return;
        auto m = processor.macroInfo(index).settings;
        m.module = module.getSelectedId() - 2;
        m.field = target.getSelectedId() > 0 ? target.getSelectedId() - 1 : 1;
        m.mode = mode.getSelectedId() - 1;
        m.shape = shape.getSelectedId() - 1;
        m.sync = sync.getToggleState();
        m.low = knobs[0].getValue();
        m.high = knobs[1].getValue();
        m.depth = knobs[2].getValue();
        m.cycles = knobs[3].getValue();
        m.hz = knobs[4].getValue();
        processor.setMacro(index, m);
    }

public:
    MacroSettingsPanel(ModularProcessor& p, int i) : processor(p), index(i) {
        auto m = p.macroInfo(i).settings;
        module.addItem("Non assignee", 1);
        for (int n = 0; n < ModularProcessor::slotCount; ++n)
            module.addItem("Instance " + juce::String(n + 1), n + 2);
        module.addItem("Moteur (chassis, page Vie, hauteur)", anks::performance::engineTarget + 2);
        module.setSelectedId(m.module + 2);
        mode.addItemList(juce::StringArray{"Manuel / geste en boucle", "LFO"}, 1);
        mode.setSelectedId(m.mode + 1);
        shape.addItemList(juce::StringArray{"Sinus", "Triangle", "Dent de scie", "Carre"}, 1);
        shape.setSelectedId(m.shape + 1);
        sync.setButtonText("LFO synchronise au tempo");
        sync.setToggleState(m.sync, juce::dontSendNotification);
        for (auto* c : {&module, &target, &mode, &shape})
            addAndMakeVisible(*c);
        addAndMakeVisible(sync);
        const char* names[] = {"Module cible",  "Parametre cible", "Mode",          "Forme LFO",
                               "Minimum",       "Maximum",         "Amplitude LFO", "Cycle LFO / mesures",
                               "LFO libre / Hz"};
        for (int n = 0; n < 9; ++n) {
            addAndMakeVisible(labels[size_t(n)]);
            labels[size_t(n)].setText(names[n], juce::dontSendNotification);
        }
        double values[] = {m.low, m.high, m.depth, m.cycles, m.hz};
        for (int n = 0; n < 5; ++n) {
            auto& s = knobs[size_t(n)];
            addAndMakeVisible(s);
            s.setSliderStyle(juce::Slider::LinearHorizontal);
            s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 24);
            s.setRange(n == 3   ? .0625
                       : n == 4 ? .01
                                : 0,
                       n == 3   ? 16
                       : n == 4 ? 20
                                : 1,
                       n == 3  ? .0625
                       : n < 3 ? .001
                               : .01);
            s.setComponentID("macro_setting_" + juce::String(n));
            s.setValue(values[n]);
            s.onValueChange = [this] {
                save();
            };
        }
        fill();
        module.onChange = [this] {
            auto m = processor.macroInfo(index).settings;
            m.module = module.getSelectedId() - 2;
            const bool engine = m.module == anks::performance::engineTarget;
            m.field = engine ? int(anks::lr_amount) : 1;
            processor.setMacro(index, m);
            fill();
            if (m.module >= 0) {
                auto* base = processor.state.getParameter(engine ? juce::String("lr_amount")
                                                                 : "m" + juce::String(m.module + 1) + "_mix");
                auto* macro = processor.state.getParameter("macro" + juce::String(index + 1));
                macro->setValueNotifyingHost(base->getValue());
            }
        };
        target.onChange = [this] {
            save();
        };
        mode.onChange = [this] {
            save();
        };
        shape.onChange = [this] {
            save();
        };
        sync.onClick = [this] {
            save();
        };
        setSize(420, 420);
    }
    void resized() override {
        juce::ComboBox* boxes[] = {&module, &target, &mode, &shape};
        for (int n = 0; n < 4; ++n) {
            labels[size_t(n)].setBounds(12, 12 + n * 38, 140, 28);
            boxes[n]->setBounds(156, 12 + n * 38, 250, 28);
        }
        sync.setBounds(12, 167, 380, 28);
        for (int n = 0; n < 5; ++n) {
            labels[size_t(n + 4)].setBounds(12, 205 + n * 39, 140, 28);
            knobs[size_t(n)].setBounds(156, 205 + n * 39, 250, 28);
        }
    }
};
class MacroCard final : public juce::Component, private juce::Timer {
    ModularProcessor& processor;
    int index;
    ParamKnob knob;
    juce::TextButton details, record, clear, learn;
    juce::Label status;

public:
    MacroCard(ModularProcessor& p, int i) : processor(p), index(i), knob(p) {
        knob.bind("macro" + juce::String(i + 1), "Macro " + juce::String(i + 1));
        for (auto* c : std::array<juce::Component*, 6>{{&knob, &details, &record, &clear, &learn, &status}})
            addAndMakeVisible(*c);
        details.setButtonText("...");
        details.onClick = [this] {
            auto* editor = findParentComponentOfClass<juce::AudioProcessorEditor>();
            auto box = std::make_unique<MacroSettingsPanel>(processor, index);
            auto area =
                editor ? editor->getLocalArea(&details, details.getLocalBounds()) : details.getScreenBounds();
            juce::CallOutBox::launchAsynchronously(sameControlScale(std::move(box), details), area, editor);
        };
        record.setButtonText("REC");
        record.onClick = [this] {
            processor.recordMacro(index);
        };
        clear.setButtonText("Effacer");
        clear.onClick = [this] {
            processor.clearMacro(index);
        };
        learn.setButtonText("MIDI");
        learn.setTooltip("Clic : apprendre un CC. Maj+clic : oublier le CC.");
        learn.onClick = [this] {
            if (juce::ModifierKeys::getCurrentModifiers().isShiftDown()) {
                auto m = processor.macroInfo(index).settings;
                m.cc = -1;
                processor.setMacro(index, m);
            } else
                processor.learnMacro(index);
        };
        status.setFont(10.f);
        status.setJustificationType(juce::Justification::centred);
        startTimerHz(15);
    }
    void resized() override {
        knob.setBounds(4, 8, knobWidth, knobHeight);
        details.setBounds(getWidth() - 30, 4, 24, 20);
        record.setBounds(78, 28, getWidth() - 84, 22);
        clear.setBounds(78, 54, getWidth() - 84, 22);
        learn.setBounds(78, 80, getWidth() - 84, 22);
        status.setBounds(6, 110, getWidth() - 12, 24);
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff44353a));
        g.drawRect(getLocalBounds());
        auto info = processor.macroInfo(index);
        juce::Path curve;
        for (int n = 0; n < 64; ++n) {
            float value = info.settings.hasCurve ? info.settings.curve[size_t(n * 8)] : info.output;
            float x = 4 + n * (getWidth() - 8) / 63.f, y = getHeight() - 5 - value * 20;
            if (n == 0)
                curve.startNewSubPath(x, y);
            else
                curve.lineTo(x, y);
        }
        g.setColour(juce::Colour(0xffd7b75d));
        g.strokePath(curve, juce::PathStrokeType(1.f));
    }

private:
    void timerCallback() override {
        if (!isShowing())
            return;
        auto info = processor.macroInfo(index);
        auto& m = info.settings;
        record.setToggleState(m.record || m.recording, juce::dontSendNotification);
        learn.setToggleState(processor.learningMacro() == index, juce::dontSendNotification);
        learn.setButtonText(processor.learningMacro() == index ? "CC ?"
                            : m.cc >= 0                        ? "CC " + juce::String(m.cc)
                                                               : "MIDI");
        status.setText(m.module < 0 ? "Non assignee"
                                    : (m.module == anks::performance::engineTarget
                                           ? juce::String("Moteur")
                                           : "Instance " + juce::String(m.module + 1)) +
                                          (m.mode        ? " / LFO"
                                           : m.recording ? " / REC"
                                           : m.hasCurve  ? " / boucle"
                                                         : " / manuel"),
                       juce::dontSendNotification);
        repaint();
    }
};
class MacrosPanel final : public juce::Component {
    juce::Label title;
    std::array<std::unique_ptr<MacroCard>, 8> cards;

public:
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff17161a));
        g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(.5f), 8);
        g.setColour(juce::Colour(0xff3d3036));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f), 8, 1);
    }
    MacrosPanel(ModularProcessor& p) {
        setComponentID("macros_panel");
        addAndMakeVisible(title);
        title.setText("MACROS / GESTES / LFO", juce::dontSendNotification);
        for (int i = 0; i < 8; ++i) {
            cards[size_t(i)] = std::make_unique<MacroCard>(p, i);
            addAndMakeVisible(*cards[size_t(i)]);
        }
    }
    void resized() override {
        title.setBounds(8, 6, getWidth() - 16, 28);
        int w = (getWidth() - 24) / 2, h = (getHeight() - 76) / 4;
        for (int i = 0; i < 8; ++i)
            cards[size_t(i)]->setBounds(8 + (i % 2) * (w + 8), 40 + (i / 2) * (h + 8), w, h);
    }
};
class LoopsPanel final : public juce::Component, private juce::Timer {
    ModularProcessor& processor;
    juce::Label title, hint;
    std::array<juce::TextButton, 6> load, remove;
    std::array<juce::Label, 6> names;
    std::array<juce::ToggleButton, 6> mute, solo;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 12> attachments;
    std::unique_ptr<juce::FileChooser> chooser;
    std::array<juce::ComboBox, 6> measures;
    std::array<juce::Label, 6> measureLabels, bpms;
    bool updating = false;
    ParamKnob gain;
    static constexpr int top = 100;

public:
    LoopsPanel(ModularProcessor& p) : processor(p), gain(p) {
        setComponentID("loops_panel");
        // 1.13.0 : Niveau boucles sous le titre de la colonne.
        addAndMakeVisible(gain);
        gain.bind("loop_level", "Niveau boucles");
        addAndMakeVisible(title);
        title.setText("BOUCLES / ACCOMPAGNEMENT", juce::dontSendNotification);
        addAndMakeVisible(hint);
        hint.setText("Sync au tempo / hauteur conservee", juce::dontSendNotification);
        hint.setFont(12.f);
        for (int i = 0; i < 6; ++i) {
            addAndMakeVisible(measures[i]);
            measures[i].setComponentID("loop_measures_" + juce::String(i));
            measures[i].addItemList(juce::StringArray{"1/4", "1/2", "1", "2", "4", "8", "16", "32"}, 1);
            measures[i].onChange = [this, i] {
                if (updating)
                    return;
                const double beats[] = {1, 2, 4, 8, 16, 32, 64, 128};
                int n = measures[i].getSelectedId() - 1;
                if (n >= 0 && n < 8)
                    processor.setLoopBeats(i, beats[n]);
            };
            addAndMakeVisible(measureLabels[i]);
            measureLabels[i].setText("Mesures", juce::dontSendNotification);
            measureLabels[i].setFont(11.f);
            addAndMakeVisible(bpms[i]);
            bpms[i].setFont(11.f);
            for (auto* c :
                 std::array<juce::Component*, 5>{{&load[i], &remove[i], &names[i], &mute[i], &solo[i]}})
                addAndMakeVisible(*c);
            load[i].setButtonText("Charger " + juce::String(i + 1));
            remove[i].setButtonText("X");
            remove[i].onClick = [this, i] {
                processor.removeLoop(i);
            };
            mute[i].setButtonText("Mute");
            solo[i].setButtonText("Solo");
            auto pre = "loop" + juce::String(i + 1);
            attachments[size_t(i * 2)] =
                std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, pre + "_mute",
                                                                                       mute[i]);
            attachments[size_t(i * 2 + 1)] =
                std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state, pre + "_solo",
                                                                                       solo[i]);
            load[i].onClick = [this, i] {
                chooser = std::make_unique<juce::FileChooser>("Charger une boucle", juce::File{},
                                                              "*.wav;*.aif;*.aiff");
                juce::Component::SafePointer<LoopsPanel> safe(this);
                chooser->launchAsync(
                    juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                    [safe, i](const juce::FileChooser& c) {
                        if (!safe || c.getResult() == juce::File{})
                            return;
                        auto error = safe->processor.loadLoop(i, c.getResult());
                        if (error.isNotEmpty())
                            juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Boucle",
                                                                   error);
                    });
            };
        }
        startTimerHz(4);
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff17161a));
        g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(.5f), 8);
        g.setColour(juce::Colour(0xff3d3036));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f), 8, 1);
        g.setColour(juce::Colour(0xff44353a));
        int h = (getHeight() - top - 4) / 6 - 8;
        for (int i = 0; i < 6; ++i)
            g.drawRect(4, top + i * (h + 8), getWidth() - 8, h);
    }
    void resized() override {
        title.setBounds(8, 6, getWidth() - 96, 28);
        hint.setBounds(8, 36, getWidth() - 96, 40);
        hint.setJustificationType(juce::Justification::topLeft);
        gain.setBounds(getWidth() - knobWidth - 8, 4, knobWidth, knobHeight);
        int h = (getHeight() - top - 4) / 6 - 8;
        for (int i = 0; i < 6; ++i) {
            int y = top + i * (h + 8) - 4;
            load[i].setBounds(8, y + 8, 88, 24);
            mute[i].setBounds(102, y + 8, 72, 24);
            solo[i].setBounds(178, y + 8, 72, 24);
            remove[i].setBounds(getWidth() - 40, y + 8, 24, 24);
            names[i].setBounds(8, y + 38, getWidth() - 16, 22);
            measureLabels[i].setBounds(8, y + 66, 70, 24);
            measures[i].setBounds(84, y + 66, 92, 24);
            bpms[i].setBounds(184, y + 66, getWidth() - 192, 24);
        }
    }

private:
    void timerCallback() override {
        if (!isShowing())
            return;
        updating = true;
        for (int i = 0; i < 6; ++i) {
            auto name = processor.loopLabel(i);
            names[i].setText(name, juce::dontSendNotification);
            names[i].setTooltip(name);
            double count = processor.loopBeats(i);
            const double beats[] = {1, 2, 4, 8, 16, 32, 64, 128};
            int id = 0;
            for (int n = 0; n < 8; ++n)
                if (std::abs(count - beats[n]) < 1e-6)
                    id = n + 1;
            measures[i].setSelectedId(id, juce::dontSendNotification);
            double tempo = processor.loopSourceBpm(i);
            bpms[i].setText(tempo > 0 ? "Source " + juce::String(tempo, 1) + " BPM" : "Vide",
                            juce::dontSendNotification);
            measures[i].setTooltip("Duree musicale du fichier. Corriger si l estimation est incorrecte.");
        }
        updating = false;
    }
};
