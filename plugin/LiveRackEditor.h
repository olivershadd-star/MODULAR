#pragma once
#include "RackEditor.h"
#include "ArrangerPanel.h"
// One editor at a time; changing the view never prepares, resets or clones audio voices.
class LiveRackEditor final : public juce::AudioProcessorEditor, private juce::Timer {
    KnobLook theme;
    ModularProcessor& processor;
    std::shared_ptr<ModularProcessor> heldB;
    std::unique_ptr<RackEditor> view;
    std::unique_ptr<ArrangerPanel> arranger;
    bool showingArrangement = false;
    juce::TextButton a{"Live A"}, b{"Live B"}, freeze{"Figer le rack"}, variant{"Variantes"};
    juce::ToggleButton enabled{"B actif"};
    juce::ComboBox bars;
    juce::Slider level, pan;
    juce::Label status;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> levelA, panA;
    bool showingB = false;
    juce::String actionError;
public:
    explicit LiveRackEditor(ModularProcessor& p) : AudioProcessorEditor(p), processor(p) {
        setLookAndFeel(&theme);
        setResizable(true, true);
        setResizeLimits(480, 360, 10000, 10000);
        for (auto* c : std::array<juce::Component*, 9>{
                 &a, &b, &freeze, &enabled, &bars, &level, &pan, &status, &variant})
            addAndMakeVisible(*c);
        a.setComponentID("live_select_a");
        b.setComponentID("live_select_b");
        enabled.setComponentID("live_b_enabled");
        a.onClick = [this] { showArrangement(false); select(false); };
        b.onClick = [this] { showArrangement(false); select(true); };
        enabled.onClick = [this] {
            actionError.clear();
            processor.enableLiveB(enabled.getToggleState());
        };
        variant.setComponentID("variant_select");
        variant.setTooltip("Variantes independantes : copie et rappel a l'arret, console partagee.");
        variant.onClick = [this] { chooseVariant(); };
        configureControls();
        select(processor.liveEditorFocus.load() == 1);
        auto initial = modular_ui::initialEditorSize({0, 0, 1280, 800}, modular_ui::savedZoom());
        if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            initial = modular_ui::initialEditorSize(display->userArea, modular_ui::savedZoom());
        setSize(initial.x, initial.y);
        timerCallback();
        startTimerHz(10);
    }
    ~LiveRackEditor() override { setLookAndFeel(nullptr); }
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff111114)); }
    void resized() override {
        const float scale = std::min(1.f, getWidth() / 1050.f);
        const auto bounds = [&](int x, int width) {
            return juce::Rectangle<int>(int(x * scale), 3, int(width * scale), 24);
        };
        a.setBounds(bounds(8, 72));
        b.setBounds(bounds(84, 72));
        enabled.setBounds(bounds(162, 82));
        bars.setBounds(bounds(250, 96));
        freeze.setBounds(bounds(352, 120));
        level.setBounds(bounds(480, 118));
        pan.setBounds(bounds(604, 118));
        status.setBounds(bounds(730, 176));
        variant.setBounds(bounds(912, 128));
        if (view)
            view->setBounds(0, 32, getWidth(), std::max(1, getHeight() - 32));
        if (arranger)
            arranger->setBounds(0, 32, getWidth(), std::max(1, getHeight() - 32));
    }
    void showArrangement(bool visible = true) {
        showingArrangement = visible;
        if (visible && !arranger) {
            arranger = std::make_unique<ArrangerPanel>(processor);
            arranger->onBack = [this] { showArrangement(false); };
            arranger->onOpen = [this] {
                select(processor.liveEditorFocus.load() == 1);
                showArrangement(false);
            };
            addAndMakeVisible(*arranger);
        }
        if (view)
            view->setVisible(!visible);
        if (arranger) {
            arranger->setVisible(visible);
            if (visible)
                arranger->toFront(false);
        }
        resized();
    }
    int getControlParameterIndex(juce::Component& control) override {
        for (auto* c = &control; c && c != this; c = c->getParentComponent()) {
            auto id = c->getComponentID();
            if (showingB && view && view->isParentOf(c))
                id = modular_live::hostId(id);
            if (auto* p = processor.state.getParameter(id))
                return p->getParameterIndex();
        }
        return -1;
    }
