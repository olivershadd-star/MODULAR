#pragma once
#include "PluginProcessor.h"
#include "WindowLayout.h"
#include "SimpleSequenceStrip.h"
inline constexpr int knobWidth = 70, knobHeight = 88;
class KnobLook final : public juce::LookAndFeel_V4 {
public:
    KnobLook() {
        const juce::Colour bg(0xff111114), panel(0xff1b1b20), edge(0xff393237), text(0xffded6c7),
            red(0xffe33d49), yellow(0xffd7b75d);
        setColour(juce::ResizableWindow::backgroundColourId, bg);
        setColour(juce::Label::textColourId, text);
        setColour(juce::TextButton::buttonColourId, panel);
        setColour(juce::TextButton::buttonOnColourId, red.darker(.5f));
        setColour(juce::TextButton::textColourOffId, text);
        setColour(juce::TextButton::textColourOnId, text);
        setColour(juce::ComboBox::backgroundColourId, panel);
        setColour(juce::ComboBox::outlineColourId, edge);
        setColour(juce::ComboBox::textColourId, text);
        setColour(juce::ComboBox::arrowColourId, red);
        setColour(juce::PopupMenu::backgroundColourId, bg);
        setColour(juce::PopupMenu::textColourId, text);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, red.darker(.7f));
        setColour(juce::PopupMenu::highlightedTextColourId, text);
        setColour(juce::ToggleButton::textColourId, text);
        setColour(juce::ToggleButton::tickColourId, yellow);
        setColour(juce::ToggleButton::tickDisabledColourId, edge);
        setColour(juce::Slider::textBoxTextColourId, text);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::ScrollBar::thumbColourId, red.withAlpha(.55f));
        setColour(juce::ScrollBar::backgroundColourId, bg);
    }
    void drawCallOutBoxBackground(juce::CallOutBox&, juce::Graphics& g, const juce::Path& path,
                                  juce::Image&) override {
        g.setColour(juce::Colour(0xff111114));
        g.fillPath(path);
        g.setColour(juce::Colour(0xff67404a));
        g.strokePath(path, juce::PathStrokeType(1.f));
    }
    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour& c, bool hover,
                              bool down) override {
        auto r = b.getLocalBounds().toFloat().reduced(.5f);
        g.setColour(c.brighter(down ? .15f : hover ? .07f : 0.f));
        g.fillRect(r);
        g.setColour(juce::Colour(hover ? 0xffe33d49 : 0xff44353a));
        g.drawRect(r, 1.f);
    }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float position, float begin,
                          float end, juce::Slider& s) override {
        auto r = juce::Rectangle<float>(float(x), float(y), float(w), float(h)).reduced(3);
        float radius = juce::jmax(1.f, juce::jmin(r.getWidth(), r.getHeight()) * .5f - 3),
              cx = r.getCentreX(), cy = r.getCentreY();
        float angle = begin + position * (end - begin);
        g.setColour(juce::Colour(0xff101012));
        g.fillEllipse(cx - radius + 4, cy - radius + 4, 2 * radius - 8, 2 * radius - 8);
        juce::Path bg, fg;
        bg.addCentredArc(cx, cy, radius, radius, 0, begin, end, true);
        fg.addCentredArc(cx, cy, radius, radius, 0, begin, angle, true);
        g.setColour(juce::Colour(0xff494047));
        g.strokePath(bg, juce::PathStrokeType(1.f));
        g.setColour(
            s.findColour(juce::Slider::rotarySliderFillColourId).withAlpha(s.isEnabled() ? 1.f : .3f));
        g.strokePath(fg, juce::PathStrokeType(1.7f));
        for (int i = 0; i < 11; ++i) {
            float a = begin + (end - begin) * i / 10;
            g.setColour(juce::Colour(0xff55464a));
            g.drawLine(cx + std::sin(a) * (radius + 2), cy - std::cos(a) * (radius + 2),
                       cx + std::sin(a) * (radius + 4), cy - std::cos(a) * (radius + 4), .6f);
        }
        g.setColour(juce::Colour(0xffded6c7));
        g.drawLine(cx + std::sin(angle) * radius * .38f, cy - std::cos(angle) * radius * .38f,
                   cx + std::sin(angle) * radius * .80f, cy - std::cos(angle) * radius * .80f, 1.2f);
    }
};
// Knob gestures always address real, stable processor parameters (including shared body controls).
class ParamKnob final : public juce::Component, private juce::Timer {
public:
    ParamKnob(ModularProcessor& p) : processor(p) {
        addAndMakeVisible(label);
        addAndMakeVisible(slider);
        slider.setLookAndFeel(&look);
        label.setJustificationType(juce::Justification::centred);
        label.setFont(juce::Font{juce::FontOptions{11.f}});
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 17);
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffe33d49));
        slider.onDragStart = [this] {
            dragging = true;
            gesture(true);
        };
        slider.onDragEnd = [this] {
            gesture(false);
            dragging = false;
            if (pendingId.isNotEmpty()) {
                auto id = pendingId, name = pendingName, link = pendingPartner;
                pendingId.clear();
                bind(id, name, link);
            }
        };
        slider.onValueChange = [this] {
            if (!parameter)
                return;
            if (!dragging)
                gesture(true);
            parameter->setValueNotifyingHost(parameter->convertTo0to1(float(slider.getValue())));
            if (partner && linkedNow())
                partner->setValueNotifyingHost(partner->convertTo0to1(float(slider.getValue())));
            if (!dragging)
                gesture(false);
        };
        startTimerHz(20);
    }
    ~ParamKnob() override {
        if (dragging)
            gesture(false);
        slider.setLookAndFeel(nullptr);
    }
    void bind(const juce::String& id, const juce::String& name, const juce::String& linked = {}) {
        if (dragging) {
            pendingId = id;
            pendingName = name;
            pendingPartner = linked;
            return;
        }
        parameter = processor.state.getParameter(id);
        partner = linked.isEmpty() ? nullptr : processor.state.getParameter(linked);
        setComponentID(id);
        slider.setComponentID(id);
        label.setText(name, juce::dontSendNotification);
        if (parameter) {
            auto range = parameter->getNormalisableRange();
            slider.setRange(range.start, range.end, range.interval);
            slider.setSkewFactor(range.skew);
            if (id.endsWith("_fx_frequency")) {
                auto pre = id.upToLastOccurrenceOf("_fx_frequency", false, false);
                if (auto* t = processor.state.getRawParameterValue(pre + "_type"))
                    if (int(t->load()) == 13) {
                        slider.setRange(20, range.end, range.interval);
                        slider.setSkewFactor(range.skew);
                    }
            } // Focus the physical knob on subtle granular values, without changing host automation.
            const bool grain = id.endsWith("_grain_size"), density = id.endsWith("_density"),
                       lookback = id.startsWith("m") && id.endsWith("_position") && !id.contains("_b1_") &&
                                  !id.contains("_b2_"),
                       scatter = id.endsWith("_scatter");
            if (grain || lookback)
                slider.setSkewFactor(.4);
            else if (density || scatter)
                slider.setSkewFactor(.5);
            slider.setMouseDragSensitivity(grain || density || lookback || scatter ? 500 : 250);
            bool percent =
                id.endsWith("_sg_speed") || id.endsWith("_sg_ring") || id.endsWith("_sg_doppler") ||
                id.endsWith("_sg_tremolo") || id.endsWith("_sg_width") || id.endsWith("_sg_noise") ||
                id.endsWith("_sg_spread") || id.endsWith("_chorus_width") || id.endsWith("_phaser_stereo") ||
                id.endsWith("_phaser_spread") || id.endsWith("_grain_width") ||
                id.endsWith("_grain_softness") || id.endsWith("_ring_offset") ||
                id.endsWith("_crush_jitter") || id.endsWith("_crush_dither") || id.endsWith("_delay_sat") ||
                id.endsWith("_delay_spread") || id.endsWith("_mix") || id.endsWith("_feedback") ||
                id.endsWith("_scatter") || id.endsWith("_depth") || id.endsWith("_brightness") ||
                id.endsWith("_balance") || id.endsWith("_sustain") || id == "fm_velocity" ||
                id.contains("_b1_position") || id.contains("_b2_position");
            slider.textFromValueFunction =
                percent ? std::function<juce::String(double)>(
                              [](double v) { return juce::String(v * 100, 1) + " %"; })
                        : std::function<juce::String(double)>([this](double v) {
                              return juce::String(v, slider.getNumDecimalPlacesToDisplay());
                          });
            slider.valueFromTextFunction =
                percent ? std::function<double(const juce::String&)>(
                              [](const juce::String& t) { return t.getDoubleValue() / 100; })
                        : std::function<double(const juce::String&)>(
                              [](const juce::String& t) { return t.getDoubleValue(); });
            if (id.endsWith("_ring_shape")) {
                slider.textFromValueFunction = [](double v) {
                    return juce::String(v < .5 ? "Sinus" : v < 1.5 ? "Triangle" : "Carre");
                };
                slider.valueFromTextFunction = [](const juce::String& t) {
                    return t.startsWithIgnoreCase("tri")   ? 1.
                           : t.startsWithIgnoreCase("car") ? 2.
                                                           : t.getDoubleValue();
                };
            }
            if (id.endsWith("_sg_shape")) {
                slider.textFromValueFunction = [](double v) {
                    const char* names[] = {"Douce", "Dure",   "Asym", "Sinus",
                                           "Fold",  "Rectif", "Fuzz", "Harm. 3"};
                    return juce::String(names[juce::jlimit(0, 7, int(v))]);
                };
                slider.valueFromTextFunction = [](const juce::String& t) {
                    const char* names[] = {"Douce", "Dure",   "Asym", "Sinus",
                                           "Fold",  "Rectif", "Fuzz", "Harm. 3"};
                    for (int i = 0; i < 8; ++i)
                        if (t.equalsIgnoreCase(names[i]))
                            return double(i);
                    return t.getDoubleValue();
                };
            }
            slider.setDoubleClickReturnValue(true, parameter->convertFrom0to1(parameter->getDefaultValue()));
            {
                double live = processor.liveModulation(getComponentID());
                slider.setValue(std::isfinite(live) ? live
                                                    : parameter->convertFrom0to1(parameter->getValue()),
                                juce::dontSendNotification);
            }
        }
    }
    void resized() override {
        label.setBounds(0, 0, knobWidth, 17);
        slider.setBounds(1, 16, knobWidth - 2, knobHeight - 16);
    }
    juce::Slider slider;

