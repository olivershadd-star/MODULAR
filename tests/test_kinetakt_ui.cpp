#include "../third_party/kinetakt/ui.hpp"
#include "KinetaktCodec.h"
#include <cassert>
#include <iostream>
struct Host : trig::Host {
    int choice = -1;
    int popup(const std::vector<trig::MenuItem>&) override { return choice; }
    std::string openPath(const std::string&, const std::string&) override { return ""; }
    std::string savePath(const std::string&, const std::string&, const std::string&) override { return ""; }
    bool confirm(const std::string&) override { return true; }
    void setTitle(const std::string&) override {}
    std::vector<std::string> audioOutputs() override { return {}; }
    int audioOutput() override { return -1; }
    void selectAudioOutput(int) override {}
    std::vector<std::string> midiInputs() override { return {}; }
    int midiInput() override { return -1; }
    void selectMidiInput(int) override {}
    std::vector<std::string> midiOutputs() override { return {}; }
    int midiOutput() override { return -1; }
    void selectMidiOutput(int) override {}
    void stopAudio() override {}
    void startAudio() override {}
    void quit() override {}
};
struct Painter : trig::Painter {
    int textCount = 0;
    void fill(int, int, int, int, trig::Color) override {}
    void frame(int, int, int, int, trig::Color, int) override {}
    void round(int, int, int, int, int, trig::Color) override {}
    void roundFrame(int, int, int, int, int, trig::Color, int) override {}
    void text(int, int, int, int, const std::string&, int, trig::Color, trig::Align, bool) override {
        ++textCount;
    }
    void line(int, int, int, int, trig::Color, int) override {}
    void arc(int, int, int, double, double, trig::Color, int) override {}
    void disc(int, int, int, trig::Color) override {}
};
void click(trig::TrigUI& ui, int x, int y, int button = 0) {
    ui.mouseDown(x, y, button, 0);
    ui.mouseUp(x, y, button);
    ui.tick();
}
void checkWaveEditing() {
    lab::Engine engine;
    Host host;
    engine.feedback = [](lab::Snapshot& snapshot) {
        snapshot.waveforms[0].assign(512, .1f);
        snapshot.names[0] = "Loop 1";
        snapshot.durations[0] = 2;
    };
    trig::TrigUI ui(engine, host, "/tmp/modular-wave-editor-tests");
    ui.openSample(0);
    assert(ui.selectedTrack == 0 && ui.page == 1);
    ui.mouseDown(507, 190, 0, 0);
    ui.mouseMove(543, 190, 0);
    ui.mouseUp(543, 190, 0);
    assert(std::abs(engine.modularProject().edits[0].start - .3) < .01);
    ui.latched = {2};
    ui.mouseDown(900, 190, 1, 0);
    ui.mouseUp(900, 190, 1);
    const auto& step = engine.modularProject().patterns[0].tracks[0].steps[2];
    assert(step.findLock(lab::TrigEnd) >= 0);
    assert(engine.modularProject().edits[0].end == 1);
}
int main() {
    checkWaveEditing();
    lab::Engine engine;
    Host host;
    trig::TrigUI ui(engine, host, "/tmp/modular-kinetakt-ui-tests");
    Painter painter;
    int published = 0;
    engine.changed = [&] { ++published; };
    ui.paint(painter);
    assert(painter.textCount > 40);
    click(ui, 352, 710);
    assert(engine.modularProject().patterns[0].tracks[0].steps[0].trig);
    click(ui, 352, 710);
    assert(!engine.modularProject().patterns[0].tracks[0].steps[0].trig);
    ui.selectedTrack = 15;
    engine.selectTrack(15);
    click(ui, 352, 710);
    assert(engine.modularProject().patterns[0].tracks[15].steps[0].trig);
    for (int page = 0; page < 4; ++page) {
        ui.page = page;
        ui.paint(painter);
    }
    auto config = engine.modularProject().patterns[0].tracks[15];
    config.type = lab::TrigTrackType::Audio;
    engine.trigSetTrackConfig(15, config);
    assert(engine.modularProject().patterns[0].tracks[15].type == lab::TrigTrackType::Midi);
    auto step = lab::TrigStep{};
    step.velocity = 74;
    engine.trigSetStep(15, 5, step);
    for (int i = 0; i < 8; ++i)
        assert(engine.trigSetLock(15, 5, lab::TrigCcFirst + i, .25 + i * .05));
    assert(!engine.trigSetLock(15, 5, lab::TrigPitch, .5));
    engine.trigClearLock(15, 5, lab::TrigCcFirst + 2);
    assert(engine.trigSetLock(15, 5, lab::TrigPitch, .5));
    assert(published >= 12);
    std::cout << "Original KINETAKT UI / Modular facade OK\n";
}
