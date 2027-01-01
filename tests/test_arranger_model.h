#pragma once
#include "ArrangerModel.h"
void checkArrangerLimits() {
    using namespace modular_arranger;
    Document full;
    for (int i = 0; i < capacity; ++i)
        full.blocks.emplace_back();
    require(full.valid() && !full.duplicate(0), "full montage duplicated past capacity");
    auto tree = full.encode();
    tree.addChild(Block{}.encode(), -1, nullptr);
    Document restored;
    require(!Document::decode(tree, restored) && restored.blocks.empty(), "oversized montage accepted");
    History history;
    Document current;
    current.blocks.emplace_back();
    for (int i = 0; i < 40; ++i) {
        auto next = current;
        next.blocks[0].name = juce::String(i);
        history.commit(next, current);
        current = next;
    }
    int undone = 0;
    while (history.undo(current))
        ++undone;
    require(undone == 32, "history limit not respected");
    auto next = current;
    next.blocks[0].name = "Branche";
    history.commit(next, current);
    current = next;
    require(!history.redo(current), "redo retained an abandoned future");
}
void checkArrangerModel() {
    checkArrangerLimits();
    using namespace modular_arranger;
    Document doc;
    Block first;
    first.name = "Intro";
    first.steps = 80;
    first.repeats = 2;
    doc.blocks.push_back(first);
    doc.selected = 0;
    require(doc.duplicate(0), "linked occurrence duplication failed");
    require(doc.blocks[0].uid != doc.blocks[1].uid
                && doc.blocks[0].variant == doc.blocks[1].variant, "duplicate lost link or identity");
    require(doc.startStep(1) == 160 && doc.totalSteps() == 320, "five-bar timing rounded incorrectly");
    doc.blocks[1].name = "Suite";
    require(doc.move(1, 0) && doc.blocks[0].name == "Suite", "block move failed");
    Document restored;
    const auto xml = doc.encode().createXml();
    require(Document::decode(juce::ValueTree::fromXml(*xml), restored)
                && restored == doc, "arrangement did not reopen from XML");
    History history;
    history.commit(doc, Document{});
    require(history.undo(doc) && doc.blocks.empty(), "undo failed");
    require(history.redo(doc) && doc.blocks.size() == 2, "redo failed");
    auto broken = doc.encode();
    broken.getChild(1).setProperty("uid", broken.getChild(0).getProperty("uid"), nullptr);
    require(!Document::decode(broken, restored), "duplicate block identities accepted");
    require(restored.blocks.size() == 2, "bad data partially replaced montage");
    require(Document::decode({}, restored) && restored.blocks.empty(), "legacy montage not neutral");
}
