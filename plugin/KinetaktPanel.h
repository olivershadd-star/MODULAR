#pragma once
#include "PluginProcessor.h"
#include "../third_party/kinetakt/JucePainter.h"
class KinetaktHost final : public trig::Host {
    ModularProcessor& processor;
public:
    explicit KinetaktHost(ModularProcessor& p) : processor(p) {}
    int popup(const std::vector<trig::MenuItem>& items) override {
        juce::PopupMenu menu;
        for (size_t i = 0; i < items.size(); ++i) {
            const auto& item = items[i];
            if (item.separator)
                menu.addSeparator();
            else
                menu.addItem(int(i + 1), juce::String::fromUTF8(item.label.c_str()),
                             item.enabled, item.checked);
        }
        return menu.show() - 1;
    }
    std::string openPath(const std::string& title, const std::string& kind) override {
        juce::FileChooser chooser(juce::String::fromUTF8(title.c_str()), {},
                                 kind == "wav" ? "*.wav;*.aif;*.aiff;*.flac" : "*.modular;*.anks;*.trig;*");
        return chooser.browseForFileToOpen() ? chooser.getResult().getFullPathName().toStdString() : "";
    }
    std::string savePath(const std::string& title, const std::string&, const std::string& name) override {
        juce::FileChooser chooser(juce::String::fromUTF8(title.c_str()),
            ModularProcessor::ankSRoot().getChildFile(juce::String::fromUTF8(name.c_str())), "*.modular");
        return chooser.browseForFileToSave(true) ? chooser.getResult().getFullPathName().toStdString() : "";
    }
    bool confirm(const std::string& text) override {
        return juce::AlertWindow::showOkCancelBox(juce::MessageBoxIconType::QuestionIcon, "Modular",
                                                juce::String::fromUTF8(text.c_str()));
    }
    void setTitle(const std::string&) override {}
    std::vector<std::string> audioOutputs() override { return {"Moteur audio de Modular"}; }
    int audioOutput() override { return 0; }
    void selectAudioOutput(int) override {}
    std::vector<std::string> midiInputs() override { return {"Entree MIDI de Modular"}; }
    int midiInput() override { return 0; }
    void selectMidiInput(int) override {}
    std::vector<std::string> midiOutputs() override { return {}; }
    int midiOutput() override { return -1; }
    void selectMidiOutput(int) override {}
    void stopAudio() override {}
    void startAudio() override {}
    void quit() override {}
    bool isPlugin() const override { return false; } // Modular owns its internal audition transport.
};
class KinetaktPanel final : public juce::Component,
                            public juce::FileDragAndDropTarget,
                            private juce::Timer {
    ModularProcessor& processor;
    KinetaktHost host;
    trig::TrigUI ui;
    juce::TextButton back{"Rack"};
    juce::ComboBox playback;
    juce::ToggleButton sync{"Sync tempo"};
    int playbackTrack = -2;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> playbackAttachment;
    void refreshPlayback() {
        const int track = ui.selectedTrack;
        if (track != playbackTrack) {
            playbackAttachment.reset();
            playbackTrack = track;
            playback.setEnabled(track < ModularProcessor::audioTrackCount);
            sync.setEnabled(track < ModularProcessor::audioTrackCount);
            if (track < ModularProcessor::audioTrackCount)
                playbackAttachment = std::make_unique<
                    juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.state,
                        "loop" + juce::String(track + 1) + "_sequence_mode", playback);
            else
                playback.setSelectedId(0, juce::dontSendNotification);
        }
        if (track < ModularProcessor::audioTrackCount)
            sync.setToggleState(processor.sequenceEditor().modularProject().edits[size_t(track)].loopSync,
                                juce::dontSendNotification);
    }
    void setupPlayback() {
        addAndMakeVisible(playback);
        addAndMakeVisible(sync);
        playback.setComponentID("sequence_playback_mode");
        sync.setComponentID("sequence_sync");
        playback.addItemList({"Auto (ancien)", "Continue", "Redeclenchement", "Tenue"}, 1);
        playback.setTooltip("Continue : boucle libre ; Redeclenchement : relance a chaque pas ; "
                            "Tenue : gate.");
        sync.setTooltip("Adapter la vitesse de la boucle au tempo en conservant la hauteur.");
        sync.onClick = [this] {
            if (ui.selectedTrack >= ModularProcessor::audioTrackCount)
                return;
            auto edit = processor.sequenceEditor().modularProject().edits[size_t(ui.selectedTrack)];
            edit.loopSync = sync.getToggleState();
            processor.sequenceEditor().setEdit(ui.selectedTrack, edit);
        };
    }
    juce::Rectangle<float> drawing;
    float scale = 1;
    bool mouseHeld = false;
    static int modifiers(const juce::ModifierKeys& m) {
        return (m.isShiftDown() ? trig::ModShift : 0) | (m.isCtrlDown() ? trig::ModControl : 0);
    }
    juce::Point<int> local(juce::Point<float> p) const {
        return {int((p.x - drawing.getX()) / scale), int((p.y - drawing.getY()) / scale)};
    }
    void timerCallback() override {
        unsigned controller = 0;
        while (processor.sequenceController(controller))
            ui.midiIn(controller);
        if (processor.kinetaktRecordChanged.exchange(false))
            ui.liveRecorded.store(true);
        if (!isShowing())
            return;
        refreshPlayback();
        processor.kinetaktSummaryPage.store(ui.stepPage);
        processor.kinetaktLiveTrack.store(ui.selectedTrack);
        processor.kinetaktPadMode.store(ui.livePads.load());
        processor.kinetaktLiveRecord.store(ui.liveRecord.load());
        if (ui.tick())
            repaint();
    }