private:
    ModularProcessor& processor;
    KnobLook look;
    juce::Label label;
    juce::RangedAudioParameter *parameter = nullptr, *partner = nullptr;
    bool dragging = false;
    juce::String pendingId, pendingName, pendingPartner;
    bool linkedNow() const {
        auto id = getComponentID();
        auto key = id.upToFirstOccurrenceOf("_", true, false) + "link";
        auto* p = processor.state.getRawParameterValue(key);
        return p && p->load() > .5f;
    }
    void gesture(bool start) {
        for (auto* p : {parameter, partner})
            if (p) {
                if (start)
                    p->beginChangeGesture();
                else
                    p->endChangeGesture();
            }
    }
    bool editing() const {
        for (int i = 0; i < slider.getNumChildComponents(); ++i)
            if (auto* l = dynamic_cast<juce::Label*>(slider.getChildComponent(i)))
                if (l->isBeingEdited())
                    return true;
        return false;
    }
    void timerCallback() override {
        if (isShowing() && parameter && !dragging && !editing()) {
            double live = processor.liveModulation(getComponentID());
            slider.setValue(std::isfinite(live) ? live : parameter->convertFrom0to1(parameter->getValue()),
                            juce::dontSendNotification);
        }
    }
};
inline float canvasControlScale(juce::Component& anchor) {
    for (auto* p = anchor.getParentComponent(); p; p = p->getParentComponent())
        if (p->getComponentID() == "rack_canvas")
            return p->getTransform().mat00;
    return 1.f;
}
class ScaledControls final : public juce::Component, private juce::Timer {
    std::unique_ptr<juce::Component> content;
    juce::Component::SafePointer<juce::Component> anchor;
    float scale = -1;
    void updateScale() {
        if (!anchor)
            return;
        float next = canvasControlScale(*anchor);
        if (next == scale)
            return;
        scale = next;
        content->setTransform(juce::AffineTransform::scale(scale));
        setSize(int(std::ceil(content->getWidth() * scale)), int(std::ceil(content->getHeight() * scale)));
    }
    void timerCallback() override { updateScale(); }

public:
    ScaledControls(std::unique_ptr<juce::Component> c, juce::Component& a)
        : content(std::move(c)), anchor(&a) {
        addAndMakeVisible(*content);
        updateScale();
        startTimerHz(10);
    }
};
inline std::unique_ptr<juce::Component> sameControlScale(std::unique_ptr<juce::Component> panel,
                                                         juce::Component& anchor) {
    return std::make_unique<ScaledControls>(std::move(panel), anchor);
}
class ParamChoice final : public juce::Component {
    juce::Label label;
    juce::ComboBox choice;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;

public:
    ParamChoice(ModularProcessor& p, const juce::String& id, const juce::String& title,
                const juce::StringArray& options) {
        addAndMakeVisible(label);
        label.setText(title, juce::dontSendNotification);
        label.setFont(juce::Font{juce::FontOptions{11.f}});
        addAndMakeVisible(choice);
        choice.addItemList(options, 1);
        choice.setComponentID(id);
        attachment =
            std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.state, id, choice);
    }
    void resized() override {
        label.setBounds(0, 0, getWidth(), 34);
        choice.setBounds(1, 39, getWidth() - 2, 25);
    }
};
#include "PerformancePanels.h"
class ModuleDetails final : public juce::Component {
public:
    ModuleDetails(ModularProcessor& p, int identity, int type) {
        auto prefix = "m" + juce::String(identity + 1) + "_";
        bool eqMode =
            type == Module::Filter && p.state.getRawParameterValue(prefix + "filter_mode")->load() > 3.5f;
        for (auto& f : anks::rackFields) {
            bool show = f.group == 0 ||
                        (f.group == 100 &&
                         (type == Module::RingMod || type == Module::Phaser || type == Module::Comb) &&
                         (type != Module::RingMod || juce::String(f.id) == "fx_frequency")) ||
                        (type == Module::Phaser && f.group == 6) || f.group == 100 + type ||
                        (type < Module::RingMod && f.group == type) ||
                        (type == Module::Resonator && (f.group == 10 || f.group == 11)) ||
                        (type == Module::Filter && eqMode && f.group == 12) ||
                        ((type == Module::Saturation || type == Module::Delay) && f.group == 30);
            if (type >= Module::SurgeWaveshaper) {
                auto key = juce::String(f.id);
                show = f.group == 0 || (type == Module::SurgeWaveshaper && f.group == 116) ||
                       (type == Module::SurgeTreemonster &&
                        (f.group == 117 || key == "sg_low" || key == "sg_high")) ||
                       (type == Module::SurgeRotary && (f.group == 118 || key == "sg_drive")) ||
                       (type == Module::SurgeCombulator && f.group == 119);
            } else if (type >= Module::Fm) {
                auto key = juce::String(f.id);
                show = f.group == 0 ||
                       (type == Module::Fm && (key.startsWith("gen_") || key.startsWith("fm_input_"))) ||
                       (type == Module::Wavetable &&
                        (key.startsWith("wt_") || key == "gen_tune" || key == "gen_index"));
            } else if (f.group == 114) {
                auto key = juce::String(f.id);
                show = key == "color"
                           ? (type == Module::FrequencyShifter || type == Module::SpectralFreeze ||
                              type == Module::RingMod || type == Module::BitCrusher || type == Module::Comb)
                           : (type == Module::FrequencyShifter || type == Module::RingMod ||
                              type == Module::Comb);
            }
            if (type == Module::Delay && juce::String(f.id) == "input_hp")
                show = true;
            if (type == Module::Filter && eqMode && f.group == 2 && juce::String(f.id) != "filter_mode")
                show = false;
            if (juce::String(f.id) == "dsp_v2" && type != Module::FrequencyShifter &&
                type != Module::SpectralFreeze && type != Module::Fm)
                show = false;
            if (juce::String(f.id).startsWith("fm_input_") && type != Module::Fm)
                show = false;
            if (type >= Module::LowPassGate)
                show = false;
            if (!show)
                continue;
            juce::String id(f.id), label(f.label);
            juce::StringArray options;
            if (id.endsWith("_source")) {
                options = {"Aucune", "LFO", "Enveloppe", "Suivi entree"};
                label = id.contains("patch1") ? "Patch 1 : source" : "Patch 2 : source";
            }
            if (id.endsWith("_dest")) {
                options = {"VCF", "VCA"};
                label = id.contains("patch1") ? "Patch 1 : cible" : "Patch 2 : cible";
            }
            if (id == "dsp_v2")
                options = {"Classique", "V2"};
            if (id == "grain_mode")
                options = {"Classique", "Live", "Nuage", "Sync"};
            if (id == "grain_window")
                options = {"Hann", "Triangle", "Plateau"};
            if (id == "grain_freeze" || id == "grain_reverse")
                options = {"Non", "Oui"};
            if (id == "ring_shape")
                options = {"Sinus", "Triangle", "Carre"};
            if (id == "sm_highpass")
                options = {"Passe-bas", "Passe-haut"};
            if (id == "sm_drone")
                options = {"Enveloppe", "VCA ouvert"};
            if (id == "sm_lfo_shape")
                options = {"Sinus", "Triangle"};
            if (id == "freeze_hold")
                options = {"En direct", "Maintenir"};
            std::unique_ptr<juce::Component> control;
            if (!options.isEmpty())
                control = std::make_unique<ParamChoice>(p, prefix + id, label, options);
            else {
                auto k = std::make_unique<ParamKnob>(p);
                k->bind(prefix + id, label);
                control = std::move(k);
            }
            content.addAndMakeVisible(*control);
            controls.push_back(std::move(control));
        }
        if (type >= Module::LowPassGate) {
            if (type == Module::EnvelopeFollower) {
                auto k = std::make_unique<ParamKnob>(p);
                k->bind(prefix + "mix", "Dose globale");
                content.addAndMakeVisible(*k);
                controls.push_back(std::move(k));
            }
            if (type != Module::EnvelopeFollower && type != Module::Drift)
                for (const auto* id : {"mix", "level"}) {
                    auto k = std::make_unique<ParamKnob>(p);
                    k->bind(prefix + id, juce::String(id) == "mix" ? "Mix" : "Sortie dB");
                    content.addAndMakeVisible(*k);
                    controls.push_back(std::move(k));
                }
            for (const auto& f : anks::lightFields)
                if (f.group == type) {
                    const juce::String id(f.id);
                    std::unique_ptr<juce::Component> control;
                    if (id.startsWith("ef_target")) {
                        juce::StringArray options;
                        options.add("Aucune");
                        auto names = p.modulationTargetLabels(identity);
                        for (int i = 0; i < 8; ++i)
                            options.add(juce::String(i + 1) + " : " + names[size_t(i)]);
                        control = std::make_unique<ParamChoice>(p, prefix + id, f.label, options);
                    } else if (id == "lg_mode")
                        control = std::make_unique<ParamChoice>(p, prefix + id, f.label,
                                                                juce::StringArray{"Frappe", "Tenu"});
                    else {
                        auto k = std::make_unique<ParamKnob>(p);
                        k->bind(prefix + id, f.label);
                        control = std::move(k);
                    }
                    content.addAndMakeVisible(*control);
                    controls.push_back(std::move(control));
                }
            for (const auto& f : anks::lifeFields)
                if (f.group == type)
                    addLifeControl(p, prefix, f);
        }
        if (type == Module::FxRack)
            for (int side = 0; side < 2; ++side) {
                auto key = prefix + (side == 0 ? "aw_a_kind" : "aw_b_kind");
                int kind = int(p.state.getRawParameterValue(key)->load());
                for (int n = 0; n < anks::fxCounts[size_t(kind)]; ++n) {
                    auto k = std::make_unique<ParamKnob>(p);
                    k->bind(prefix + anks::fxFields[size_t(side * 5 + n)].id,
                            juce::String(side == 0 ? "A / " : "B / ") +
                                anks::fxLabels[size_t(kind)][size_t(n)]);
                    content.addAndMakeVisible(*k);
                    controls.push_back(std::move(k));
                }
            }
        addAndMakeVisible(view);
        view.setViewedComponent(&content, false);
        content.setSize(312, ((int(controls.size()) + 3) / 4) * 96);
        setSize(330, juce::jmin(400, content.getHeight() + 12));
    }
    ~ModuleDetails() override { view.setViewedComponent(nullptr, false); }
    // Reglages des modules de vie (DERIVE, BANDE) : menus pour les reglages en crans.
    void addLifeControl(ModularProcessor& p, const juce::String& prefix, const anks::RackField& f) {
        const juce::String id(f.id);
        std::unique_ptr<juce::Component> control;
        if (id == "dr_character")
            control = std::make_unique<ParamChoice>(p, prefix + id, f.label,
                                                    juce::StringArray{"Lent", "Cible", "Retour"});
        else if (id == "tp_speed")
            control = std::make_unique<ParamChoice>(
                p, prefix + id, f.label, juce::StringArray{"3,75 po/s", "7,5 po/s", "15 po/s", "30 po/s"});
        else if (id == "tp_bass")
            control = std::make_unique<ParamChoice>(p, prefix + id, f.label, juce::StringArray{"Non", "Oui"});
        else {
            auto k = std::make_unique<ParamKnob>(p);
            k->bind(prefix + id, f.label);
            control = std::move(k);
        }
        content.addAndMakeVisible(*control);
        controls.push_back(std::move(control));
    }
    void resized() override {
        view.setBounds(getLocalBounds());
        for (size_t i = 0; i < controls.size(); ++i)
            controls[i]->setBounds(8 + int(i % 4) * 76, int(i / 4) * 96, knobWidth, knobHeight);
    }

private:
    juce::Component content;
    juce::Viewport view;
    std::vector<std::unique_ptr<juce::Component>> controls;
};
class RackSlot final : public juce::Component, public juce::DragAndDropTarget, private juce::Timer {
    using State = juce::AudioProcessorValueTreeState;

public:
    RackSlot(ModularProcessor& p, int position) : processor(p), slot(position) {
        setComponentID("module_slot_" + juce::String(position));
        addAndMakeVisible(role);
        role.setFont(11.f);
        addAndMakeVisible(type);
        type.addItemList(juce::StringArray{"Vide",
                                           "Double corps",
                                           "Filtre / EQ",
                                           "Disto / Saturation",
                                           "Granulaire",
                                           "Delay",
                                           "Chorus",
                                           "Decalage de frequence",
                                           "Freeze spectral",
                                           "Semi-modulaire",
                                           "Ring mod",
                                           "Bitcrusher",
                                           "Phaser",
                                           "Peigne / Comb",
                                           "FM",
                                           "Wavetable",
                                           "Surge Waveshaper",
                                           "Surge Treemonster",
                                           "Surge Rotary",
                                           "Surge Combulator",
                                           "LPG / Low-pass gate",
                                           "Texture slew",
                                           "Saturation a memoire",
                                           "Suiveur assignable",
                                           "FX Rack",
                                           "Derive (vie du moteur)",
                                           "Bande magnetique",
                                           "Kick (corps de kick)"},
                         1);
        type.changeItemText(6, "Delay (ancien)");
        type.changeItemText(7, "Chorus (ancien)");
        type.setItemEnabled(6, false);
        type.setItemEnabled(7, false);
        type.onChange = [this] {
            if (!rebinding && identity >= 0)
                processor.setModuleType(identity, type.getSelectedId() - 1);
            rebuild();
        };
        addAndMakeVisible(on);
        on.setButtonText("ON");
        addAndMakeVisible(details);
        details.setButtonText("...");
        details.setTooltip("Tous les parametres du module");
        details.onClick = [this] {
            auto* editor = findParentComponentOfClass<juce::AudioProcessorEditor>();
            auto anchor =
                editor ? editor->getLocalArea(&details, details.getLocalBounds()) : details.getScreenBounds();
            juce::CallOutBox::launchAsynchronously(
                sameControlScale(
                    std::make_unique<ModuleDetails>(processor, identity, type.getSelectedId() - 1), details),
                anchor, editor);
        };
        addAndMakeVisible(fxB);
        addAndMakeVisible(swapFx);
        swapFx.setButtonText("<> ");
        swapFx.onClick = [this] {
            auto* p = processor.state.getParameter(prefix() + "aw_reverse");
            p->setValueNotifyingHost(p->getValue() > .5f ? 0 : 1);
            rebuild();
        };
        fxB.onChange = [this] {
            if (!rebinding && lastType == Module::FxRack) {
                processor.selectFx(identity, 1, fxB.getSelectedId() - 1);
                rebuild();
            }
        };
        addAndMakeVisible(selection);
        selection.onChange = [this] {
            if (rebinding)
                return;
            if (lastType == Module::FxRack) {
                processor.selectFx(identity, 0, selection.getSelectedId() - 1);
            }
            if (lastType == Module::Resonator) {
                auto* p = processor.state.getParameter(prefix() + "link");
                p->beginChangeGesture();
                p->setValueNotifyingHost(selection.getSelectedId() == 3 ? 1.f : 0.f);
                p->endChangeGesture();
            }
            rebuild();
        };
        addAndMakeVisible(one);
        addAndMakeVisible(two);
        one.setButtonText("Corps 1");
        two.setButtonText("Corps 2");
        for (auto& k : knobs) {
            k = std::make_unique<ParamKnob>(p);
            addChildComponent(*k);
        }
        bind(position);
        startTimerHz(15);
    }
    void bind(int id) {
        if (identity == id)
            return;
        identity = id;
        typeAttachment.reset();
        onAttachment.reset();
        oneAttachment.reset();
        twoAttachment.reset();
        type.setComponentID(prefix() + "type");
        on.setComponentID(prefix() + "on");
        type.setSelectedId(processor.moduleType(identity) + 1, juce::dontSendNotification);
        onAttachment = std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "on", on);
        rebuild();
    }
    int instance() const { return identity; }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff1b191e));
        g.fillRect(getLocalBounds());
        g.setColour(juce::Colour(0xff413238));
        g.drawRect(getLocalBounds(), 1);
        g.setColour(juce::Colour(0xffe33d49));
        g.fillRect(0, 0, 2, getHeight());
        g.setColour(juce::Colour(0xffe33d49));
        g.setFont(15);
        g.drawText(juce::String::charToString(juce::juce_wchar('A' + slot)) + " / " +
                       juce::String(identity + 1) + " ::",
                   9, 5, 77, 25, juce::Justification::centredLeft);
        if (lastType == Module::Empty) {
            g.setColour(juce::Colour(0xffa59992));
            g.setFont(13);
            g.drawText("Emplacement vide", 15, 45, getWidth() - 30, 40, juce::Justification::centred);
        }
    }
    void resized() override {
        type.setBounds(84, 5, getWidth() - 176, 25);
        on.setBounds(getWidth() - 87, 5, 54, 25);
        details.setBounds(getWidth() - 33, 5, 28, 25);
        selection.setBounds(14, 34, 170, 22);
        fxB.setBounds(202, 34, 170, 22);
        swapFx.setBounds(374, 34, 28, 22);
        const bool besideMenu = lastType == Module::LowPassGate || lastType == Module::EnvelopeFollower ||
                                lastType == Module::Drift || lastType == Module::Tape;
        role.setBounds(besideMenu ? 194 : 14, 34,
                       lastType == Module::Tape ? getWidth() - 388
                       : besideMenu             ? getWidth() - 208
                                                : 350,
                       22);
        one.setBounds(getWidth() - 184, 32, 88, 25);
        two.setBounds(getWidth() - 96, 32, 88, 25);
        // Eight identical cells; unused cells stay empty instead of enlarging the remaining controls.
        for (int i = 0; i < count; ++i)
            knobs[size_t(i)]->setBounds(14 + i * knobWidth, 62, knobWidth, knobHeight);
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (e.getMouseDownY() < 30 && e.getDistanceFromDragStart() > 6)
            if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor(this))
                c->startDragging("anks-slot-" + juce::String(slot), this);
    }
    bool isInterestedInDragSource(const SourceDetails& d) override {
        return d.description.toString().startsWith("anks-slot-");
    }
    void itemDropped(const SourceDetails& d) override {
        processor.swapRackSlots(d.description.toString().substring(10).getIntValue(), slot);
    }

