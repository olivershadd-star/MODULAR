#pragma once
// UI/save metadata. No callback dependency and no additional DSP/value storage.
void ModularProcessor::refreshControlInstances() {
    const juce::ScopedLock lock(controlSuiteLock);
    for (int i = 0; i < slotCount; ++i) {
        const auto epoch = instanceEpochs[size_t(i)].load();
        if (controlSuites.instances[size_t(i)].type != moduleType(i)
            || observedEpochs[size_t(i)] != epoch) {
            controlSuites.renew(i, moduleType(i), juce::Uuid().toString().toStdString());
            controlSurfaces[size_t(i)].clear();
        }
        observedEpochs[size_t(i)] = epoch;
    }
}
bool ModularProcessor::linkControlSuite(int control, int target) {
    const juce::ScopedLock lock(controlSuiteLock);
    if (control < 0 || control >= slotCount || !anks::isControl(moduleType(control)))
        return false;
    refreshControlInstances();
    if (target < 0)
        target = suggestControlSuiteTarget(control);
    return target >= 0 && target < slotCount && moduleType(target) != anks::Module::Empty && !anks::isControl(moduleType(target))
           && controlSuites.link(control, target);
}
int ModularProcessor::suggestControlSuiteTarget(int control) const {
    if (control < 0 || control >= slotCount || !anks::isControl(moduleType(control)))
        return -1;
    int target = -1, fallback = -1;
    for (int id : rackChain()) {
        if (id == control)
            return target >= 0 ? target : fallback;
        if (moduleType(id) != anks::Module::Empty && !anks::isControl(moduleType(id)))
            fallback = id;
        if (moduleType(id) == anks::Module::Granular)
            target = id;
    }
    return -1;
}
void ModularProcessor::clearControlSuite(int control) {
    const juce::ScopedLock lock(controlSuiteLock);
    if (control >= 0 && control < slotCount)
        controlSuites.bindings[size_t(control)] = {};
}
bool ModularProcessor::controlSuiteActive(int control) {
    const juce::ScopedLock lock(controlSuiteLock);
    refreshControlInstances();
    return control >= 0 && control < slotCount && controlSuites.bindings[size_t(control)].enabled;
}
int ModularProcessor::controlSuiteTarget(int control) {
    const juce::ScopedLock lock(controlSuiteLock);
    refreshControlInstances();
    const int id = controlSuites.target(control);
    return id >= 0 && moduleType(id) != anks::Module::Empty && !anks::isControl(moduleType(id)) ? id : -1;
}
int ModularProcessor::controlSuitePage(int control) {
    const juce::ScopedLock lock(controlSuiteLock);
    return controlSuiteActive(control) ? controlSuites.bindings[size_t(control)].page : 0;
}
void ModularProcessor::setControlSuitePage(int control, int page) {
    const juce::ScopedLock lock(controlSuiteLock);
    if (controlSuiteActive(control) && page >= 0 && page < slotCount)
        controlSuites.bindings[size_t(control)].page = page;
}
juce::String ModularProcessor::controlSuiteSignature(int control) {
    const juce::ScopedLock lock(controlSuiteLock);
    if (!controlSuiteActive(control))
        return {};
    const auto& binding = controlSuites.bindings[size_t(control)];
    const int target = controlSuiteTarget(control);
    juce::String signature = juce::String(binding.target) + ":" + juce::String(binding.page)
                             + ":" + juce::String(target);
    if (target >= 0) {
        for (const auto* key : {"grain_mode", "filter_mode", "link", "aw_a_kind", "aw_b_kind",
                                "dsp_v2", "lfo_sync"})
            signature += ":" + juce::String(rawParameter("m" + juce::String(target + 1) + "_" + key)->load());
        for (const auto& field : moduleDetailFields(target))
            signature += ":" + field.first;
        for (const auto& field : controlSurfaces[size_t(target)])
            signature += ":" + field.first;
    }
    return signature;
}
std::vector<std::pair<juce::String, juce::String>>
ModularProcessor::granularSurfaceFields(int id) const {
    const bool modern = state.getRawParameterValue("m" + juce::String(id + 1) + "_grain_mode")->load() > 0;
    return {{"grain_size", "Grain s"}, {"density", "Densite"}, {"position", "Recul s"},
            {"scatter", "Dispersion"}, {"pitch", "Hauteur"},
            {modern ? "grain_width" : "grain_softness", modern ? "Largeur" : "Douceur"},
            {"mix", "Mix"}, {"level", "Sortie dB"}};
}
std::vector<std::pair<juce::String, juce::String>> ModularProcessor::controlSuiteFields(int control) {
    const juce::ScopedLock lock(controlSuiteLock);
    const int target = controlSuiteTarget(control);
    if (target < 0)
        return {};
    if (moduleType(target) != anks::Module::Granular)
        return genericControlFields(target, controlSuitePage(control));
    const auto prefix = "m" + juce::String(target + 1) + "_";
    const bool modern = state.getRawParameterValue(prefix + "grain_mode")->load() > 0;
    std::vector<std::string> all, visible;
    for (const auto& f : granularSurfaceFields(target))
        visible.push_back(f.first.toStdString());
    for (const auto& f : anks::rackFields)
        if (f.group == anks::Module::Granular && juce::String(f.id) != "grain_mode"
            && juce::String(f.id) != "grain_freeze" && juce::String(f.id) != "grain_reverse"
            && (modern || juce::String(f.id) == "grain_softness"))
            all.emplace_back(f.id);
    std::vector<std::pair<juce::String, juce::String>> fields;
    for (const auto& id : modular_control::complementPage(all, visible, controlSuitePage(control)))
        for (const auto& f : anks::rackFields)
            if (id == f.id)
                fields.emplace_back(prefix + f.id, f.label);
    return fields;
}
juce::ValueTree ModularProcessor::saveControlSuites() {
    const juce::ScopedLock lock(controlSuiteLock);
    refreshControlInstances();
    juce::ValueTree tree("CONTROL_SUITES");
    tree.setProperty("version", 1, nullptr);
    for (int i = 0; i < slotCount; ++i) {
        const auto& instance = controlSuites.instances[size_t(i)];
        const auto& binding = controlSuites.bindings[size_t(i)];
        juce::ValueTree node("INSTANCE");
        node.setProperty("slot", i, nullptr);
        node.setProperty("uid", juce::String(instance.uid), nullptr);
        node.setProperty("type", instance.type, nullptr);
        if (binding.enabled) {
            node.setProperty("target", juce::String(binding.target), nullptr);
            node.setProperty("page", binding.page, nullptr);
        }
        tree.addChild(node, -1, nullptr);
    }
    return tree;
}
bool ModularProcessor::decodeControlSuites(const juce::ValueTree& tree,
                                         modular_control::SuiteModel& model) {
    model = {};
    if (!tree.isValid())
        return true; // Pre-extension projects retain Screen 1/2 behaviour.
    if (!tree.hasType("CONTROL_SUITES") || int(tree.getProperty("version", 0)) != 1
        || tree.getNumChildren() != slotCount)
        return false;
    juce::StringArray seen;
    std::array<bool, slotCount> slots{};
    for (int i = 0; i < slotCount; ++i) {
        const auto node = tree.getChild(i);
        const int slot = int(node.getProperty("slot", -1));
        const int type = int(node.getProperty("type", -1));
        const auto uid = node.getProperty("uid").toString();
        const auto target = node.getProperty("target").toString();
        const int page = int(node.getProperty("page", 0));
        if (!node.hasType("INSTANCE") || slot < 0 || slot >= slotCount || slots[size_t(slot)]
            || uid.isEmpty() || uid.length() > 80 || seen.contains(uid)
            || type < 0 || type > anks::Module::Last || page < 0 || page >= slotCount
            || target.length() > 80 || (target.isNotEmpty() && !anks::isControl(type)))
            return false;
        slots[size_t(slot)] = true;
        seen.add(uid);
        model.instances[size_t(slot)] = {uid.toStdString(), type};
        model.bindings[size_t(slot)] = {target.isNotEmpty(), target.toStdString(), page};
    }
    return true;
}
void ModularProcessor::restoreControlRecipe(const juce::ValueTree& tree, bool module, int identity) {
    const juce::ScopedLock lock(controlSuiteLock);
    modular_control::SuiteModel incoming;
    if (!decodeControlSuites(tree, incoming))
        return;
    if (!module) {
        controlSuites = incoming;
        acceptInstanceEpochs();
        refreshControlInstances();
        bindRestoredMacros();
        return;
    }
    // A module import is a new instance, even when replacing the same module type.
    instanceEpochs[size_t(identity)].fetch_add(1);
    controlSuites.instances[size_t(identity)].type = -1;
    refreshControlInstances();
    bindRestoredMacros();
    if (!tree.isValid() || !anks::isControl(moduleType(identity)))
        return;
    const int origin = int(tree.getProperty("moduleSlot", -1));
    if (origin < 0 || origin >= slotCount)
        return;
    auto binding = incoming.bindings[size_t(origin)];
    if (binding.enabled) {
        controlSuites.bindings[size_t(identity)] = binding;
        const int target = controlSuiteTarget(identity);
        if (target >= 0) {
            controlSuites.bindings[size_t(identity)] = {};
            linkControlSuite(identity, target); // Copy receives the next complementary page.
        }
    }
}
