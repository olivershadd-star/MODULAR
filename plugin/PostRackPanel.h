#pragma once
class PostFxDetails final : public juce::Component {
    std::vector<std::unique_ptr<ParamKnob>> knobs;
public:
    explicit PostFxDetails(ModularProcessor& p) {
        for (int side = 0; side < 2; ++side) {
            const int field = side == 0 ? anks::post::FxAKind : anks::post::FxBKind;
            const int kind = int(p.state.getRawParameterValue(p.postRackParameterId(field))->load());
            for (int i = 0; i < anks::fxCounts[size_t(kind)]; ++i) {
                auto knob = std::make_unique<ParamKnob>(p);
                knob->bind(p.postRackParameterId((side == 0 ? anks::post::A1 : anks::post::B1) + i),
                           juce::String(side == 0 ? "A / " : "B / ")
                               + anks::fxLabels[size_t(kind)][size_t(i)]);
                addAndMakeVisible(*knob);
                knobs.push_back(std::move(knob));
            }
        }
        setSize(290, juce::jmax(100, ((int(knobs.size()) + 3) / 4) * 90 + 10));
    }
    void resized() override {
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i]->setBounds(10 + int(i % 4) * 68, 6 + int(i / 4) * 90, 64, 82);
    }
};
class PostRackSection final : public juce::Component, private juce::Timer {
    using State = juce::AudioProcessorValueTreeState;
    ModularProcessor& p;
    bool fx, rebuilding = false;
    int lastA = -1, lastB = -1;
    juce::Label title;
    juce::ComboBox type, mode;
    juce::ToggleButton on, sideA, sideB, swap;
    juce::TextButton details;
    std::array<std::unique_ptr<ParamKnob>, 8> knobs;
    std::array<std::unique_ptr<State::ButtonAttachment>, 4> buttons;
    std::unique_ptr<State::ComboBoxAttachment> typeAttachment, modeAttachment;
    juce::String id(int field) const { return ModularProcessor::postRackParameterId(field); }
    void attach(juce::ToggleButton& button, int field, int index, const char* text) {
        addAndMakeVisible(button);
        button.setComponentID(id(field));
        button.setButtonText(text);
        buttons[size_t(index)] = std::make_unique<State::ButtonAttachment>(p.state, id(field), button);
    }
    void configureMenus() {
        using namespace anks::post;
        if (fx) {
            juce::StringArray names;
            for (const auto* name : anks::fxNames)
                names.add(name);
            type.addItemList(names, 1);
            mode.addItemList(names, 1);
            mode.setComponentID(id(FxBKind));
            attach(sideA, FxAOn, 1, "A ON");
            attach(sideB, FxBOn, 2, "B ON");
            attach(swap, FxReverse, 3, "B > A");
        } else {
            type.addItemList(juce::StringArray{"Vide", "Filtre", "Saturation"}, 1);
            typeAttachment = std::make_unique<State::ComboBoxAttachment>(p.state, id(ToneKind), type);
        }
        type.setComponentID(id(fx ? FxAKind : ToneKind));
        type.onChange = [this] {
            if (!rebuilding && fx)
                p.selectPostRackFx(0, type.getSelectedId() - 1);
            rebuild();
        };
        if (fx)
            mode.onChange = [this] {
                if (!rebuilding)
                    p.selectPostRackFx(1, mode.getSelectedId() - 1);
                rebuild();
            };
    }
    std::vector<std::pair<int, juce::String>> fields(int a, int b) {
        using namespace anks::post;
        std::vector<std::pair<int, juce::String>> result;
        if (fx) {
            for (int side = 0; side < 2; ++side) {
                const int kind = side == 0 ? a : b;
                for (int i = 0; i < anks::fxCounts[size_t(kind)] && result.size() < 6; ++i)
                    result.emplace_back((side == 0 ? A1 : B1) + i,
                        juce::String(side == 0 ? "A / " : "B / ")
                               + anks::fxLabels[size_t(kind)][size_t(i)]);
            }
        } else {
            const std::array<int, 6> f = a == 1
                ? std::array<int, 6>{Cutoff, Q, LfoRate, LfoDepth, Morph, Follow}
                : std::array<int, 6>{Drive, Bias, Asym, Highpass, Tone, -1};
            for (const int field : f)
                result.emplace_back(field, field >= 0 ? anks::post::fields[size_t(field)].label : "");
        }
        result.resize(6, {-1, {}});
        result.emplace_back(fx ? FxMix : ToneMix, "Mix");
        result.emplace_back(fx ? FxLevel : ToneLevel, "Sortie dB");
        if (!fx && a == 0)
            result.clear();
        return result;
    }
    void rebuild() {
        if (rebuilding)
            return;
        rebuilding = true;
        using namespace anks::post;
        lastA = int(p.state.getRawParameterValue(id(fx ? FxAKind : ToneKind))->load());
        lastB = fx ? int(p.state.getRawParameterValue(id(FxBKind))->load()) : 0;
        if (fx) {
            type.setSelectedId(lastA + 1, juce::dontSendNotification);
            mode.setSelectedId(lastB + 1, juce::dontSendNotification);
        } else {
            modeAttachment.reset();
            mode.clear(juce::dontSendNotification);
            mode.addItemList(lastA == 2 ? juce::StringArray{"Douce", "Dure", "Wavefold"}
                                       : juce::StringArray{"Passe-bas", "Passe-haut", "Bande",
                                                           "Coupe-bande"}, 1);
            mode.setVisible(lastA > 0);
            mode.setComponentID(id(lastA == 2 ? DistoMode : FilterMode));
            modeAttachment = std::make_unique<State::ComboBoxAttachment>(
                p.state, id(lastA == 2 ? DistoMode : FilterMode), mode);
        }
        const auto controls = fields(lastA, lastB);
        for (size_t i = 0; i < knobs.size(); ++i) {
            const bool show = i < controls.size() && controls[i].first >= 0;
            knobs[i]->setVisible(show);
            if (show)
                knobs[i]->bind(id(controls[i].first), controls[i].second);
        }
        rebuilding = false;
    }
    void timerCallback() override {
        const int field = fx ? anks::post::FxAKind : anks::post::ToneKind;
        const int a = int(p.state.getRawParameterValue(id(field))->load());
        const int b = fx ? int(p.state.getRawParameterValue(id(anks::post::FxBKind))->load()) : 0;
        if (a != lastA || b != lastB)
            rebuild();
    }
public:
    PostRackSection(ModularProcessor& processor, bool effects) : p(processor), fx(effects) {
        addAndMakeVisible(title);
        title.setText(fx ? "FX Rack" : "Traitement", juce::dontSendNotification);
        addAndMakeVisible(type);
        addAndMakeVisible(mode);
        attach(on, fx ? anks::post::FxOn : anks::post::ToneOn, 0, "ON");
        for (auto& knob : knobs) {
            knob = std::make_unique<ParamKnob>(p);
            addChildComponent(*knob);
        }
        configureMenus();
        if (fx) {
            addAndMakeVisible(details);
            details.setButtonText("...");
            details.onClick = [this] {
                auto* editor = findParentComponentOfClass<juce::AudioProcessorEditor>();
                const auto anchor = editor ? editor->getLocalArea(&details, details.getLocalBounds())
                                           : details.getScreenBounds();
                juce::CallOutBox::launchAsynchronously(
                    sameControlScale(std::make_unique<PostFxDetails>(p), details),
                    anchor, editor);
            };
        }
        rebuild();
        startTimerHz(10);
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff67404a));
        g.drawRect(getLocalBounds());
    }
    void resized() override {
        title.setBounds(10, 4, 90, 24);
        type.setBounds(104, 4, fx ? 156 : 180, 24);
        mode.setBounds(fx ? 266 : 290, 4, fx ? 156 : 132, 24);
        on.setBounds(436, 4, 82, 24);
        sideA.setBounds(10, 30, 78, 20);
        sideB.setBounds(94, 30, 78, 20);
        swap.setBounds(184, 30, 90, 20);
        details.setBounds(478, 30, 38, 20);
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i]->setBounds(10 + int(i) * 64, 55, 64, 82);
    }
};
class PostRackPanel final : public juce::Component {
    ModularProcessor& p;
    juce::Label title, description, footer;
    juce::ToggleButton enabled, reversed;
    PostRackSection tone, fx;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 2> attachments;
public:
    explicit PostRackPanel(ModularProcessor& processor) : p(processor), tone(p, false), fx(p, true) {
        for (auto* c : std::array<juce::Component*, 7>{
                 &title, &description, &footer, &enabled, &reversed, &tone, &fx})
            addAndMakeVisible(*c);
        title.setText("PISTE 1 / RACK AVAL", juce::dontSendNotification);
        description.setText("WAV ou bounce -> traitements -> console", juce::dontSendNotification);
        footer.setText("Prototype piste 1 / effets non imprimes par Rebouncer la source",
                       juce::dontSendNotification);
        enabled.setButtonText("Rack ON");
        reversed.setButtonText("FX > Traitement");
        enabled.setComponentID(p.postRackParameterId(anks::post::Enabled));
        reversed.setComponentID(p.postRackParameterId(anks::post::Reverse));
        attachments[0] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            p.state, p.postRackParameterId(anks::post::Enabled), enabled);
        attachments[1] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            p.state, p.postRackParameterId(anks::post::Reverse), reversed);
        setSize(552, 410);
    }
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff1b191e)); }
    void resized() override {
        title.setBounds(12, 4, 370, 26);
        enabled.setBounds(422, 4, 112, 26);
        description.setBounds(12, 32, 340, 24);
        reversed.setBounds(366, 32, 170, 24);
        tone.setBounds(8, 64, 536, 154);
        fx.setBounds(8, 226, 536, 154);
        footer.setBounds(12, 384, 528, 22);
    }
};
