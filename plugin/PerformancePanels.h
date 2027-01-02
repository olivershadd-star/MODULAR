#pragma once
class MacroSettingsPanel final : public juce::Component {
    ModularProcessor& processor;
    int index;
    juce::ComboBox module, target, mode, shape;
    juce::ToggleButton sync;
    juce::TextButton relink{"Relier a cette instance"};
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
        mode.addItemList(juce::StringArray{"Manuel / geste en boucle", "LFO", "Dessin"}, 1);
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
            m.field = engine ? int(anks::life_engine) : 1;
            processor.setMacro(index, m);
            fill();
            if (m.module >= 0) {
                auto* base = processor.state.getParameter(engine ? juce::String("life_engine")
                                                                 : "m" + juce::String(m.module + 1) + "_mix");
                auto* macro = processor.state.getParameter(ModularProcessor::macroParameterId(index));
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
        addAndMakeVisible(relink);
        relink.setComponentID("macro_relink");
        relink.onClick = [this] { processor.relinkMacro(index); };
        setSize(420, 450);
    }
    void resized() override {
        juce::ComboBox* boxes[] = {&module, &target, &mode, &shape};
        for (int n = 0; n < 4; ++n) {
            labels[size_t(n)].setBounds(12, 12 + n * 38, 140, 28);
            boxes[n]->setBounds(156, 12 + n * 38, 250, 28);
        }
        sync.setBounds(12, 167, 380, 28);
        relink.setBounds(12, 414, 394, 24);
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
    juce::TextButton details, record, clear, learn, draw;
    juce::Label status;

public:
    // 1.15.2 : le crayon ouvre la fenetre de dessin de la macro (fournie par la fenetre principale).
    std::function<void(int)> onDraw;
    MacroCard(ModularProcessor& p, int i) : processor(p), index(i), knob(p) {
        knob.bind(ModularProcessor::macroParameterId(i), "Macro " + juce::String(i + 1));
        for (auto* c :
             std::array<juce::Component*, 7>{{&knob, &details, &record, &clear, &learn, &status, &draw}})
            addAndMakeVisible(*c);
        draw.setComponentID("macro_draw_" + juce::String(i));
        draw.setButtonText(juce::CharPointer_UTF8("\xe2\x9c\x8e"));
        draw.setTooltip("Dessiner la macro sur la mesure (escaliers, courbe, points)");
        draw.onClick = [this] {
            if (onDraw)
                onDraw(index);
        };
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
        draw.setBounds(getWidth() - 58, 4, 24, 20);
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
            float value = info.settings.mode == 2  ? float(info.settings.drawing.at(n / 63.))
                          : info.settings.hasCurve ? info.settings.curve[size_t(n * 8)]
                                                   : info.output;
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
        status.setText(info.orphaned ? "Cible absente / Relier"
                       : info.conflict ? "Conflit / priorite banque A-B-C-D"
                       : m.module < 0 ? "Non assignee"
                                    : (m.module == anks::performance::engineTarget
                                           ? juce::String("Moteur")
                                           : "Instance " + juce::String(m.module + 1)) +
                                          (m.mode == 2   ? " / dessin"
                                           : m.mode      ? " / LFO"
                                           : m.recording ? " / REC"
                                           : m.hasCurve  ? " / boucle"
                                                         : " / manuel"),
                       juce::dontSendNotification);
        repaint();
    }
};
class MacrosPanel final : public juce::Component, private juce::Timer {
    ModularProcessor& processor;
    juce::Label title;
    juce::ComboBox bank;
    std::array<std::unique_ptr<MacroCard>, 8> cards;
    std::function<void(int)> drawCallback;
    int boundBank = -1;
    void rebuild() {
        boundBank = processor.macroBank();
        bank.setSelectedId(boundBank + 1, juce::dontSendNotification);
        for (int i = 0; i < 8; ++i) {
            cards[size_t(i)] = std::make_unique<MacroCard>(processor, processor.macroBank() * 8 + i);
            cards[size_t(i)]->onDraw = drawCallback;
            addAndMakeVisible(*cards[size_t(i)]);
        }
        title.setText(processor.macroBankName(processor.macroBank()), juce::dontSendNotification);
        resized();
    }
public:
    void setDrawCallback(const std::function<void(int)>& open) {
        drawCallback = open;
        for (auto& c : cards)
            c->onDraw = open;
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff17161a));
        g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(.5f), 8);
        g.setColour(juce::Colour(0xff3d3036));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f), 8, 1);
    }
    MacrosPanel(ModularProcessor& p) : processor(p) {
        setComponentID("macros_panel");
        addAndMakeVisible(title);
        title.setEditable(false, true);
        title.setTooltip("Double-clic : renommer la banque. Les quatre banques restent actives.");
        title.onTextChange = [this] { processor.setMacroBankName(processor.macroBank(), title.getText()); };
        addAndMakeVisible(bank);
        bank.setComponentID("macro_bank_select");
        bank.addItemList(juce::StringArray{"A / 1-8", "B / 9-16", "C / 17-24", "D / 25-32"}, 1);
        bank.setSelectedId(p.macroBank() + 1, juce::dontSendNotification);
        bank.onChange = [this] {
            processor.setMacroBank(bank.getSelectedId() - 1);
            rebuild();
        };
        rebuild();
        startTimerHz(10);
    }
    void resized() override {
        title.setBounds(8, 6, getWidth() - 166, 28);
        bank.setBounds(getWidth() - 150, 6, 142, 28);
        const int w = (getWidth() - 24) / 2, h = (getHeight() - 76) / 4;
        for (int i = 0; i < 8; ++i)
            if (cards[size_t(i)])
                cards[size_t(i)]->setBounds(8 + (i % 2) * (w + 8), 40 + (i / 2) * (h + 8), w, h);
    }
