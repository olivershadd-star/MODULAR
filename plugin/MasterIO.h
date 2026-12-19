#pragma once
anks::performance::MasterSettings ModularProcessor::readMasterSettings() const {
    using namespace modular_master;
    auto get = [this](Field field) { return double(masterPointers[size_t(field)]->load()); };
    anks::performance::MasterSettings s;
    s.bypass = get(Bypass) > .5;
    s.compressor = get(Compressor) > .5;
    s.limiter = get(Limiter) > .5;
    s.inputDb = get(Input);
    s.thresholdDb = get(Threshold);
    s.ratio = get(Ratio);
    s.attackMs = get(Attack);
    s.releaseMs = get(Release);
    s.kneeDb = get(Knee);
    s.makeupDb = get(Makeup);
    s.compressorMix = get(Mix);
    s.sidechainHz = get(Sidechain);
    s.limiterInputDb = get(LimitInput);
    s.ceilingDb = get(Ceiling);
    s.releaseLimitMs = get(LimitRelease);
    return s;
}
void ModularProcessor::publishMasterMeters() {
    using namespace modular_master;
    publishPeak(masterMeters[InputPeak], masterEffects.inputPeak);
    publishPeak(masterMeters[BeforeLimiterPeak], masterEffects.beforeLimiterPeak);
    publishPeak(masterMeters[OutputPeak], masterEffects.outputPeak);
    publishPeak(masterMeters[CompressorReduction], masterEffects.compressorReduction());
    publishPeak(masterMeters[LimiterReduction], masterEffects.limiterReduction());
}