private:
    ModularProcessor& processor;
    int slot = 0, identity = -1, lastType = -1, count = 0, bodyChoice = 1, lastFxA = -1, lastFxB = -1;
    bool rebinding = false, lastSync = false, lastInput = false, lastModern = false;
    int lastGrainMode = -1;
    juce::Label role;
    juce::ComboBox type, selection, fxB;
    juce::TextButton swapFx;
    juce::ToggleButton on, one, two;
    juce::TextButton details;
    std::unique_ptr<State::ComboBoxAttachment> typeAttachment, selectionAttachment;
    std::unique_ptr<State::ButtonAttachment> onAttachment, oneAttachment, twoAttachment;
    std::array<std::unique_ptr<ParamKnob>, 8> knobs;
    std::array<juce::String, 8> targetNames;
    juce::String prefix() const { return "m" + juce::String(identity + 1) + "_"; }
    void rebuild() {
        if (identity < 0 || rebinding)
            return;
        rebinding = true;
        int t = type.getSelectedId() - 1;
        bool changed = t != lastType;
        if (lastType == Module::Resonator && selection.getSelectedId() != 3)
            bodyChoice = juce::jlimit(1, 2, selection.getSelectedId());
        lastType = t;
        if (t == Module::EnvelopeFollower)
            targetNames = processor.modulationTargetLabels(identity);
        lastInput = processor.moduleHasInput(identity);
        lastModern = processor.state.getRawParameterValue(prefix() + "dsp_v2")->load() > .5f;
        lastGrainMode = int(processor.state.getRawParameterValue(prefix() + "grain_mode")->load());
        selectionAttachment.reset();
        oneAttachment.reset();
        twoAttachment.reset();
        role.setVisible(t >= Module::Fm && t != Module::FxRack);
        fxB.setVisible(t == Module::FxRack);
        swapFx.setVisible(t == Module::FxRack);
        role.setText(t == Module::Drift  ? "VIE : fait flotter la note et tous les modules"
                     : t == Module::Tape ? "COLORATION : bande, a placer en fin de chaine"
                     : t == Module::Kick ? "SOURCE : corps de kick a chaque note, la source se pose dessus"
                     : t >= Module::LowPassGate
                         ? (t == Module::EnvelopeFollower
                                ? "MODULATION : signal intact / cibles du module suivant"
                                : "TRAITEMENT LEGER / reglages avances dans ...")
                     : t >= Module::SurgeWaveshaper       ? "SURGE / ADAPTE — sound design experimental"
                     : processor.moduleHasInput(identity) ? "TRAITEMENT : signal amont -> modulation"
                                                          : "SOURCE : generation sans entree",
                     juce::dontSendNotification);
        selection.setVisible(t == Module::Resonator || t == Module::Filter || t == Module::Saturation ||
                             t == Module::Granular || t == Module::SemiModular || t == Module::LowPassGate ||
                             t == Module::EnvelopeFollower || t == Module::FxRack || t == Module::Drift ||
                             t == Module::Tape);
        one.setVisible(t == Module::Tape || t == Module::FxRack || t == Module::Resonator ||
                       t == Module::Filter || t == Module::SpectralFreeze || t == Module::SemiModular ||
                       (t == Module::Granular && lastGrainMode > 0));
        two.setVisible(t == Module::FxRack || t == Module::Resonator || t == Module::Filter ||
                       t == Module::SemiModular || (t == Module::Granular && lastGrainMode > 0));
        one.setButtonText(t == Module::Filter ? "Sync" : "Corps 1");
        two.setButtonText(t == Module::Filter ? "Triangle" : "Corps 2");
        if (changed)
            fillSelectionChoices(t);
        std::vector<std::pair<juce::String, juce::String>> fields;
        if (t == Module::Resonator) {
            rebuildResonatorControls(changed, fields);
        }
        if (t == Module::Filter) {
            rebuildFilterControls(fields);
        }
        if (t == Module::Saturation) {
            rebuildSaturationControls(fields);
        }
        if (t == Module::Granular) {
            rebuildGranularControls(fields);
        }
        if (t == Module::Delay)
            fields = {{"time", "Temps s"},         {"feedback", "Feedback"},
                      {"tone", "Couleur"},         {"input_hp", "Coupe-bas"},
                      {"delay_sat", "Saturation"}, {"delay_spread", "Ecart stereo"}};
        if (t == Module::Chorus)
            fields = {{"rate", "Vitesse"},
                      {"depth", "Profondeur"},
                      {"chorus_delay", "Delai moyen"},
                      {"chorus_width", "Largeur"},
                      {"chorus_balance", "Repartition"},
                      {"chorus_feedback", "Feedback"}};
        if (t == Module::FrequencyShifter)
            fields = {{"shift_hz", "Decalage Hz"}, {"fine_hz", "Accord fin"},
                      {"motion_rate", "Mouv. Hz"}, {"motion_depth", "Mouvement"},
                      {"color", "Couleur"},        {"shift_feedback", "Feedback"}};
        if (t == Module::SpectralFreeze) {
            rebuildSpectralFreezeControls(fields);
        }
        if (t == Module::RingMod)
            fields = {{"fx_frequency", "Porteuse Hz"}, {"fine_hz", "Accord fin"},
                      {"ring_shape", "Forme"},         {"ring_offset", "Ring / AM"},
                      {"motion_rate", "Mouv. Hz"},     {"motion_depth", "Mouvement"}};
        if (t == Module::BitCrusher)
            fields = {
                {"fx_bits", "Bits"},        {"fx_hold", "Reduction"},     {"crush_jitter", "Instabilite"},
                {"crush_dither", "Dither"}, {"crush_drive", "Entree dB"}, {"color", "Couleur"}};
        if (t == Module::Phaser)
            fields = {{"fx_frequency", "Centre Hz"},  {"rate", "LFO Hz"},
                      {"depth", "Profondeur"},        {"fx_feedback", "Feedback"},
                      {"phaser_spread", "Etalement"}, {"phaser_stereo", "Stereo"}};
        if (t == Module::Fm) {
            rebuildFmControls(fields);
        }
        if (t == Module::Wavetable)
            fields = {{"wt_position", "Table"}, {"gen_tune", "Accord"},    {"gen_index", "Courbe / entree"},
                      {"wt_rate", "Mouv. Hz"},  {"wt_depth", "Mouvement"}, {"wt_color", "Couleur"}};
        if (t == Module::SurgeWaveshaper)
            fields = {{"sg_shape", "Forme"},    {"sg_drive", "Drive fin"}, {"sg_bias", "Biais"},
                      {"sg_asym", "Asymetrie"}, {"sg_low", "Coupe-bas"},   {"sg_high", "Coupe-haut"}};
        if (t == Module::SurgeTreemonster)
            fields = {{"sg_threshold", "Seuil dB"}, {"sg_speed", "Suivi"},   {"sg_pitch", "Accord"},
                      {"sg_ring", "Sinus / Ring"},  {"sg_low", "Coupe-bas"}, {"sg_high", "Coupe-haut"}};
        if (t == Module::SurgeRotary)
            fields = {{"sg_rate", "Rotation Hz"}, {"sg_rotor", "Rotor"},     {"sg_doppler", "Doppler"},
                      {"sg_tremolo", "Tremolo"},  {"sg_drive", "Drive fin"}, {"sg_width", "Largeur"}};
        if (t == Module::SurgeCombulator)
            fields = {{"sg_frequency", "Fondamentale"}, {"sg_offset2", "Accord 2"},
                      {"sg_offset3", "Accord 3"},       {"sg_feedback", "Resonance"},
                      {"sg_noise", "Bruit suivi"},      {"sg_spread", "Stereo"}};
        if (t >= Module::LowPassGate && t < Module::FxRack) {
            rebuildLightModuleControls(t, fields);
        }
        if (t == Module::FxRack) {
            rebuildFxRackControls(fields);
        }
        if (t == Module::Drift) {
            rebuildDriftControls(fields);
        }
        if (t == Module::Tape) {
            rebuildTapeControls(fields);
        }
        if (t == Module::Kick) {
            rebuildKickControls(fields);
        }
        if (t == Module::LowPassGate) {
            selection.setComponentID(prefix() + "lg_mode");
            selectionAttachment =
                std::make_unique<State::ComboBoxAttachment>(processor.state, prefix() + "lg_mode", selection);
        }
        if (t == Module::EnvelopeFollower) {
            rebuildEnvelopeFollowerControls();
        }
        if (t == Module::Comb)
            fields = {{"fx_frequency", "Accord Hz"}, {"fine_hz", "Accord fin"},
                      {"fx_feedback", "Feedback"},   {"color", "Amortiss."},
                      {"motion_rate", "Mouv. Hz"},   {"motion_depth", "Mouvement"}};
        if (t == Module::SemiModular) {
            rebuildSemiModularControls(fields);
        }
        if (t != Module::Empty && t != Module::FxRack && t != Module::Drift) {
            fields.erase(std::remove_if(fields.begin(), fields.end(),
                                        [](const auto& f) { return f.first == "mix" || f.first == "level"; }),
                         fields.end());
            while (fields.size() < 6)
                fields.emplace_back(juce::String{}, juce::String{});
            fields.emplace_back("mix", t == Module::EnvelopeFollower ? "Dose globale" : "Mix");
            fields.emplace_back(t == Module::EnvelopeFollower ? "ef_offset" : "level",
                                t == Module::EnvelopeFollower ? "Decalage" : "Sortie dB");
        }
        count = int(fields.size());
        for (size_t i = 0; i < knobs.size(); ++i) {
            knobs[i]->setVisible(i < fields.size() && fields[i].first.isNotEmpty());
            if (i < fields.size() && fields[i].first.isNotEmpty()) {
                auto id = fields[i].first;
                juce::String other;
                if (t == Module::Resonator && selection.getSelectedId() == 3 && id.startsWith("b1_"))
                    other = prefix() + "b2_" + id.substring(3);
                knobs[i]->bind(prefix() + id, fields[i].second, other);
            }
        }
        rebinding = false;
        resized();
        repaint();
    }

    // Choices of the selection menu for a module type (called when the type changes).
    void fillSelectionChoices(int t) {
        selection.clear(juce::dontSendNotification);
        if (t == Module::Resonator)
            selection.addItemList(juce::StringArray{"Corps 1", "Corps 2", "1+2 lies"}, 1);
        if (t == Module::Filter)
            selection.addItemList(
                juce::StringArray{"Passe-bas", "Passe-haut", "Passe-bande", "Coupe-bande", "EQ 4 bandes"}, 1);
        if (t == Module::SemiModular)
            selection.addItemList(juce::StringArray{"VCF passe-bas", "VCF passe-haut"}, 1);
        if (t == Module::Granular)
            selection.addItemList(juce::StringArray{"Classique", "Live", "Nuage", "Sync"}, 1);
        if (t == Module::Saturation)
            selection.addItemList(juce::StringArray{"Douce", "Ecretage dur", "Wavefolding"}, 1);
        if (t == Module::LowPassGate)
            selection.addItemList(juce::StringArray{"Frappe", "Tenu"}, 1);
        if (t == Module::Drift)
            selection.addItemList(juce::StringArray{"Lent", "Cible", "Retour"}, 1);
        if (t == Module::Tape)
            selection.addItemList(juce::StringArray{"3,75 po/s", "7,5 po/s", "15 po/s", "30 po/s"}, 1);
    }

    void rebuildResonatorControls(bool& changed, std::vector<std::pair<juce::String, juce::String>>& fields) {
        if (changed)
            selection.setSelectedId(
                processor.state.getRawParameterValue(prefix() + "link")->load() > .5f ? 3 : bodyChoice,
                juce::dontSendNotification);
        int b = selection.getSelectedId() == 2 ? 2 : 1;
        juce::String bp = "b" + juce::String(b) + "_";
        fields = {{bp + "decay", "Resonance"},
                  {bp + "brightness", "Brillance"},
                  {bp + "position", "Position"},
                  {bp + "detune", "Accord"},
                  {bp + "level", "Niveau dB"},
                  {"balance", "Balance 1/2"},
                  {"mix", "Mix"}};
        one.setComponentID(prefix() + "b1_on");
        two.setComponentID(prefix() + "b2_on");
        oneAttachment = std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "b1_on", one);
        twoAttachment = std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "b2_on", two);
    }

    void rebuildFilterControls(std::vector<std::pair<juce::String, juce::String>>& fields) {
        lastSync = processor.state.getRawParameterValue(prefix() + "lfo_sync")->load() > .5f;
        one.setComponentID(prefix() + "lfo_sync");
        two.setComponentID(prefix() + "lfo_shape");
        oneAttachment =
            std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "lfo_sync", one);
        twoAttachment =
            std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "lfo_shape", two);
        selection.setComponentID(prefix() + "filter_mode");
        selectionAttachment =
            std::make_unique<State::ComboBoxAttachment>(processor.state, prefix() + "filter_mode", selection);
        one.setVisible(selection.getSelectedId() != 5);
        two.setVisible(selection.getSelectedId() != 5);
        if (selection.getSelectedId() == 5)
            fields = {{"eq1_gain", "Grave dB"}, {"eq2_gain", "Bas-med dB"}, {"eq3_gain", "Haut-med dB"},
                      {"eq4_gain", "Aigu dB"},  {"eq_shift", "Decalage"},   {"eq_width", "Largeur"}};
        else
            fields = {{"cutoff", "Frequence"},
                      {"q", "Resonance"},
                      {lastSync ? "lfo_beats" : "lfo_rate", lastSync ? "LFO temps" : "LFO Hz"},
                      {"lfo_depth", "LFO oct."},
                      {"filter_morph", "Morphologie"},
                      {"filter_follow", "Suivi entree"}};
    }

    void rebuildSaturationControls(std::vector<std::pair<juce::String, juce::String>>& fields) {
        selection.setComponentID(prefix() + "disto_mode");
        selectionAttachment =
            std::make_unique<State::ComboBoxAttachment>(processor.state, prefix() + "disto_mode", selection);
        fields = {{"drive", "Drive"},
                  {"disto_bias", "Biais"},
                  {"disto_asym", "Asymetrie"},
                  {"input_hp", "Coupe-bas"},
                  {"tone", "Tonalite"}};
    }

    void rebuildGranularControls(std::vector<std::pair<juce::String, juce::String>>& fields) {
        selection.setComponentID(prefix() + "grain_mode");
        selectionAttachment =
            std::make_unique<State::ComboBoxAttachment>(processor.state, prefix() + "grain_mode", selection);
        selection.setTooltip(
            "Classique : anciens sons. Live : flux regulier. Nuage : declenchements disperses. Sync : divisions du tempo.");
        one.setButtonText("Gel");
        two.setButtonText("Reverse");
        one.setComponentID(prefix() + "grain_freeze");
        two.setComponentID(prefix() + "grain_reverse");
        oneAttachment =
            std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "grain_freeze", one);
        twoAttachment =
            std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "grain_reverse", two);
        fields = {{"grain_size", "Grain s"},
                  {"density", "Densite"},
                  {"position", "Recul s"},
                  {"scatter", "Dispersion"},
                  {"pitch", "Hauteur"},
                  {lastGrainMode > 0 ? "grain_width" : "grain_softness",
                   lastGrainMode > 0 ? "Largeur" : "Douceur"}};
    }

    void rebuildSpectralFreezeControls(std::vector<std::pair<juce::String, juce::String>>& fields) {
        one.setButtonText("Maintenir");
        one.setComponentID(prefix() + "freeze_hold");
        oneAttachment =
            std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "freeze_hold", one);
        fields = {{"freeze_attack", "Fondu entree"},
                  {"freeze_release", "Fondu sortie"},
                  {"freeze_hp", "Coupe-bas"},
                  {"color", "Coupe-haut"}};
    }

    void rebuildFmControls(std::vector<std::pair<juce::String, juce::String>>& fields) {
        if (lastModern && lastInput)
            fields = {{"gen_index", "Intensite"},      {"fm_input_gain", "Entree dB"},
                      {"fm_input_tone", "Coupe-haut"}, {"gen_tune", "Accord"},
                      {"gen_decay", "Declin mod."},    {"gen_sustain", "Maintien mod."}};
        else
            fields = {{"gen_ratio", "Rapport"},     {"gen_index", "Intensite"},
                      {"gen_feedback", "Feedback"}, {"gen_tune", "Accord"},
                      {"gen_decay", "Declin mod."}, {"gen_sustain", "Maintien mod."}};
    }

    void rebuildLightModuleControls(int& t, std::vector<std::pair<juce::String, juce::String>>& fields) {
        auto model = anks::RackParameters{};
        model.type = t;
        auto targets = anks::mainTargets(model);
        for (int n = 0; n < 6; ++n)
            if (targets[size_t(n)].field)
                fields.emplace_back(targets[size_t(n)].field->id, targets[size_t(n)].field->label);
    }

    void rebuildFxRackControls(std::vector<std::pair<juce::String, juce::String>>& fields) {
        selection.setComponentID(prefix() + "aw_a_kind");
        fxB.setComponentID(prefix() + "aw_b_kind");
        one.setComponentID(prefix() + "aw_a_on");
        two.setComponentID(prefix() + "aw_b_on");
        lastFxA = int(processor.state.getRawParameterValue(prefix() + "aw_a_kind")->load());
        lastFxB = int(processor.state.getRawParameterValue(prefix() + "aw_b_kind")->load());
        swapFx.setButtonText(
            processor.state.getRawParameterValue(prefix() + "aw_reverse")->load() > .5f ? "B>A" : "A>B");
        selection.clear(juce::dontSendNotification);
        fxB.clear(juce::dontSendNotification);
        for (int i = 0; i < 9; ++i) {
            selection.addItem(anks::fxNames[size_t(i)], i + 1);
            fxB.addItem(anks::fxNames[size_t(i)], i + 1);
        }
        int a = int(processor.state.getRawParameterValue(prefix() + "aw_a_kind")->load()),
            b = int(processor.state.getRawParameterValue(prefix() + "aw_b_kind")->load());
        selection.setSelectedId(a + 1, juce::dontSendNotification);
        fxB.setSelectedId(b + 1, juce::dontSendNotification);
        one.setButtonText("A ON");
        two.setButtonText("B ON");
        oneAttachment = std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "aw_a_on", one);
        twoAttachment = std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "aw_b_on", two);
        for (int side = 0; side < 2; ++side) {
            int kind = side ? b : a;
            for (int n = 0; n < 4; ++n)
                fields.emplace_back(
                    n < anks::fxCounts[size_t(kind)] ? juce::String(anks::fxFields[size_t(side * 5 + n)].id)
                                                     : juce::String{},
                    n < anks::fxCounts[size_t(kind)]
                        ? juce::String(side ? "B / " : "A / ") + anks::fxLabels[size_t(kind)][size_t(n)]
                        : juce::String{});
        }
    }

    // DERIVE : caractere dans le menu, six potards, pas de Mix ni de Sortie (le module ne traite pas le son).
    void rebuildDriftControls(std::vector<std::pair<juce::String, juce::String>>& fields) {
        selection.setComponentID(prefix() + "dr_character");
        selectionAttachment = std::make_unique<State::ComboBoxAttachment>(
            processor.state, prefix() + "dr_character", selection);
        selection.setTooltip("Lent : facon temperature. Cible : glisse vers une hauteur au hasard. "
                             "Retour : hasard doux qui revient toujours au centre.");
        fields = {{"dr_amount", "Quantite"}, {"dr_speed", "Vitesse"}, {"dr_pitch", "Hauteur"},
                  {"dr_modules", "Modules"}, {"dr_start", "Depart"},  {"dr_spread", "Ecart voix"}};
    }

    // BANDE : vitesse de bande dans le menu, Grave intact sur le bouton.
    void rebuildTapeControls(std::vector<std::pair<juce::String, juce::String>>& fields) {
        selection.setComponentID(prefix() + "tp_speed");
        selectionAttachment =
            std::make_unique<State::ComboBoxAttachment>(processor.state, prefix() + "tp_speed", selection);
        selection.setTooltip("Plus la bande est lente, plus les aigus s'arrondissent.");
        one.setButtonText("Grave intact");
        one.setComponentID(prefix() + "tp_bass");
        oneAttachment = std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "tp_bass", one);
        fields = {{"tp_push", "Pousser"},    {"tp_warmth", "Chaleur"}, {"tp_wow", "Wow"},
                  {"tp_flutter", "Flutter"}, {"tp_hiss", "Souffle"},   {"tp_worn", "Abime"}};
    }

    // KICK : six potards ; Mix au maximum = corps seul, Sortie dB comme les autres modules.
    void rebuildKickControls(std::vector<std::pair<juce::String, juce::String>>& fields) {
        fields = {{"kk_tune", "Accord"},  {"kk_sweep", "Balayage"}, {"kk_time", "Temps"},
                  {"kk_curve", "Courbe"}, {"kk_decay", "Longueur"}, {"kk_click", "Clic"}};
    }

    void rebuildEnvelopeFollowerControls() {
        selection.clear(juce::dontSendNotification);
        selection.addItem("Aucune cible", 1);
        auto names = processor.modulationTargetLabels(identity);
        for (int i = 0; i < 8; ++i)
            selection.addItem(juce::String(i + 1) + " : " + names[size_t(i)], i + 2);
        selection.setComponentID(prefix() + "ef_target");
        selectionAttachment =
            std::make_unique<State::ComboBoxAttachment>(processor.state, prefix() + "ef_target", selection);
    }

    void rebuildSemiModularControls(std::vector<std::pair<juce::String, juce::String>>& fields) {
        selection.setComponentID(prefix() + "sm_highpass");
        selectionAttachment =
            std::make_unique<State::ComboBoxAttachment>(processor.state, prefix() + "sm_highpass", selection);
        one.setButtonText("VCA ouvert");
        two.setButtonText("Triangle");
        one.setComponentID(prefix() + "sm_drone");
        two.setComponentID(prefix() + "sm_lfo_shape");
        oneAttachment =
            std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "sm_drone", one);
        twoAttachment =
            std::make_unique<State::ButtonAttachment>(processor.state, prefix() + "sm_lfo_shape", two);
        fields = {{"sm_cutoff", "VCF Hz"},  {"sm_resonance", "Resonance"}, {"sm_drive", "Drive dB"},
                  {"sm_attack", "Attaque"}, {"sm_release", "Relachement"}, {"sm_patch1_amount", "Patch 1"}};
    }
    void timerCallback() override {
        if (lastType == Module::FxRack)
            swapFx.setButtonText(
                processor.state.getRawParameterValue(prefix() + "aw_reverse")->load() > .5f ? "B>A" : "A>B");
        if (lastType == Module::Fm || lastType == Module::Wavetable)
            role.setText(processor.moduleHasInput(identity) ? "TRAITEMENT : signal amont -> modulation"
                                                            : "SOURCE : generation sans entree",
                         juce::dontSendNotification);
        int actual = processor.moduleType(identity);
        if (type.getSelectedId() != actual + 1)
            type.setSelectedId(actual + 1, juce::dontSendNotification);
        int t = type.getSelectedId() - 1;
        if ((t == Module::FxRack &&
             (lastFxA != int(processor.state.getRawParameterValue(prefix() + "aw_a_kind")->load()) ||
              lastFxB != int(processor.state.getRawParameterValue(prefix() + "aw_b_kind")->load()))) ||
            (t == Module::EnvelopeFollower && targetNames != processor.modulationTargetLabels(identity)) ||
            t != lastType ||
            ((t == Module::Fm || t == Module::Wavetable) &&
             lastInput != processor.moduleHasInput(identity)) ||
            lastModern != (processor.state.getRawParameterValue(prefix() + "dsp_v2")->load() > .5f) ||
            (t == Module::Granular &&
             lastGrainMode != int(processor.state.getRawParameterValue(prefix() + "grain_mode")->load()))) {
            rebuild();
            return;
        }
        if (t == Module::Resonator) {
            bool linked = processor.state.getRawParameterValue(prefix() + "link")->load() > .5f;
            if (linked != (selection.getSelectedId() == 3)) {
                selection.setSelectedId(linked ? 3 : bodyChoice, juce::dontSendNotification);
                rebuild();
            }
        }
        if (t == Module::Filter &&
            (processor.state.getRawParameterValue(prefix() + "lfo_sync")->load() > .5f) != lastSync)
            rebuild();
    }
};
class VoiceBudgetStrip final : public juce::Component, private juce::Timer {
    using State = juce::AudioProcessorValueTreeState;

public:
    explicit VoiceBudgetStrip(ModularProcessor& p) : processor(p) {
        setComponentID("voice_budget_strip");
        addAndMakeVisible(label);
        label.setText("Polyphonie", juce::dontSendNotification);
        addAndMakeVisible(choice);
        for (int n = 1; n <= 16; ++n)
            choice.addItem(juce::String(n), n);
        choice.setComponentID("polyphony");
        choice.setTooltip(
            "8 voix par defaut. Les queues comptent dans le budget. Monter la limite augmente le cout CPU.");
        attachment = std::make_unique<State::ComboBoxAttachment>(p.state, "polyphony", choice);
        addAndMakeVisible(voices);
        addAndMakeVisible(midi);
        midi.setText("MIDI externe / Ableton", juce::dontSendNotification);
        startTimerHz(10);
        timerCallback();
    }
    void resized() override {
        label.setBounds(0, 4, 90, 25);
        choice.setBounds(96, 4, 80, 25);
        voices.setBounds(0, 36, 200, 25);
        midi.setBounds(200, 36, 190, 25);
    }

private:
    ModularProcessor& processor;
    juce::Label label, voices, midi;
    juce::ComboBox choice;
    std::unique_ptr<State::ComboBoxAttachment> attachment;
    void timerCallback() override {
        voices.setText("Voix actives : " + juce::String(processor.activeVoiceCount.load()) + " / " +
                           juce::String(choice.getSelectedId()),
                       juce::dontSendNotification);
    }
};
class FmSourcePanel final : public juce::Component {
    std::array<std::unique_ptr<ParamKnob>, 12> knobs;

public:
    FmSourcePanel(ModularProcessor& p) {
        const char* ids[] = {"fm_ratio",      "fm_index",     "fm_feedback",    "fm_velocity",
                             "fm_mod_attack", "fm_mod_decay", "fm_mod_sustain", "fm_mod_release",
                             "attack",        "fm_amp_decay", "fm_amp_sustain", "release"};
        const char* labels[] = {"Rapport",        "Intensite FM",  "Feedback",        "Velocite / FM",
                                "Mod. attaque",   "Mod. declin",   "Mod. maintien",   "Mod. relach.",
                                "Volume attaque", "Volume declin", "Volume maintien", "Volume relach."};
        for (size_t i = 0; i < knobs.size(); ++i) {
            knobs[i] = std::make_unique<ParamKnob>(p);
            knobs[i]->bind(ids[i], labels[i]);
            addAndMakeVisible(*knobs[i]);
        }
        setSize(312, 296);
    }
    void resized() override {
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i]->setBounds(7 + int(i % 4) * 76, 4 + int(i / 4) * 96, knobWidth, knobHeight);
    }
};
class OscDetailsPanel final : public juce::Component {
    ParamKnob tune, phase;

public:
    OscDetailsPanel(ModularProcessor& p) : tune(p), phase(p) {
        tune.bind("osc_tune", "Accord / st");
        phase.bind("osc_phase", "Phase / note");
        addAndMakeVisible(tune);
        addAndMakeVisible(phase);
        setSize(164, 104);
    }
    void resized() override {
        tune.setBounds(8, 8, knobWidth, knobHeight);
        phase.setBounds(86, 8, knobWidth, knobHeight);
    }
};
class ControlsHeader final : public juce::Component {
public:
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff44353a));
        g.drawRect(getLocalBounds());
        for (int x : {220, 1008, 1382, 1472})
            g.drawVerticalLine(x, 38.f, float(getHeight() - 12));
    }
};
class RackPage final : public juce::Component, private juce::Timer {
    using State = juce::AudioProcessorValueTreeState;

public:
    RackPage(ModularProcessor& p) : processor(p), budget(p), sequence(p), loopGain(p) {
        setComponentID("rack_page");
        for (int i = 0; i < 8; ++i) {
            slots[size_t(i)] = std::make_unique<RackSlot>(p, i);
            addAndMakeVisible(*slots[size_t(i)]);
        }
        addAndMakeVisible(budget);
        addAndMakeVisible(sequence);
        addAndMakeVisible(source);
        source.setFont(juce::Font{juce::FontOptions{11.f}});
        addAndMakeVisible(import);
        import.setButtonText("Importer WAV");
        import.onClick = [this] {
            choose(true, false);
        };
        addAndMakeVisible(category);
        category.addItemList(juce::StringArray{"Creation complete", "Chaine", "Module A", "Module B",
                                               "Module C", "Module D", "Module E", "Module F", "Module G",
                                               "Module H"},
                             1);
        category.setSelectedId(1);
        addAndMakeVisible(load);
        load.setButtonText("Charger preset");
        load.onClick = [this] {
            choose(false, false);
        };
        addAndMakeVisible(save);
        save.setButtonText("Sauver");
        save.onClick = [this] {
            choose(false, true);
        };
        addAndMakeVisible(sourceChoice);
        sourceChoice.setComponentID("source_choice");
        sourceChoice.addItem("WAV importe", 1);
        sourceChoice.addItem("Oscillateur a morphing", 2);
        sourceChoice.setTextWhenNothingSelected("Ancienne source : choisir une entree");
        sourceChoice.onChange = [this] {
            if (sourceRebinding)
                return;
            auto* parameter = processor.state.getParameter("source_mode");
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost(
                parameter->convertTo0to1(float(sourceChoice.getSelectedId() - 1)));
            parameter->endChangeGesture();
        };
        morph = std::make_unique<ParamKnob>(p);
        morph->bind("osc_morph", "Balayage");
        addAndMakeVisible(*morph);
        addAndMakeVisible(oscLabel);
        oscLabel.setFont(juce::Font{juce::FontOptions{13.f}});
        addAndMakeVisible(oscDetails);
        oscDetails.setButtonText("...");
        oscDetails.setTooltip("Accord et phase de depart de l'oscillateur");
        oscDetails.onClick = [this] {
            auto* editor = findParentComponentOfClass<juce::AudioProcessorEditor>();
            auto box = std::make_unique<OscDetailsPanel>(processor);
            auto anchor = editor ? editor->getLocalArea(&oscDetails, oscDetails.getLocalBounds())
                                 : oscDetails.getScreenBounds();
            juce::CallOutBox::launchAsynchronously(sameControlScale(std::move(box), oscDetails), anchor,
                                                   editor);
        };
        addAndMakeVisible(stereo);
        stereo.setButtonText("Stereo WAV");
        stereo.setComponentID("source_stereo");
        stereoAttachment = std::make_unique<State::ButtonAttachment>(p.state, "source_stereo", stereo);
        addAndMakeVisible(loop);
        loop.setButtonText("Boucle WAV");
        loop.setComponentID("loop");
        loopAttachment = std::make_unique<State::ButtonAttachment>(p.state, "loop", loop);

        const char* ids[] = {"input", "output", "attack", "release", "root"};
        const char* labels[] = {"Entree dB", "Sortie dB", "Attaque", "Relachement", "Racine"};
        for (size_t i = 0; i < globals.size(); ++i) {
            globals[i] = std::make_unique<ParamKnob>(p);
            addAndMakeVisible(*globals[i]);
            globals[i]->bind(ids[i], labels[i]);
        }
        loopGain.bind("loop_level", "Niveau boucles");
        header.setComponentID("main_controls_header");
        for (auto* c : std::array<juce::Component*, 14>{{&budget, &source, &import, &sourceChoice, &category,
                                                         &load, &save, &loop, &stereo, morph.get(), &oscLabel,
                                                         &oscDetails, &loopGain, globals[0].get()}})
            header.addAndMakeVisible(*c);
        for (size_t i = 1; i < globals.size(); ++i)
            header.addAndMakeVisible(*globals[i]);
        bounceButton.setComponentID("bounce_to_loop");
        bounceLength.setComponentID("bounce_measures");
        muteSynth.setComponentID("synth_mute");
        bounceStatus.setComponentID("bounce_status");
        for (auto* c :
             std::array<juce::Component*, 4>{{&bounceButton, &bounceLength, &muteSynth, &bounceStatus}})
            header.addAndMakeVisible(*c);
        bounceLength.addItemList(juce::StringArray{"1 mesure", "2 mesures", "4 mesures", "8 mesures"}, 1);
        bounceLength.setSelectedId(1);
        bounceLength.setTooltip(
            "Capture stereo du synthe seul. Depart prochaine mesure ; maximum 60 s / 32 Mo.");
        bounceButton.setTooltip(
            "Enregistrer la sortie des modules et macros dans la premiere piste vide. L'accompagnement est exclu. Cliquer a nouveau pour annuler.");
        bounceButton.onClick = [this] {
            if (processor.bounceBusy())
                processor.cancelBounce();
            else {
                int bars = 1 << (juce::jlimit(1, 4, bounceLength.getSelectedId()) - 1);
                auto error = processor.startBounce(bars);
                if (error.isNotEmpty())
                    juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Bounce", error);
            }
        };
        muteSynth.setButtonText("Couper synthe");
        muteSynth.setTooltip(
            "Laisse jouer les boucles et le sequenceur, libere le calcul des voix du synthe. Les nouvelles notes sont ignorees jusqu'a reactivation.");
        muteSynthAttachment = std::make_unique<State::ButtonAttachment>(p.state, "synth_mute", muteSynth);
        bounceStatus.setFont(juce::Font{juce::FontOptions{10.f}});
        startTimerHz(15);
        timerCallback();
    }
    juce::Component& headerComponent() { return header; }
    void layoutHeader() {
        import.setBounds(228, 12, 120, 25);
        sourceChoice.setBounds(356, 12, 210, 25);
        category.setBounds(584, 12, 170, 25);
        load.setBounds(762, 12, 155, 25);
        save.setBounds(925, 12, 82, 25);
        bounceButton.setBounds(584, 48, 174, 25);
        bounceLength.setBounds(766, 48, 100, 25);
        muteSynth.setBounds(874, 48, 126, 25);
        bounceStatus.setBounds(584, 78, 416, 18);
        loop.setBounds(228, 48, 128, 25);
        stereo.setBounds(368, 48, 144, 25);
        morph->setBounds(228, 40, knobWidth, knobHeight);
        oscLabel.setBounds(306, 50, 200, 25);
        oscDetails.setBounds(516, 48, 42, 25);
        source.setBounds(lastSourceMode == 1 ? 306 : 228, 98, lastSourceMode == 1 ? 700 : 760, 22);
        for (int i = 0; i < 5; ++i)
            globals[size_t(i)]->setBounds(1016 + i * knobWidth, 40, knobWidth, knobHeight);
        loopGain.setBounds(1390, 40, knobWidth, knobHeight);
        budget.setBounds(1480, 52, 392, 74);
    }
    void resized() override {
        for (int i = 0; i < 8; ++i)
            slots[size_t(i)]->setBounds(8 + (i % 2) * 596, (i / 2) * 168, 588, 160);
        sequence.setBounds(8, 676, 1184, 96);
        layoutHeader();
    }

private:
    ModularProcessor& processor;
    VoiceBudgetStrip budget;
    SimpleSequenceStrip sequence;
    ParamKnob loopGain;
    ControlsHeader header;
    std::array<std::unique_ptr<RackSlot>, 8> slots;
    std::array<std::unique_ptr<ParamKnob>, 5> globals;
    juce::Label source;
    juce::ComboBox category, sourceChoice, bounceLength;
    juce::TextButton bounceButton;
    juce::ToggleButton muteSynth;
    juce::Label bounceStatus;
    std::unique_ptr<State::ButtonAttachment> muteSynthAttachment;
    bool sourceRebinding = false;
    juce::TextButton import, load, save, oscDetails;
    juce::Label oscLabel;
    std::unique_ptr<ParamKnob> morph;
    int lastSourceMode = -99;
    juce::ToggleButton sample, loop, fm, stereo;
    std::unique_ptr<State::ButtonAttachment> sampleAttachment, loopAttachment, fmAttachment, stereoAttachment;
    std::unique_ptr<juce::FileChooser> chooser;
    int order = -1;
    void timerCallback() override {
        bounceButton.setButtonText(processor.bounceBusy() ? "Annuler bounce" : "Bounce -> piste vide");
        bounceLength.setEnabled(!processor.bounceBusy());
        bounceStatus.setText(processor.bounceMessage(), juce::dontSendNotification);
        bounceStatus.setTooltip(processor.bounceMessage());
        sourceRebinding = true;
        const int mode = int(processor.state.getRawParameterValue("source_mode")->load());
        sourceChoice.setSelectedId(mode >= 0 ? mode + 1 : 0, juce::dontSendNotification);
        morph->setVisible(mode == 1);
        oscLabel.setVisible(mode == 1);
        oscDetails.setVisible(mode == 1);
        loop.setVisible(mode != 1);
        stereo.setVisible(mode != 1);
        const double position = processor.state.getRawParameterValue("osc_morph")->load() * 3;
        const char* names[] = {"Sinus", "Triangle", "Dent de scie", "Carre"};
        const int frame = juce::jlimit(0, 2, int(position));
        oscLabel.setText(juce::String(names[frame]) + "  <->  " + names[frame + 1] + " / " +
                             juce::String((position - frame) * 100, 0) + " %",
                         juce::dontSendNotification);
        source.setText(
            mode == 1 ? "Oscillateur unique : balayage continu / hauteur commandee par les notes"
            : mode < 0
                ? "Ancien preset : source conservee en compatibilite. Choisir WAV ou oscillateur pour changer."
                : processor.sampleLabel(),
            juce::dontSendNotification);
        for (int i = 2; i < 5; ++i)
            globals[size_t(i)]->setEnabled(
                !(mode < 0 && processor.state.getRawParameterValue("tone_source")->load() > .5f));
        sourceRebinding = false;
        if (lastSourceMode != mode) {
            lastSourceMode = mode;
            resized();
        }
        int next = processor.rackOrderIndex();
        if (next != order) {
            order = next;
            auto ids = anks::rackOrders()[size_t(order)];
            for (size_t i = 0; i < 8; ++i)
                slots[i]->bind(ids[i]);
        }
    }

