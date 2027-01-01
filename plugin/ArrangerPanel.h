#pragma once
#include "PluginProcessor.h"
class ArrangerPanel final : public juce::Component, private juce::ListBoxModel,
                            public juce::DragAndDropContainer, public juce::DragAndDropTarget,
                            private juce::Timer {
    ModularProcessor& processor;
    modular_arranger::Document shown;
    juce::ListBox list{"Blocs", this};
    juce::ComboBox variant, pattern, colour;
    juce::StringArray variantNames;
    juce::TextEditor name;
    juce::Slider steps, repeats;
    juce::Label heading, help, message, sourceLabel, nameLabel, stepsLabel, repeatLabel;
    juce::TextButton add{"Ajouter"}, apply{"Appliquer au bloc"}, reuse{"Reutiliser"};
    juce::TextButton detach{"Creer variation"}, remove{"Supprimer"}, up{"Monter"}, down{"Descendre"};
    juce::TextButton undo{"Annuler"}, redo{"Refaire"}, importSong{"Copier le Song"};
    juce::TextButton open{"Ouvrir la variante"}, back{"Rack"};
    juce::TextButton prepare{"Preparer l'ecoute"}, cancel{"Annuler calcul"}, play{"Lire tout"};
    juce::TextButton playBlock{"Depuis le bloc"}, stop{"Stop"};
    juce::ToggleButton loop{"Boucler"};
    juce::Label transport;
    int playingBlock = -1;
    static juce::Colour blockColour(int index) {
        constexpr juce::uint32 colours[] = {0xffb53845, 0xffc29d40, 0xffa3645b, 0xff7c6452,
                                           0xff567a70, 0xff8a677b, 0xff747778, 0xffb47f46};
        return juce::Colour(colours[juce::jlimit(0, 7, index)]);
    }
    void report(const juce::String& error) {
        message.setText(error.isEmpty() ? "Montage mis a jour" : error, juce::dontSendNotification);
        message.setTooltip(message.getText());
        refresh(true);
    }
    void setupChoices() {
        variant.setComponentID("arranger_variant");
        pattern.setComponentID("arranger_pattern");
        name.setComponentID("arranger_name");
        name.setInputRestrictions(40);
        for (int i = 0; i < 16; ++i)
            pattern.addItem("Pattern " + juce::String::charToString(char('A' + i)), i + 1);
        pattern.setSelectedId(1);
        colour.addItemList({"Rouge", "Or", "Cuivre", "Terre", "Vert", "Prune", "Gris", "Ambre"}, 1);
        for (auto* slider : {&steps, &repeats}) {
            slider->setSliderStyle(juce::Slider::IncDecButtons);
            slider->setTextBoxStyle(juce::Slider::TextBoxLeft, false, 70, 26);
        }
        steps.setRange(1, 1024, 1);
        steps.setValue(16);
        steps.setComponentID("arranger_steps");
        steps.setTooltip("Un pas = 1/16 de mesure ; 80 pas = 5 mesures.");
        repeats.setRange(1, 64, 1);
        repeats.setValue(1);
        repeats.setComponentID("arranger_repeats");
    }
    void setupLabels() {
        heading.setText("ARRANGEUR / MONTAGE DES BLOCS", juce::dontSendNotification);
        heading.setFont(juce::Font{juce::FontOptions{20.f}});
        help.setText("Ecoute preparee : sources et mix des pistes figes, master en direct. "
                     "Apres un reglage sonore ou un changement de tempo, preparer a nouveau.",
                     juce::dontSendNotification);
        sourceLabel.setText("SOURCE / VARIANTE ET PATTERN", juce::dontSendNotification);
        nameLabel.setText("NOM DU BLOC", juce::dontSendNotification);
        stepsLabel.setText("LONGUEUR EN PAS", juce::dontSendNotification);
        repeatLabel.setText("REPETITIONS", juce::dontSendNotification);
    }
    void applyEdit() {
        const auto current = processor.arrangerDocument();
        if (!current.contains(current.selected))
            return;
        auto block = current.blocks[size_t(current.selected)];
        block.variant = variant.getSelectedId() - 1;
        block.pattern = pattern.getSelectedId() - 1;
        block.name = name.getText();
        block.steps = int(steps.getValue());
        block.repeats = int(repeats.getValue());
        block.colour = colour.getSelectedId() - 1;
        report(processor.editArrangerBlock(current.selected, std::move(block)));
    }
    void copySong() {
        const juce::Component::SafePointer<ArrangerPanel> safe(this);
        if (!shown.blocks.empty()
            && !juce::AlertWindow::showOkCancelBox(juce::AlertWindow::QuestionIcon, "Copier le Song",
                "Remplacer ce montage par une copie du Song ? Le Song original reste intact. "
                "Cette action peut etre annulee.", "Copier", "Annuler"))
            return;
        if (safe)
            report(processor.importArrangerSong(variant.getSelectedId() - 1));
    }
    void setupActions() {
        setupTransport();
        add.setComponentID("arranger_add");
        apply.setComponentID("arranger_apply");
        back.setComponentID("arranger_back");
        add.onClick = [this] {
            report(processor.addArrangerBlock(variant.getSelectedId() - 1, pattern.getSelectedId() - 1));
        };
        apply.onClick = [this] { applyEdit(); };
        reuse.onClick = [this] { report(processor.duplicateArrangerBlock(shown.selected)); };
        detach.onClick = [this] { report(processor.detachArrangerBlock(shown.selected)); };
        remove.onClick = [this] { report(processor.removeArrangerBlock(shown.selected)); };
        up.onClick = [this] { report(processor.moveArrangerBlock(shown.selected, shown.selected - 1)); };
        down.onClick = [this] { report(processor.moveArrangerBlock(shown.selected, shown.selected + 1)); };
        undo.onClick = [this] { processor.undoArranger(); refresh(true); };
        redo.onClick = [this] { processor.redoArranger(); refresh(true); };
        importSong.onClick = [this] { copySong(); };
        open.onClick = [this] {
            const auto error = processor.openArrangerBlock(shown.selected);
            report(error);
            if (error.isEmpty() && onOpen)
                onOpen();
        };
        back.onClick = [this] {
            if (onBack)
                onBack();
        };
    }
    void setupTransport() {
        prepare.setComponentID("arranger_prepare");
        play.setComponentID("arranger_play");
        stop.setComponentID("arranger_stop");
        prepare.onClick = [this] { report(processor.prepareArranger()); };
        cancel.onClick = [this] { processor.cancelArrangerPreparation(); updateTransport(); };
        play.onClick = [this] { report(processor.playArranger(-1, loop.getToggleState())); };
        playBlock.onClick = [this] {
            report(processor.playArranger(shown.selected, loop.getToggleState()));
        };
        stop.onClick = [this] { processor.stopArranger(); };
        prepare.setTooltip("Calcule le montage hors du traitement audio. Maximum : 10 min / 256 Mio.");
        loop.setTooltip("Lire tout : boucle du montage. Depuis le bloc : boucle de ce bloc seul.");
    }
    void updateTransport() {
        processor.serviceArrangerPreparation();
        const auto s = processor.arrangerStatus();
        prepare.setEnabled(!s.preparing && !s.playing && !shown.blocks.empty());
        cancel.setEnabled(s.preparing);
        play.setEnabled(s.ready && !s.preparing && !s.playing);
        playBlock.setEnabled(s.ready && !s.preparing && !s.playing && shown.contains(shown.selected));
        stop.setEnabled(s.playing);
        auto text = s.preparing ? "Calcul " + juce::String(int(s.progress * 100)) + " %"
            : !s.ready ? "A preparer" : juce::String(s.seconds, 1) + " / "
                + juce::String(s.duration, 1) + " s / " + juce::String(s.bpm, 1) + " BPM / fige";
        if (s.error.isNotEmpty())
            text = s.error;
        transport.setText(text, juce::dontSendNotification);
        transport.setTooltip(text);
        const int next = s.playing ? s.block : -1;
        if (next != playingBlock) {
            playingBlock = next;
            list.repaint();
        }
    }
    void fillVariants() {
        juce::StringArray names;
        for (int i = 0; i < 16; ++i)
            names.add(processor.hasVariant(i) ? processor.variantName(i) : juce::String{});
        if (names == variantNames)
            return;
        variantNames = names;
        const int chosen = variant.getSelectedId();
        variant.clear(juce::dontSendNotification);
        for (int i = 0; i < 16; ++i)
            if (processor.hasVariant(i))
                variant.addItem(juce::String(i + 1) + " / " + processor.variantName(i), i + 1);
        variant.setSelectedId(processor.hasVariant(chosen - 1) ? chosen : processor.currentVariant() + 1,
                              juce::dontSendNotification);
    }
    void refresh(bool force = false) {
        const auto current = processor.arrangerDocument();
        fillVariants();
        if (!force && current == shown)
            return;
        shown = current;
        list.updateContent();
        list.selectRow(shown.selected, true, true);
        list.repaint();
        const bool selected = shown.contains(shown.selected);
        for (auto* button : {&apply, &reuse, &detach, &remove, &up, &down, &open})
            button->setEnabled(selected);
        if (selected) {
            const auto& block = shown.blocks[size_t(shown.selected)];
            variant.setSelectedId(block.variant + 1, juce::dontSendNotification);
            pattern.setSelectedId(block.pattern + 1, juce::dontSendNotification);
            name.setText(block.name, false);
            steps.setValue(block.steps, juce::dontSendNotification);
            repeats.setValue(block.repeats, juce::dontSendNotification);
            colour.setSelectedId(block.colour + 1, juce::dontSendNotification);
        }
        repaint();
    }
    int getNumRows() override { return int(shown.blocks.size()); }
    void selectedRowsChanged(int row) override {
        if (shown.contains(row) && shown.selected != row) {
            processor.selectArrangerBlock(row);
            refresh(true);
        }
    }
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected) override {
        if (!shown.contains(row))
            return;
        const auto& block = shown.blocks[size_t(row)];
        g.fillAll(juce::Colour(selected ? 0xff302126 : 0xff18171b));
        g.setColour(blockColour(block.colour));
        g.fillRect(0, 3, 5, height - 6);
        if (row == playingBlock) {
            g.setColour(juce::Colour(0xffd0ac57));
            g.drawRect(1, 1, width - 2, height - 2);
        }
        g.setColour(juce::Colour(0xffded6c7));
        g.setFont(14.f);
        const auto start = "M " + juce::String(1. + shown.startStep(row) / 16., 2);
        if (width < 700) {
            g.drawText(start, 14, 0, 96, height / 2, juce::Justification::centredLeft);
            g.drawText(block.name, 114, 0, width - 128, height / 2, juce::Justification::centredLeft);
            const auto details = "Var. " + juce::String(block.variant + 1) + " / "
                + juce::String::charToString(char('A' + block.pattern)) + " / "
                + juce::String(block.steps / 16., 2) + " mesures x " + juce::String(block.repeats);
            g.drawText(details, 14, height / 2, width - 28, height / 2, juce::Justification::centredLeft);
            return;
        }
        g.drawText(start, 14, 0, 110, height, juce::Justification::centredLeft);
        g.drawText(block.name, 130, 0, std::max(80, width - 530), height,
                   juce::Justification::centredLeft);
        const auto source = "Var. " + juce::String(block.variant + 1) + " / "
            + juce::String::charToString(char('A' + block.pattern));
        g.drawText(source, width - 380, 0, 140, height, juce::Justification::centredLeft);
        const auto length = juce::String(block.steps / 16., 2) + " mesures x " + juce::String(block.repeats);
        g.drawText(length, width - 230, 0, 215, height, juce::Justification::centredRight);
    }
    juce::var getDragSourceDescription(const juce::SparseSet<int>& rows) override {
        const int row = rows.isEmpty() ? -1 : rows[0];
        return shown.contains(row) ? "MODULAR_BLOCK:" + shown.blocks[size_t(row)].uid : juce::String{};
    }
    void timerCallback() override {
        if (isShowing()) {
            refresh();
            updateTransport();
        }
    }
