#pragma once
#include "ModuleFieldCatalog.h"
void ModularProcessor::initTypeListeners() {
    const char* keys[] = {"type", "kind", "surge_kind", "light_kind", "fx_kind", "life_kind"};
    for (int slot = 0; slot < slotCount; ++slot)
        for (int key = 0; key < 6; ++key) {
            const size_t at = size_t(slot * 6 + key);
            typeListenerIds[at] = "m" + juce::String(slot + 1) + "_" + keys[key];
            if (liveOwner)
                hostTypeListenerIds[at] = modular_live::hostId(typeListenerIds[at]);
        }
    for (size_t at = 0; at < typeListenerIds.size(); ++at) {
        state.addParameterListener(typeListenerIds[at], this);
        if (liveOwner)
            liveOwner->state.addParameterListener(hostTypeListenerIds[at], this);
    }
}
void ModularProcessor::removeTypeListeners() {
    for (size_t i = 0; i < typeListenerIds.size(); ++i) {
        if (typeListenerIds[i].isNotEmpty())
            state.removeParameterListener(typeListenerIds[i], this);
        if (liveOwner && hostTypeListenerIds[i].isNotEmpty())
            liveOwner->state.removeParameterListener(hostTypeListenerIds[i], this);
    }
}
void ModularProcessor::parameterChanged(const juce::String& id, float) {
    for (size_t i = 0; i < typeListenerIds.size(); ++i)
        if (id == typeListenerIds[i] || id == hostTypeListenerIds[i]) {
            instanceEpochs[i / 6].fetch_add(1, std::memory_order_relaxed);
            return;
        }
}
void ModularProcessor::acceptInstanceEpochs() {
    for (int i = 0; i < slotCount; ++i)
        observedEpochs[size_t(i)] = instanceEpochs[size_t(i)].load();
}
void ModularProcessor::registerControlSurface(int slot,
    const std::vector<std::pair<juce::String, juce::String>>& fields) {
    if (slot < 0 || slot >= slotCount)
        return;
    const juce::ScopedLock lock(controlSuiteLock);
    refreshControlInstances();
    controlSurfaces[size_t(slot)] = fields;
}
std::vector<std::pair<juce::String, juce::String>> ModularProcessor::moduleDetailFields(int slot) const {
    const int type = moduleType(slot);
    const auto prefix = "m" + juce::String(slot + 1) + "_";
    const bool eq = type == Module::Filter && rawParameter(prefix + "filter_mode")->load() > 3.5f;
    std::vector<std::pair<juce::String, juce::String>> fields;
    const auto add = [&](const anks::RackField& f) {
        if (!(f.min == 0 && f.max == 1 && f.step == 1))
            fields.emplace_back(f.id, f.label);
    };
    for (const auto& f : anks::rackFields)
        if (modular_control::detailField(f, type, eq))
            add(f);
    for (const auto& f : anks::lightFields)
        if (f.group == type)
            add(f);
    for (const auto& f : anks::lifeFields)
        if (f.group == type)
            add(f);
    if (type == Module::EnvelopeFollower)
        add(anks::rackFields[1]);
    else if (type >= Module::LowPassGate && type != Module::Drift && !anks::isControl(type))
        for (int field : {1, 2})
            add(anks::rackFields[size_t(field)]);
    if (type == Module::FxRack)
        for (int side = 0; side < 2; ++side) {
            const int kind = int(rawParameter(prefix + (side ? "aw_b_kind" : "aw_a_kind"))->load());
            for (int i = 0; i < anks::fxCounts[size_t(kind)]; ++i)
                fields.emplace_back(anks::fxFields[size_t(side * 5 + i)].id,
                    juce::String(side ? "B / " : "A / ") + anks::fxLabels[size_t(kind)][size_t(i)]);
        }
    return fields;
}
std::vector<std::pair<juce::String, juce::String>>
ModularProcessor::genericControlFields(int slot, int page) {
    auto allFields = moduleDetailFields(slot);
    std::vector<std::string> all, visible;
    for (const auto& f : allFields)
        all.push_back(f.first.toStdString());
    auto surface = controlSurfaces[size_t(slot)];
    if (surface.empty())
        for (const auto& target : macroTargets(slot)) {
            if (surface.size() == 8)
                break;
            if (target.first < int(anks::rackFields.size()))
                surface.emplace_back(anks::rackFields[size_t(target.first)].id, target.second);
        }
    for (const auto& f : surface)
        visible.push_back(f.first.toStdString());
    std::vector<std::pair<juce::String, juce::String>> result;
    for (const auto& id : modular_control::complementPage(all, visible, page))
        for (const auto& f : allFields)
            if (id == f.first.toStdString())
                result.emplace_back("m" + juce::String(slot + 1) + "_" + f.first, f.second);
    return result;
}

int ModularProcessor::storedModuleType(int slot) const {
    const auto prefix = "m" + juce::String(slot + 1) + "_";
    const auto value = [&](const char* key) {
        return int(state.getRawParameterValue(prefix + key)->load());
    };
    const int life = value("life_kind");
    if (anks::isLife(life))
        return life;
    if (value("fx_kind") == Module::FxRack)
        return Module::FxRack;
    const int light = value("light_kind");
    if (light >= Module::LowPassGate)
        return light;
    const int surge = value("surge_kind");
    if (surge >= Module::SurgeWaveshaper)
        return surge;
    const int kind = value("kind");
    return kind >= Module::Fm ? kind : value("type");
}