    void choose(bool audio, bool saving) {
        int kind = category.getSelectedId(), pos = juce::jlimit(0, 7, kind - 3);
        int identity = anks::rackOrders()[size_t(processor.rackOrderIndex())][size_t(pos)];
        juce::String ext = audio       ? "*.wav;*.aif;*.aiff"
                           : kind == 1 ? "*.anksres"
                           : kind == 2 ? "*.ankschain"
                                       : "*.anksmod";
        chooser = std::make_unique<juce::FileChooser>(audio    ? "Importer un son"
                                                      : saving ? "Sauver le preset"
                                                               : "Charger le preset",
                                                      juce::File{}, ext);
        juce::Component::SafePointer<RackPage> safe(this);
        int flags = (saving ? juce::FileBrowserComponent::saveMode : juce::FileBrowserComponent::openMode) |
                    juce::FileBrowserComponent::canSelectFiles;
        if (saving)
            flags |= juce::FileBrowserComponent::warnAboutOverwriting;
        chooser->launchAsync(flags, [safe, audio, saving, kind, identity](const juce::FileChooser& c) {
            if (!safe || c.getResult() == juce::File{})
                return;
            auto f = c.getResult();
            juce::String suffix = kind == 1 ? "anksres" : kind == 2 ? "ankschain" : "anksmod";
            if (saving && !f.hasFileExtension(suffix)) {
                juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Preset",
                                                       "Ajouter ." + suffix + " au nom du fichier.");
                return;
            }
            bool ok;
            if (audio)
                ok = safe->processor.loadSample(f).isEmpty();
            else if (kind == 1)
                ok = saving ? safe->processor.savePreset(f) : safe->processor.loadPreset(f);
            else
                ok = saving ? safe->processor.saveRecipe(f, kind >= 3, identity)
                            : safe->processor.loadRecipe(f, kind >= 3, identity);
            if (!ok)
                juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Fichier",
                                                       "Lecture ou ecriture impossible.");
        });
    }
};
class RackEditor final : public juce::AudioProcessorEditor,
                         public juce::DragAndDropContainer,
                         private juce::Timer {
public:
    RackEditor(ModularProcessor& p) : AudioProcessorEditor(p), processor(p), rack(p), loops(p), macros(p) {
        setResizable(true, true);
        setLookAndFeel(&theme);
        auto initial = modular_ui::initialEditorSize(displayWorkArea());
        setResizeLimits(juce::jmin(480, initial.x), juce::jmin(360, initial.y), 10000, 10000);
        addAndMakeVisible(canvas);
        canvas.setComponentID("rack_canvas");
        canvas.addAndMakeVisible(rack);
        canvas.addAndMakeVisible(rack.headerComponent());
        canvas.addAndMakeVisible(loops);
        canvas.addAndMakeVisible(macros);
        rack.headerComponent().addAndMakeVisible(performance);
        performance.setFont(juce::Font{juce::FontOptions{11.f}});
        performance.setTooltip(
            "Temps de calcul du bloc par rapport au temps disponible. Pic conserve depuis la preparation audio. Retards = blocs au-dessus du budget, pas un compteur de pertes du pilote.");
        rack.headerComponent().addAndMakeVisible(convert);
        convert.setButtonText("Migrer ce preset vers le rack");
        convert.setTooltip("Remplace les huit instances par les reglages du moteur classique.");
        convert.onClick = [this] {
            processor.convertLegacy();
        };
        setSize(initial.x, initial.y);
        timerCallback();
        startTimerHz(15);
    }
    ~RackEditor() override { setLookAndFeel(nullptr); }
    int getControlParameterIndex(juce::Component& c) override {
        for (auto* node = &c; node && node != this; node = node->getParentComponent())
            if (auto* p = processor.state.getParameter(node->getComponentID()))
                return p->getParameterIndex();
        return -1;
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff111114));
        juce::Graphics::ScopedSaveState state(g);
        g.addTransform(canvas.getTransform());
        // Static etched traces: no animation and no audio-thread work.
        for (int i = 0; i < 16; ++i) {
            float x = float(260 + i * 47), y = float(8 + (i % 4) * 8);
            juce::Path trace;
            trace.startNewSubPath(x, 0);
            trace.lineTo(x, y);
            trace.lineTo(x + 12, y + 12);
            trace.lineTo(x + 47, y + 12);
            g.setColour(juce::Colour(0xffe33d49).withAlpha(.07f));
            g.strokePath(trace, juce::PathStrokeType(.7f));
            g.drawEllipse(x + 45, y + 10, 4, 4, .7f);
        }
        juce::Path mark;
        mark.startNewSubPath(14, 38);
        mark.lineTo(29, 6);
        mark.lineTo(36, 6);
        mark.lineTo(23, 38);
        mark.closeSubPath();
        mark.startNewSubPath(32, 38);
        mark.lineTo(44, 12);
        mark.lineTo(58, 38);
        mark.lineTo(49, 38);
        mark.lineTo(44, 27);
        mark.lineTo(40, 38);
        mark.closeSubPath();
        g.setColour(juce::Colour(0xffe33d49));
        mark.applyTransform(juce::AffineTransform::translation(14, 18));
        g.fillPath(mark);
        g.setColour(juce::Colour(0xffded6c7));
        g.setFont(juce::Font{juce::FontOptions{25.f, juce::Font::bold}});
        g.drawText("MODULAR", 84, 20, 150, 30, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xffa59992));
        g.setFont(8);
        g.drawText("ANKS  /  1.12.3", 86, 50, 142, 14, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xffd7b75d));
        g.setFont(12);
        g.drawText(meter > 1e-5 ? juce::String(20 * std::log10(meter), 1) + " dBFS" : "silence", 1780, 20,
                   112, 28, juce::Justification::centredRight);
        g.setColour(juce::Colour(0xff433137));
    }
    void resized() override {
        constexpr int designWidth = 1920, designHeight = 968;
        canvas.setBounds(0, 0, designWidth, designHeight);
        rack.setBounds(360, 172, 1200, 772);
        rack.headerComponent().setBounds(12, 12, 1896, 148);
        rack.layoutHeader();
        loops.setBounds(12, 172, 344, 772);
        macros.setBounds(1564, 172, 344, 772);
        performance.setBounds(1188, 10, 540, 28);
        convert.setBounds(1188, 10, 360, 25);
        float availableHeight = float(juce::jmax(1, getHeight()));
        float scale =
            std::min({1.f, float(juce::jmax(1, getWidth())) / designWidth, availableHeight / designHeight});
        float x = (getWidth() - designWidth * scale) * .5f,
              y = (availableHeight - designHeight * scale) * .5f;
        canvas.setTransform(juce::AffineTransform::scale(scale).translated(x, y));
        repaint();
    }