private:
    void timerCallback() override {
        if (processor.macroBank() != boundBank)
            rebuild();
        else if (title.getText() != processor.macroBankName(boundBank))
            title.setText(processor.macroBankName(boundBank), juce::dontSendNotification);
    }
};
#include "DrawingEditor.h"
// 1.15.2 : une piste de boucle (Charger, Play / Stop, Mute, Solo, effacer, nom, mesures).
class LoopLane final : public juce::Component {
public:
    LoopLane(ModularProcessor& p, int i) : processor(p), index(i) {
        setComponentID("loop_lane_" + juce::String(i));
        for (auto* c : std::array<juce::Component*, 12>{
                 {&load, &play, &mute, &solo, &remove, &name, &measures, &bpm, &volume, &resume, &audio,
                  &editSample}})
            addAndMakeVisible(*c);
        setupVolume(p, i);
        setupBounceButtons();
        addChildComponent(postRack);
        postRack.setButtonText("Rack");
        postRack.setComponentID("loop_post_rack_" + juce::String(index));
        postRack.setVisible(index == 0);
        postRack.onClick = [this] {
            auto* editor = findParentComponentOfClass<juce::AudioProcessorEditor>();
            const auto anchor = editor ? editor->getLocalArea(&postRack, postRack.getLocalBounds())
                                       : postRack.getScreenBounds();
            juce::CallOutBox::launchAsynchronously(
                sameControlScale(std::make_unique<PostRackPanel>(processor), postRack), anchor, editor);
        };
        editSample.setButtonText("Editer");
        editSample.setComponentID("loop_sequence_" + juce::String(index));
        editSample.setTooltip("Ouvrir cette boucle dans le sequenceur : region, notes et declenchements.");
        editSample.onClick = [this] { processor.requestSampleEditor(index); };
        load.setButtonText("Charger " + juce::String(i + 1));
        remove.setButtonText("X");
        remove.onClick = [this] {
            processor.removeLoop(index);
        };
        play.setButtonText("Play");
        play.setClickingTogglesState(true);
        play.setTooltip("Play / Stop de la piste : une piste relancee repart au debut de son cycle suivant");
        mute.setButtonText("Mute");
        solo.setButtonText("Solo");
        auto pre = "loop" + juce::String(i + 1);
        play.setComponentID(pre + "_play");
        attachments[0] = std::make_unique<Attachment>(p.state, pre + "_play", play);
        attachments[1] = std::make_unique<Attachment>(p.state, pre + "_mute", mute);
        attachments[2] = std::make_unique<Attachment>(p.state, pre + "_solo", solo);
        measures.setComponentID("loop_measures_" + juce::String(i));
        measures.addItemList(juce::StringArray{"1/4", "1/2", "1", "2", "4", "8", "16", "32"}, 1);
        measures.setTooltip("Duree musicale du fichier. Corriger si l estimation est incorrecte.");
        measures.onChange = [this] {
            const int n = measures.getSelectedId() - 1;
            if (!updating && n >= 0 && n < 8)
                processor.setLoopBeats(index, beatChoices[size_t(n)]);
        };
        bpm.setFont(11.f);
        name.setFont(12.f);
        load.onClick = [this] {
            choose();
        };
    }
    void refresh() {
        updating = true;
        auto label = processor.loopLabel(index);
        name.setText(label, juce::dontSendNotification);
        name.setTooltip(label);
        const double count = processor.loopBeats(index);
        int id = 0;
        for (size_t n = 0; n < beatChoices.size(); ++n)
            if (std::abs(count - beatChoices[n]) < 1e-6)
                id = int(n) + 1;
        measures.setSelectedId(id, juce::dontSendNotification);
        const double tempo = processor.loopSourceBpm(index);
        editSample.setEnabled(tempo > 0);
        postRack.setEnabled(tempo > 0);
        bpm.setText(tempo > 0 ? "Source " + juce::String(tempo, 1) + " BPM" : "Vide",
                    juce::dontSendNotification);
        play.setButtonText(play.getToggleState() ? "Play" : "Stop");
        const bool editing = processor.editingBounceTrack() == index;
        resume.setButtonText(editing ? "Rebouncer" : "Reprendre");
        resume.setEnabled(processor.hasBounceState(index) && !processor.bounceBusy());
        audio.setVisible(editing);
        updating = false;
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff44353a));
        g.drawRect(getLocalBounds());
    }
    void resized() override {
        const int w = getWidth();
        load.setBounds(6, 4, 92, 24);
        play.setBounds(104, 4, 52, 24);
        mute.setBounds(162, 4, 66, 24);
        solo.setBounds(232, 4, 62, 24);
        remove.setBounds(w - 30, 4, 24, 24);
        name.setBounds(6, 31, w - 286, 22);
        bpm.setBounds(w - 274, 31, 96, 22);
        resume.setBounds(w - 174, 31, 104, 22);
        audio.setBounds(w - 66, 31, 60, 22);
        measures.setBounds(6, 56, 84, 24);
        editSample.setBounds(96, 56, 64, 24);
        postRack.setBounds(166, 56, 50, 24);
        volume.setBounds(index == 0 ? 222 : 166, 56, w - (index == 0 ? 228 : 172), 24);
    }

