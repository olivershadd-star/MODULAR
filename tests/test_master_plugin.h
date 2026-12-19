#pragma once
juce::MemoryBlock masterLoopFixture() {
    constexpr int frames = 24000;
    juce::MemoryOutputStream wav;
    wav.write("RIFF", 4);
    wav.writeInt(36 + frames * 4);
    wav.write("WAVEfmt ", 8);
    wav.writeInt(16);
    wav.writeShort(3);
    wav.writeShort(1);
    wav.writeInt(48000);
    wav.writeInt(192000);
    wav.writeShort(4);
    wav.writeShort(32);
    wav.write("data", 4);
    wav.writeInt(frames * 4);
    for (int i = 0; i < frames; ++i)
        wav.writeFloat(.95f);
    return {wav.getData(), wav.getDataSize()};
}
void prepareMasterMix(ModularProcessor& p, bool limiter) {
    const auto bytes = masterLoopFixture();
    for (int i = 0; i < 6; ++i) {
        check(p.loadLoopBytes(i, bytes, "master-mix-test.wav").isEmpty(), "master loop fixture import");
        p.setLoopBeats(i, 1);
    }
    set(p, "rack_on", 0);
    set(p, "synth_mute", 1);
    set(p, "line_play", 1);
    set(p, "line_bpm", 120);
    set(p, "master_lim_on", limiter ? 1.f : 0.f);
    p.prepareToPlay(48000, 128);
}
void checkMasterPostSum() {
    auto limited = std::make_unique<ModularProcessor>();
    auto dry = std::make_unique<ModularProcessor>();
    prepareMasterMix(*limited, true);
    prepareMasterMix(*dry, false);
    juce::AudioBuffer<float> a(2, 128), b(2, 128);
    juce::MidiBuffer ma, mb;
    for (int block = 0; block < 100; ++block) {
        limited->processBlock(a, ma);
        dry->processBlock(b, mb);
    }
    const double ceiling = std::pow(10., -1. / 20);
    check(a.getMagnitude(0, 128) <= ceiling + 1e-6 && b.getMagnitude(0, 128) > .999,
          "master limiter failed to protect the complete six-track mix");
    check(!limited->clipLatch.load() && dry->clipLatch.load(), "protected peaks flagged as hard clipping");
    check(limited->masterMeters[modular_master::BeforeLimiterPeak].load() > 1.4
          && limited->masterMeters[modular_master::LimiterReduction].load() > 3,
          "master gain reduction or pre-limiter peaks missing");
    check(limited->getLatencySamples() == dry->getLatencySamples(), "master dynamics added latency");
}
void checkMasterStateAndPresets() {
    auto p = std::make_unique<ModularProcessor>();
    set(*p, "master_comp_on", 1);
    set(*p, "master_lim_on", 1);
    set(*p, "master_comp_threshold", -22);
    set(*p, "master_lim_ceiling", -2);
    juce::MemoryBlock data;
    p->getStateInformation(data);
    auto q = std::make_unique<ModularProcessor>();
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(get(*q, "master_comp_threshold") == -22 && get(*q, "master_lim_ceiling") == -2,
          "master parameters were not restored");
    check(q->loadFactoryPreset(0), "master / instrument preset fixture");
    check(get(*q, "master_comp_on") == 1 && get(*q, "master_lim_on") == 1
          && get(*q, "master_comp_threshold") == -22, "instrument preset changed global mastering");
    auto xml = juce::AudioProcessor::getXmlFromBinary(data.getData(), int(data.getSize()));
    auto tree = juce::ValueTree::fromXml(*xml);
    for (int i = tree.getNumChildren() - 1; i >= 0; --i)
        if (tree.getChild(i).getProperty("id").toString().startsWith("master_"))
            tree.removeChild(i, nullptr);
    juce::AudioProcessor::copyXmlToBinary(*tree.createXml(), data);
    q->setStateInformation(data.getData(), int(data.getSize()));
    check(get(*q, "master_comp_on") == 0 && get(*q, "master_lim_on") == 0
          && get(*q, "master_input_db") == 0, "old project unexpectedly enabled mastering");
}
void checkMasterEditor() {
    auto p = std::make_unique<ModularProcessor>();
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    auto* box = dynamic_cast<modular_screens::VoiceCase*>(findAny(*editor, "voice_case"));
    check(box, "mastering screen missing");
    for (int page : {3, 4}) {
        box->screen.showPage(page);
        bool functional = false;
        for (const auto& row : box->screen.visibleRows()) {
            check(row.name != "Arrive en", "obsolete mastering promise remained visible");
            if (row.paramId == (page == 3 ? "master_comp_on" : "master_lim_on")) {
                check(bool(row.press), "mastering switch is not functional");
                row.press();
                functional = true;
            }
        }
        check(functional, "mastering page contains only placeholders");
    }
    check(get(*p, "master_comp_on") == 1 && get(*p, "master_lim_on") == 1,
          "mastering page did not activate its processors");
}
void checkMastering() {
    checkMasterPostSum();
    checkMasterStateAndPresets();
    checkMasterEditor();
}