public:
    std::function<void()> onBack;
    explicit KinetaktPanel(ModularProcessor& p)
        : processor(p), host(p), ui(p.sequenceEditor(), host,
            ModularProcessor::ankSFolder("Kinetakt").getFullPathName().toStdString()) {
        setComponentID("kinetakt_view");
        setWantsKeyboardFocus(true);
        ui.selectedTrack = 15;
        p.sequenceEditor().selectTrack(15);
        setupPlayback();
        addAndMakeVisible(back);
        back.setComponentID("kinetakt_back");
        back.onClick = [this] {
            if (onBack)
                onBack();
        };
        startTimerHz(30);
    }
    void openSample(int track) {
        ui.openSample(track);
        refreshPlayback();
        repaint();
    }
    void resized() override {
        playback.setBounds(getWidth() - 410, 3, 190, 26);
        sync.setBounds(getWidth() - 214, 3, 116, 26);
        back.setBounds(getWidth() - 92, 3, 84, 26);
        scale = std::min(getWidth() / 1600.f, (getHeight() - 36) / 900.f);
        drawing = {float(getWidth()) * .5f - 800 * scale, 36, 1600 * scale, 900 * scale};
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff111114));
        g.setColour(juce::Colour(0xffded6c7));
        g.setFont(14);
        g.drawText("SEQUENCEUR MODULAR / 1-15 AUDIO / 16 SYNTHE", 8, 3, getWidth() - 430, 26,
                   juce::Justification::centredLeft);
        juce::Graphics::ScopedSaveState save(g);
        g.addTransform(juce::AffineTransform::scale(scale).translated(drawing.getX(), drawing.getY()));
        JucePainter painter(g);
        ui.paint(painter);
    }
    void mouseDown(const juce::MouseEvent& e) override {
        grabKeyboardFocus();
        const auto p = local(e.position);
        mouseHeld = true;
        ui.mouseDown(p.x, p.y, e.mods.isRightButtonDown() ? 1 : 0, modifiers(e.mods));
        repaint();
    }
    void mouseDrag(const juce::MouseEvent& e) override { mouseMove(e); }
    void mouseMove(const juce::MouseEvent& e) override {
        const auto p = local(e.position);
        ui.mouseMove(p.x, p.y, modifiers(e.mods));
        repaint();
    }
    void mouseUp(const juce::MouseEvent& e) override {
        const auto p = local(e.position);
        mouseHeld = false;
        ui.mouseUp(p.x, p.y, e.mods.isRightButtonDown() ? 1 : 0);
        repaint();
    }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& d) override {
        const auto p = local(e.position);
        ui.wheel(p.x, p.y, d.deltaY > 0 ? 1 : -1, modifiers(e.mods));
        repaint();
    }
    bool isInterestedInFileDrag(const juce::StringArray& files) override {
        return files.size() == 1 && files[0].endsWithIgnoreCase(".wav");
    }
    void filesDropped(const juce::StringArray& files, int x, int y) override {
        if (!isInterestedInFileDrag(files))
            return;
        const auto p = local({float(x), float(y)});
        ui.dropFile(p.x, p.y, files[0].toStdString());
        repaint();
    }
    bool keyPressed(const juce::KeyPress& key) override {
        int code = key.getKeyCode();
        if (code == juce::KeyPress::leftKey) code = trig::KeyLeft;
        if (code == juce::KeyPress::rightKey) code = trig::KeyRight;
        if (code == juce::KeyPress::upKey) code = trig::KeyUp;
        if (code == juce::KeyPress::downKey) code = trig::KeyDown;
        if (code == juce::KeyPress::deleteKey) code = trig::KeyDelete;
        ui.key(code, true, modifiers(key.getModifiers()));
        ui.key(code, false, modifiers(key.getModifiers()));
        repaint();
        return true;
    }
};
