#pragma once
juce::String ModularProcessor::postRackParameterId(int field) {
    return juce::String(anks::post::prefix) + anks::post::fields[size_t(field)].id;
}
void ModularProcessor::initPostRack() {
    for (int i = 0; i < anks::post::Count; ++i)
        postRackPointers[size_t(i)] = state.getRawParameterValue(postRackParameterId(i));
}
anks::RackParameters ModularProcessor::readPostTone() const {
    using namespace anks::post;
    const auto v = [&](int field) { return postRackPointers[size_t(field)]->load(); };
    anks::RackParameters t;
    t.type = v(ToneKind) < .5f ? anks::Module::Empty
             : v(ToneKind) < 1.5f ? anks::Module::Filter : anks::Module::Saturation;
    t.on = v(ToneOn) > .5f;
    t.filterMode = int(v(FilterMode));
    t.cutoff = v(Cutoff);
    t.q = v(Q);
    t.lfoRate = v(LfoRate);
    t.lfoDepth = v(LfoDepth);
    t.filterMorph = v(Morph);
    t.filterFollow = v(Follow);
    t.drive = v(Drive);
    t.tone = v(Tone);
    t.distoBias = v(Bias);
    t.distoAsym = v(Asym);
    t.inputHighpass = v(Highpass);
    t.distoMode = int(v(DistoMode));
    t.mix = v(ToneMix);
    t.level = v(ToneLevel);
    return t;
}
anks::RackParameters ModularProcessor::readPostFx() const {
    using namespace anks::post;
    const auto v = [&](int field) { return postRackPointers[size_t(field)]->load(); };
    anks::RackParameters f;
    f.type = anks::Module::FxRack;
    f.on = v(FxOn) > .5f;
    f.mix = v(FxMix);
    f.level = v(FxLevel);
    f.fx.kind = {int(v(FxAKind)), int(v(FxBKind))};
    f.fx.reverse = v(FxReverse) > .5f;
    f.fx.on = {v(FxAOn) > .5f, v(FxBOn) > .5f};
    for (int i = 0; i < 5; ++i) {
        f.fx.value[0][size_t(i)] = v(A1 + i);
        f.fx.value[1][size_t(i)] = v(B1 + i);
    }
    return f;
}
void ModularProcessor::updatePostRack() {
    const bool enabled = postRackPointers[anks::post::Enabled]->load() > .5f;
    if (!enabled && !audioPostRack.active()) {
        loopPlayer.setInsert(-1, nullptr, nullptr);
        return;
    }
    anks::PostRackSettings p;
    p.enabled = enabled;
    p.reverse = postRackPointers[anks::post::Reverse]->load() > .5f;
    p.tone = readPostTone();
    p.fx = readPostFx();
    audioPostRack.configure(p, engine.parameters.rack.bpm, engine.parameters.rack.ppq);
    const bool inserted = audioPostRack.active() && loopFiles[0].sample;
    loopPlayer.setInsert(inserted ? 0 : -1, &audioPostRack, [](void* context, anks::Stereo input) {
        return static_cast<anks::AudioPostRack*>(context)->next(input);
    });
}
void ModularProcessor::selectPostRackFx(int side, int kind) {
    if (side < 0 || side > 1 || kind < 0 || kind >= int(anks::fxNames.size()))
        return;
    for (int i = 0; i < 5; ++i)
        putParameter(postRackParameterId((side == 0 ? anks::post::A1 : anks::post::B1) + i),
                     float(anks::fxDefaults[size_t(kind)][size_t(i)]));
    putParameter(postRackParameterId(side == 0 ? anks::post::FxAKind : anks::post::FxBKind), float(kind));
}
void ModularProcessor::closePostRackPreview() {
    if (bounceEditing.load() != 0)
        return;
    muteLiveRack(editingLiveRack.load());
    if (editingLiveRack.load() == 0)
        synthTone.prepare(audioRate);
    audioPostRack.reset();
}
