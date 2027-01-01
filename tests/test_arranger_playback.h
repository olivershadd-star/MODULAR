#pragma once
#include "ArrangerPlayback.h"
void checkArrangerTiming() {
    using namespace modular_arranger;
    Document doc;
    doc.blocks.emplace_back();
    doc.blocks[0].steps = 80;
    doc.duplicate(0);
    doc.blocks[1].repeats = 2;
    Plan plan;
    require(Plan::build(doc, 125, 48000, plan), "arranger timing rejected");
    require(plan.frames == 1382400 && plan.cues[1] == 460800, "absolute frame boundaries drift");
    require(plan.runs.size() == 1, "linked repetitions reset their graph");
    doc.blocks[1].variant = 1;
    require(Plan::build(doc, 125, 48000, plan) && plan.runs.size() == 2,
            "variant transition lost");
    const auto previous = plan.frames;
    require(!Plan::build(doc, 0, 48000, plan) && plan.frames == previous, "bad tempo changed plan");
    doc.blocks[0].steps = 1024;
    doc.blocks[0].repeats = 64;
    require(!Plan::build(doc, 20, 192000, plan), "unbounded arrangement allocation accepted");
    doc = {};
    for (int i = 0; i < 37; ++i) {
        doc.blocks.emplace_back();
        doc.blocks.back().steps = 1;
    }
    require(Plan::build(doc, 137, 44100, plan), "fractional boundary fixture");
    for (int i = 0; i <= 37; ++i)
        require(plan.cues[size_t(i)] == std::llround(i * 44100. * 15 / 137),
                "per-block rounding accumulated instead of absolute rounding");
}
void checkArrangerCursor() {
    using namespace modular_arranger;
    Cursor cursor;
    cursor.start(10, 0, 10, false, 2);
    for (int i = 0; i < 10; ++i) {
        require(cursor.position == i, "prepared audio skipped a frame");
        require(cursor.gain() >= 0 && cursor.gain() <= 1, "invalid playback envelope");
        cursor.advance();
    }
    require(!cursor.running && cursor.position == 10, "arrangement did not stop at exact end");
    cursor.start(10, 3, 7, true, 2);
    for (int i = 0; i < 4; ++i)
        cursor.advance();
    require(cursor.running && cursor.position == 3, "work loop escaped selected block");
    cursor.stop();
    for (int i = 0; i < 3; ++i)
        cursor.advance();
    require(!cursor.running, "transport stop did not finish its fade");
}
void checkArrangerPlayback() {
    checkArrangerTiming();
    checkArrangerCursor();
}