private:
    using Attachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    static constexpr std::array<double, 8> beatChoices{{1, 2, 4, 8, 16, 32, 64, 128}};
    ModularProcessor& processor;
    int index;
    juce::TextButton load, remove, play, resume, audio, editSample, postRack;
    juce::ToggleButton mute, solo;
    juce::Label name, bpm;
    juce::ComboBox measures;
    juce::Slider volume;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volumeAttachment;
    std::array<std::unique_ptr<Attachment>, 3> attachments;
    void reportBounce(const juce::String& error) {
        if (error.isNotEmpty())
            juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Bounce", error);
        refresh();
    }
    void setupBounceButtons() {
        resume.setComponentID("loop_resume_" + juce::String(index));
        audio.setComponentID("loop_return_audio_" + juce::String(index));
        resume.setTooltip("Reprendre la construction de ce bounce ; puis rebouncer sur cette piste.");
        audio.setButtonText("Audio");
        audio.setTooltip("Revenir au dernier audio conserve, sans enregistrer les retouches du rack.");
        resume.setButtonText("Reprendre");
        resume.setEnabled(false);
        resume.onClick = [this] {
            if (processor.editingBounceTrack() == index) {
                reportBounce(processor.rebounce(index));
                return;
            }
            juce::Component::SafePointer<LoopLane> safe(this);
            juce::AlertWindow::showOkCancelBox(juce::AlertWindow::QuestionIcon, "Reprendre le bounce",
                "Le rack et la sequence du synthe seront remplaces. Sauvegardez votre travail actuel. "
                "Les autres pistes et le mixage seront conserves.", "Reprendre", "Annuler", nullptr,
                juce::ModalCallbackFunction::create([safe](int result) {
                    if (safe && result)
                        safe->reportBounce(safe->processor.resumeBounce(safe->index));
                }));
        };
        audio.onClick = [this] {
            processor.finishBounceEdit();
            refresh();
        };
        audio.setVisible(false);
    }
    // 1.16.2 : volume de la piste (dB ; tout a gauche = coupe ; double-clic = 0 dB).
    void setupVolume(ModularProcessor& p, int i) {
        const auto id = "loop" + juce::String(i + 1) + "_level";
        volume.setComponentID(id);
        volume.setSliderStyle(juce::Slider::LinearHorizontal);
        volume.setTextBoxStyle(juce::Slider::TextBoxRight, false, 58, 20);
        volume.setTooltip("Volume de la piste ; double-clic : 0 dB");
        volumeAttachment =
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state, id, volume);
        // Apres l'attache (qui pose son propre texte) : « off » tout en bas, sinon les dB.
        volume.textFromValueFunction = [](double v) {
            return v <= anks::offDb ? juce::String("off") : juce::String(v, 1) + " dB";
        };
        volume.setDoubleClickReturnValue(true, 0);
        volume.updateText();
        bpm.setJustificationType(juce::Justification::centredRight);
    }
    std::unique_ptr<juce::FileChooser> chooser;
    bool updating = false;
    void choose() {
        chooser =
            std::make_unique<juce::FileChooser>("Charger une boucle", juce::File{}, "*.wav;*.aif;*.aiff");
        juce::Component::SafePointer<LoopLane> safe(this);
        chooser->launchAsync(
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe](const juce::FileChooser& c) {
                if (!safe || c.getResult() == juce::File{})
                    return;
                auto error = safe->processor.loadLoop(safe->index, c.getResult());
                if (error.isNotEmpty())
                    juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Boucle", error);
            });
    }
};
// 1.15.2 : 16 pistes, 8 visibles ; les fleches deplacent la fenetre d'une piste (1-8, 2-9 ... 9-16).
class LoopsPanel final : public juce::Component, private juce::Timer {
public:
    static constexpr int shown = 8, top = 50;
    LoopsPanel(ModularProcessor& p) {
        setComponentID("loops_panel");
        addAndMakeVisible(title);
        title.setText("BOUCLES / ACCOMPAGNEMENT", juce::dontSendNotification);
        addAndMakeVisible(hint);
        hint.setText("15 pistes - sync au tempo, hauteur conservee", juce::dontSendNotification);
        hint.setFont(11.f);
        for (int i = 0; i < ModularProcessor::audioTrackCount; ++i) {
            lanes[size_t(i)] = std::make_unique<LoopLane>(p, i);
            addChildComponent(*lanes[size_t(i)]);
        }
        for (auto* b : {&up, &down})
            addAndMakeVisible(*b);
        up.setComponentID("loops_up");
        down.setComponentID("loops_down");
        up.setButtonText(juce::CharPointer_UTF8("\xe2\x96\xb2"));
        down.setButtonText(juce::CharPointer_UTF8("\xe2\x96\xbc"));
        up.onClick = [this] {
            showFrom(first - 1);
        };
        down.onClick = [this] {
            showFrom(first + 1);
        };
        startTimerHz(4);
    }
    int firstShown() const { return first; }
    void showFrom(int lane) {
        first = juce::jlimit(0, ModularProcessor::audioTrackCount - shown, lane);
        resized();
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff17161a));
        g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(.5f), 8);
        g.setColour(juce::Colour(0xff3d3036));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f), 8, 1);
        g.setColour(juce::Colour(0xffa59992));
        g.setFont(11.f);
        g.drawText("Pistes " + juce::String(first + 1) + "-" + juce::String(first + shown), getWidth() - 160,
                   30, 92, 16, juce::Justification::centredRight);
    }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override {
        showFrom(first + (w.deltaY < 0 ? 1 : -1));
    }
    void resized() override {
        title.setBounds(8, 6, getWidth() - 90, 22);
        hint.setBounds(8, 28, getWidth() - 170, 18);
        up.setBounds(getWidth() - 62, 8, 26, 34);
        down.setBounds(getWidth() - 32, 8, 26, 34);
        const int h = (getHeight() - top - 6) / shown;
        for (int i = 0; i < ModularProcessor::audioTrackCount; ++i) {
            const bool visible = i >= first && i < first + shown;
            lanes[size_t(i)]->setVisible(visible);
            if (visible)
                lanes[size_t(i)]->setBounds(6, top + (i - first) * h, getWidth() - 12, h - 4);
        }
        up.setEnabled(first > 0);
        down.setEnabled(first < ModularProcessor::audioTrackCount - shown);
        repaint();
    }

private:
    juce::Label title, hint;
    juce::TextButton up, down;
    std::array<std::unique_ptr<LoopLane>, ModularProcessor::audioTrackCount> lanes;
    int first = 0;
    void timerCallback() override {
        if (!isShowing())
            return;
        for (int i = first; i < first + shown; ++i)
            lanes[size_t(i)]->refresh();
    }
};