public:
    std::function<void()> onBack, onOpen;
    explicit ArrangerPanel(ModularProcessor& p) : processor(p) {
        setComponentID("arranger_page");
        for (auto* c : std::vector<juce::Component*>{&list, &variant, &pattern, &colour, &name,
                 &steps, &repeats, &heading, &help, &message, &sourceLabel, &nameLabel, &stepsLabel,
                 &repeatLabel, &add, &apply, &reuse, &detach, &remove, &up, &down, &undo, &redo,
                 &importSong, &open, &back, &prepare, &cancel, &play, &playBlock, &stop, &loop,
                 &transport})
            addAndMakeVisible(*c);
        list.setRowHeight(46);
        list.setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff141316));
        setupChoices();
        setupLabels();
        setupActions();
        refresh(true);
        updateTransport();
        startTimerHz(5);
    }
    bool isInterestedInDragSource(const SourceDetails& source) override {
        return source.description.toString().startsWith("MODULAR_BLOCK:");
    }
    void itemDropped(const SourceDetails& source) override {
        if (!list.getBounds().contains(source.localPosition))
            return;
        const auto uid = source.description.toString().fromFirstOccurrenceOf(":", false, false);
        const auto current = processor.arrangerDocument();
        for (int i = 0; i < int(current.blocks.size()); ++i)
            if (current.blocks[size_t(i)].uid == uid) {
                const auto point = list.getLocalPoint(this, source.localPosition);
                int to = list.getRowContainingPosition(point.x, point.y);
                if (to < 0)
                    to = int(current.blocks.size()) - 1;
                report(processor.moveArrangerBlock(i, to));
                return;
            }
    }
    void resized() override {
        const float sx = getWidth() / 1200.f, sy = getHeight() / 760.f;
        const auto place = [&](juce::Component& c, int x, int y, int w, int h) {
            c.setBounds(int(x * sx), int(y * sy), int(w * sx), int(h * sy));
        };
        place(heading, 22, 16, 750, 32);
        place(back, 1080, 18, 98, 30);
        place(help, 22, 50, 1156, 32);
        place(sourceLabel, 22, 102, 280, 24);
        place(variant, 22, 130, 300, 30);
        place(pattern, 334, 130, 160, 30);
        place(add, 506, 130, 104, 30);
        place(importSong, 622, 130, 160, 30);
        place(undo, 950, 130, 106, 30);
        place(redo, 1068, 130, 110, 30);
        place(nameLabel, 22, 180, 300, 24);
        place(stepsLabel, 334, 180, 170, 24);
        place(repeatLabel, 506, 180, 150, 24);
        place(name, 22, 208, 300, 30);
        place(steps, 334, 208, 160, 30);
        place(repeats, 506, 208, 140, 30);
        place(colour, 658, 208, 148, 30);
        place(apply, 818, 208, 170, 30);
        place(open, 1000, 208, 178, 30);
        place(up, 22, 260, 100, 30);
        place(down, 134, 260, 118, 30);
        place(reuse, 264, 260, 150, 30);
        place(detach, 426, 260, 170, 30);
        place(remove, 608, 260, 130, 30);
        place(prepare, 22, 310, 150, 30);
        place(cancel, 182, 310, 130, 30);
        place(play, 322, 310, 110, 30);
        place(playBlock, 442, 310, 152, 30);
        place(loop, 604, 310, 106, 30);
        place(stop, 720, 310, 96, 30);
        place(transport, 826, 310, 352, 30);
        place(list, 22, 354, 1156, 336);
        place(message, 22, 702, 1156, 32);
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff111114));
        g.setColour(juce::Colour(0xff493039));
        g.drawRect(getLocalBounds().reduced(12));
        g.setColour(juce::Colour(0xffd0ac57));
        g.setFont(14.f);
        const auto total = juce::String(shown.blocks.size()) + " blocs / "
            + juce::String(shown.totalSteps() / 16., 2) + " mesures";
        g.drawText(total, int(getWidth() * .65f), int(getHeight() * .34f),
                   int(getWidth() * .31f), 30, juce::Justification::centredRight);
    }
};