private:
    void renameCurrentVariant() {
        juce::AlertWindow dialog("Nom de la variante", "40 caracteres maximum",
                                juce::MessageBoxIconType::NoIcon);
        dialog.addTextEditor("name", processor.variantName(processor.currentVariant()));
        dialog.addButton("Renommer", 1, juce::KeyPress(juce::KeyPress::returnKey));
        dialog.addButton("Annuler", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        if (dialog.runModalLoop() == 1)
            processor.renameVariant(dialog.getTextEditorContents("name"));
    }
    void addVariantTrackMenu(juce::PopupMenu& menu) {
        juce::PopupMenu variantsMenu;
        for (int i = 0; i < modular_variants::count; ++i) {
            juce::PopupMenu tracks;
            const auto source = processor.variantTracks(i);
            for (const auto& [lane, name] : source)
                tracks.addItem(1000 + i * 16 + lane, "Piste " + juce::String(lane + 1) + " / " + name);
            if (!source.empty())
                variantsMenu.addSubMenu(juce::String(i + 1) + " / " + processor.variantName(i), tracks);
        }
        menu.addSubMenu("Copier une piste depuis", variantsMenu, variantsMenu.getNumItems() > 0);
    }
    void copyVariantTrack(int chosen) {
        const int from = (chosen - 1000) / 16;
        const int lane = (chosen - 1000) % 16;
        if (processor.loopHasAudio(lane)) {
            const auto message = "Remplacer la piste " + juce::String(lane + 1)
                + " de la variante courante par celle de " + processor.variantName(from)
                + " ? Son audio, sa construction et sa sequence seront remplaces. "
                  "La console et les autres pistes seront conservees.";
            if (!juce::AlertWindow::showOkCancelBox(juce::AlertWindow::QuestionIcon,
                    "Copier une piste", message, "Remplacer", "Annuler"))
                return;
        }
        actionError = processor.copyVariantTrack(from, lane);
        if (actionError.isEmpty())
            actionError = "Piste " + juce::String(lane + 1) + " copiee depuis " + processor.variantName(from);
    }
    void chooseVariant() {
        juce::PopupMenu menu;
        for (int i = 0; i < modular_variants::count; ++i)
            if (processor.hasVariant(i))
                menu.addItem(i + 1, juce::String(i + 1) + " / " + processor.variantName(i),
                             true, processor.currentVariant() == i);
        menu.addSeparator();
        menu.addItem(100, "Creer une variation independante");
        menu.addItem(101, "Renommer la variante courante");
        addVariantTrackMenu(menu);
        menu.addItem(200, "Arrangeur / montage des blocs");
        const int chosen = menu.show();
        if (chosen >= 1000)
            copyVariantTrack(chosen);
        else if (chosen == 200)
            showArrangement();
        else if (chosen == 101)
            renameCurrentVariant();
        else if (chosen != 0) {
            actionError = chosen == 100 ? processor.duplicateVariant() : processor.selectVariant(chosen - 1);
            if (actionError.isEmpty())
                select(processor.liveEditorFocus.load() == 1);
        }
        timerCallback();
    }
    void configureControls() {
        for (int n : {1, 2, 4, 8})
            bars.addItem(juce::String(n) + " mesures", n);
        bars.setSelectedId(1);
        freeze.setComponentID("live_freeze");
        freeze.onClick = [this] {
            actionError = processor.freezeLiveRack(showingB ? 1 : 0, bars.getSelectedId());
            status.setText(actionError.isEmpty() ? "Capture armee" : actionError,
                           juce::dontSendNotification);
        };
        level.setComponentID("live_b_level_db");
        pan.setComponentID("live_b_pan");
        for (auto* s : {&level, &pan}) {
            s->setSliderStyle(juce::Slider::LinearHorizontal);
            s->setTextBoxStyle(juce::Slider::TextBoxRight, false, 46, 22);
        }
        level.setTooltip("Niveau du rack Live B (dB)");
        pan.setTooltip("Panoramique du rack Live B");
        levelA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.state, "live_b_level_db", level);
        panA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.state, "live_b_pan", pan);
        status.setFont(juce::Font{juce::FontOptions{11.f}});
    }
    void select(bool next) {
        actionError.clear();
        view.reset();
        heldB.reset();
        showingB = next;
        if (next)
            heldB = processor.liveRackHandle();
        view = std::make_unique<RackEditor>(next ? *heldB : processor);
        view->setResizable(false, false);
        addAndMakeVisible(*view);
        view->setVisible(!showingArrangement);
        if (showingArrangement && arranger)
            arranger->toFront(false);
        processor.liveEditorFocus.store(next ? 1 : 0);
        a.setToggleState(!next, juce::dontSendNotification);
        b.setToggleState(next, juce::dontSendNotification);
        resized();
    }
    void timerCallback() override {
        variant.setButtonText("Var. " + juce::String(processor.currentVariant() + 1) + " / 16");
        enabled.setToggleState(processor.liveBEnabled(), juce::dontSendNotification);
        const bool requestedB = processor.liveEditorFocus.load() == 1;
        if (requestedB != showingB)
            select(requestedB);
        else if (showingB && heldB != processor.liveRackHandle())
            select(true);
        const int voicesB = processor.liveBVoiceCount();
        const auto voices = "Voix A : " + juce::String(processor.activeVoiceCount.load())
                            + " / B : " + juce::String(voicesB);
        const auto message = actionError.isNotEmpty() ? actionError
                             : processor.bounceBusy() ? processor.bounceMessage() : voices;
        status.setText(message, juce::dontSendNotification);
        status.setTooltip(message);
    }
};
