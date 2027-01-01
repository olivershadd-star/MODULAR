#pragma once
#include "LiveRackEditor.h"
#include "test_arranger_render_plugin.h"
struct ArrangerStateListener final : juce::AudioProcessorListener {
    ModularProcessor& processor;
    int dirty = 0, parameters = 0;
    explicit ArrangerStateListener(ModularProcessor& p) : processor(p) { p.addListener(this); }
    ~ArrangerStateListener() override { processor.removeListener(this); }
    void audioProcessorParameterChanged(juce::AudioProcessor*, int, float) override { ++parameters; }
    void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails& details) override {
        dirty += details.nonParameterStateChanged ? 1 : 0;
    }
};
void checkArrangerPersistence() {
    auto p = std::make_unique<ModularProcessor>();
    p->prepareToPlay(48000, 128);
    p->chooseOscillatorSource();
    set(*p, "output", -7);
    ArrangerStateListener host(*p);
    check(p->addArrangerBlock(0, 0).isEmpty(), "arranger block creation failed");
    auto block = p->arrangerDocument().blocks[0];
    block.steps = 80;
    block.repeats = 2;
    block.name = "Intro cinq mesures";
    check(p->editArrangerBlock(0, block).isEmpty() && p->duplicateArrangerBlock(0).isEmpty(),
          "arranger edit or reuse failed");
    check(p->arrangerDocument().totalSteps() == 320, "arranger rounded a five-bar phrase");
    check(host.dirty >= 3 && host.parameters == 0, "host state notification missing or parameters changed");
    auto q = std::make_unique<ModularProcessor>();
    check(applyVariantTree(*q, bounceProject(*p)) && q->arrangerDocument() == p->arrangerDocument(),
          "arrangement did not survive project reopen without a variant bank");
    check(get(*p, "output") == -7 && p->currentVariant() == 0, "montage changed the source rack");
    check(q->moveArrangerBlock(1, 0).isEmpty() && q->removeArrangerBlock(0).isEmpty(), "block move/delete");
    check(q->undoArranger() && q->arrangerDocument().blocks.size() == 2, "delete undo failed");
    check(q->redoArranger() && q->arrangerDocument().blocks.size() == 1, "delete redo failed");
}
void checkArrangerDetach() {
    auto p = std::make_unique<ModularProcessor>();
    p->setModuleType(0, Module::Filter);
    set(*p, "m1_cutoff", 900);
    check(p->addArrangerBlock(0, 0).isEmpty() && p->duplicateArrangerBlock(0).isEmpty(), "linked blocks");
    check(p->detachArrangerBlock(1).isEmpty(), "block detachment failed");
    const auto doc = p->arrangerDocument();
    check(doc.blocks[0].variant == 0 && doc.blocks[1].variant == 1
              && p->currentVariant() == 0 && p->hasVariant(1), "detach changed source focus or link");
    check(p->undoArranger() && p->arrangerDocument().blocks[1].variant == 0
              && p->hasVariant(1), "undo erased a resource needed by redo");
    check(p->redoArranger() && p->openArrangerBlock(1).isEmpty(), "detached block cannot reopen");
    set(*p, "m1_cutoff", 2700);
    check(p->selectVariant(0).isEmpty() && get(*p, "m1_cutoff") == 900,
          "editing a detached block modified its source");
    check(p->arrangerDocument() == doc, "variant recall erased global montage");
    auto q = std::make_unique<ModularProcessor>();
    const auto tree = bounceProject(*p);
    check(applyVariantTree(*q, tree) && q->arrangerDocument() == doc, "detached montage reopen failed");
    for (auto entry : tree.getChildWithName("VARIANTS"))
        if (entry.hasType("VARIANT"))
            check(!entry.getChild(0).getChildWithName("ARRANGER").isValid(),
                  "montage recursed into variants");
}
void checkArrangerSongCopy() {
    auto p = std::make_unique<ModularProcessor>();
    auto& project = p->sequenceEditor().modularProject();
    project.songLength = 2;
    project.song[0] = {2, 3};
    project.song[1] = {4, 1};
    project.patterns[2].masterLength = 80;
    p->sequenceEditor().modularPublish();
    check(p->addArrangerBlock(0, 0).isEmpty() && p->importArrangerSong(0).isEmpty(), "Song import");
    auto doc = p->arrangerDocument();
    check(doc.blocks.size() == 2 && doc.blocks[0].pattern == 2 && doc.blocks[0].steps == 80
              && doc.blocks[0].repeats == 3 && doc.blocks[1].pattern == 4, "Song import lost rows");
    check(project.songLength == 2 && project.song[0].repeats == 3 && !project.enabled,
          "Song import changed the original or activated sequencing");
    project.song[0].repeats = 7;
    p->sequenceEditor().modularPublish();
    check(p->arrangerDocument() == doc, "montage kept a live link to Song order");
    check(p->undoArranger() && p->arrangerDocument().blocks.size() == 1, "import undo failed");
    check(project.song[0].repeats == 7, "montage undo changed Song");
}
void checkArrangerBadState() {
    auto p = std::make_unique<ModularProcessor>();
    check(p->addArrangerBlock(0, 0).isEmpty(), "invalid montage fixture");
    auto tree = bounceProject(*p);
    tree.getChildWithName("ARRANGER").getChild(0).setProperty("variant", 8, nullptr);
    set(*p, "output", -8);
    check(!applyVariantTree(*p, tree) && get(*p, "output") == -8
              && p->arrangerDocument().blocks.size() == 1, "missing source partially loaded montage");
    tree = bounceProject(*p);
    tree.getChildWithName("ARRANGER").getChild(0).setProperty("steps", 0, nullptr);
    check(!applyVariantTree(*p, tree), "zero block length accepted");
    tree = bounceProject(*p);
    tree.removeChild(tree.getChildWithName("ARRANGER"), nullptr);
    check(applyVariantTree(*p, tree) && p->arrangerDocument().blocks.empty(), "legacy montage not neutral");
}
void checkArrangerInstrument() {
    auto p = std::make_unique<ModularProcessor>();
    check(p->addArrangerBlock(0, 0).isEmpty(), "instrument montage fixture");
    const auto file = ModularProcessor::ankSRoot().getChildFile("arranger-instrument.anksres");
    check(p->saveInstrumentPreset(file), "arranger instrument export");
    juce::MemoryBlock data;
    check(file.loadFileAsData(data), "arranger instrument missing");
    auto xml = juce::AudioProcessor::getXmlFromBinary(data.getData(), int(data.getSize()));
    check(xml && !juce::ValueTree::fromXml(*xml).getChildWithName("ARRANGER").isValid(),
          "instrument embedded global arrangement");
    check(p->loadInstrumentPreset(file) && p->arrangerDocument().blocks.size() == 1,
          "instrument recall erased montage");
    file.deleteFile();
}
void checkArrangerPage() {
    auto p = std::make_unique<ModularProcessor>();
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    auto* host = dynamic_cast<LiveRackEditor*>(editor.get());
    check(host != nullptr, "live wrapper missing for arranger");
    set(*p, "output", -9);
    host->showArrangement();
    auto* page = findAny(*editor, "arranger_page");
    auto* add = dynamic_cast<juce::TextButton*>(findAny(*editor, "arranger_add"));
    check(page && page->isVisible() && add, "arranger page not reachable");
    add->onClick();
    check(p->arrangerDocument().blocks.size() == 1 && get(*p, "output") == -9,
          "arranger page changed audio or failed to add a block");
    host->showArrangement(false);
    check(!page->isVisible() && get(*p, "output") == -9, "return to rack changed audio");
}
void checkArranger() {
    checkArrangerRender();
    checkArrangerPersistence();
    checkArrangerDetach();
    checkArrangerSongCopy();
    checkArrangerBadState();
    checkArrangerInstrument();
    checkArrangerPage();
}
int previewArranger(const juce::File& destination) {
    juce::ScopedJuceInitialiser_GUI gui;
    auto p = std::make_unique<ModularProcessor>();
    for (int i = 0; i < 4; ++i) {
        if (p->addArrangerBlock(0, i).isNotEmpty())
            return 1;
        auto block = p->arrangerDocument().blocks[size_t(i)];
        block.name = juce::StringArray{"Intro", "Matiere", "Variation", "Sortie"}[i];
        block.steps = i == 3 ? 80 : 64;
        block.colour = i;
        p->editArrangerBlock(i, block);
    }
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    auto* host = dynamic_cast<LiveRackEditor*>(editor.get());
    host->showArrangement();
    editor->setSize(1536, 850);
    juce::Image image(juce::Image::ARGB, editor->getWidth(), editor->getHeight(), true,
                      juce::SoftwareImageType{});
    {
        juce::Graphics graphics(image);
        editor->paintEntireComponent(graphics, true);
    }
    destination.deleteFile();
    auto stream = destination.createOutputStream();
    return stream && juce::PNGImageFormat{}.writeImageToStream(image, *stream) ? 0 : 1;
}