private:
    KnobLook theme;
    ModularProcessor& processor;
    juce::Component canvas;
    RackPage rack;
    LoopsPanel loops;
    MacrosPanel macros;
    juce::TextButton convert;
    juce::Label performance;
    float meter = 0;
    juce::Component::SafePointer<juce::DocumentWindow> configuredFrame;
    juce::Rectangle<int> lastWorkArea;
    static juce::Rectangle<int> displayWorkArea() {
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            return d->userArea;
        return {0, 0, 1280, 800};
    }
    void fitStandalone() {
        if (processor.wrapperType != juce::AudioProcessor::wrapperType_Standalone)
            return;
        auto* window = findParentComponentOfClass<juce::DocumentWindow>();
        if (!window)
            return;
        if (configuredFrame.getComponent() != window) {
            configuredFrame = window;
            modular_ui::enableWindowControls(*window);
        }
        auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(window->getScreenBounds());
        auto area = d ? d->userArea : displayWorkArea();
        if (area != lastWorkArea) {
            lastWorkArea = area;
            auto initial = modular_ui::initialEditorSize(area);
            setResizeLimits(juce::jmin(480, initial.x), juce::jmin(360, initial.y), 10000, 10000);
        }
        if (!window->isFullScreen() && !window->isMinimised() &&
            !juce::ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown()) {
            auto fitted = modular_ui::fittedWindow(window->getBounds(), area);
            if (fitted != window->getBounds())
                window->setBoundsConstrained(fitted);
        }
    }
    void timerCallback() override {
        fitStandalone();
        bool active = processor.state.getRawParameterValue("rack_on")->load() > .5f;
        convert.setVisible(!active);
        performance.setVisible(active);
        performance.setText("Audio " + juce::String(processor.audioLoad.load() * 100, 0) + " % | pic " +
                                juce::String(processor.audioLoadPeak.load() * 100, 0) + " % | retards " +
                                juce::String(juce::int64(processor.lateCallbacks.load())),
                            juce::dontSendNotification);
        meter = std::max(processor.meterPeak.exchange(0), meter * .85f);
        repaint(getLocalArea(&canvas, juce::Rectangle<int>(12, 12, 1896, 40)));
    }
};
