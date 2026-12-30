#pragma once
#include <juce_data_structures/juce_data_structures.h>
#include <array>
#include <map>
// Message/state thread only. Snapshots are private trees; audio strings are immutable JUCE values.
namespace modular_variants {
inline constexpr int count = 16;
inline bool validIndex(int index) { return index >= 0 && index < count; }
inline bool integer(const juce::var& value) {
    const auto text = value.toString();
    return text.isNotEmpty() && text == juce::String(text.getIntValue());
}
using Resources = std::map<juce::String, int>;
inline void collectAudio(const juce::ValueTree& tree, Resources& resources) {
    for (const auto* key : {"audio", "audioBase64"}) {
        const auto data = tree.getProperty(key).toString();
        if (data.isNotEmpty())
            resources.emplace(data, 0);
    }
    for (const auto& child : tree)
        collectAudio(child, resources);
}
inline void internAudio(juce::ValueTree tree, Resources& resources) {
    for (const auto* key : {"audio", "audioBase64"}) {
        const auto data = tree.getProperty(key).toString();
        if (data.isEmpty())
            continue;
        const auto item = resources.emplace(data, 0).first;
        // Force replacement: ValueTree otherwise keeps an equal but separately allocated string.
        tree.removeProperty(key, nullptr);
        tree.setProperty(key, item->first, nullptr);
    }
    for (auto child : tree)
        internAudio(child, resources);
}
inline void pack(juce::ValueTree tree, Resources& resources) {
    for (const auto* key : {"audio", "audioBase64"}) {
        const auto value = tree.getProperty(key).toString();
        if (value.isEmpty())
            continue;
        auto [it, inserted] = resources.emplace(value, int(resources.size()));
        (void)inserted;
        tree.setProperty(juce::String(key) + "Ref", it->second, nullptr);
        tree.removeProperty(key, nullptr);
    }
    for (auto child : tree)
        pack(child, resources);
}
inline bool unpack(juce::ValueTree tree, const juce::StringArray& resources, int depth = 0) {
    if (depth > 32 || tree.hasType("VARIANTS"))
        return false;
    for (const auto* key : {"audio", "audioBase64"}) {
        const juce::Identifier ref(juce::String(key) + "Ref");
        if (!tree.hasProperty(ref))
            continue;
        const auto value = tree.getProperty(ref);
        if (!integer(value) || int(value) < 0 || int(value) >= resources.size() || tree.hasProperty(key))
            return false;
        tree.setProperty(key, resources[int(value)], nullptr);
        tree.removeProperty(ref, nullptr);
    }
    for (auto child : tree)
        if (!unpack(child, resources, depth + 1))
            return false;
    return true;
}
struct Bank {
    int active = 0;
    std::array<juce::ValueTree, count> states{};
    std::array<juce::String, count> names{};
    bool occupied(int index) const { return validIndex(index) && states[size_t(index)].isValid(); }
    bool enabled() const {
        if (names[0].isNotEmpty())
            return true;
        for (int i = 1; i < count; ++i)
            if (occupied(i))
                return true;
        return false;
    }
    juce::String name(int index) const {
        return validIndex(index) && names[size_t(index)].isNotEmpty()
                   ? names[size_t(index)] : "Variation " + juce::String(index + 1);
    }
    juce::ValueTree snapshot(int index) const {
        return occupied(index) ? states[size_t(index)].createCopy() : juce::ValueTree{};
    }
    void capture(const juce::ValueTree& tree) {
        states[size_t(active)] = tree.createCopy();
        states[size_t(active)].removeChild(states[size_t(active)].getChildWithName("VARIANTS"), nullptr);
        Resources audio;
        for (int i = 0; i < count; ++i)
            if (i != active)
                collectAudio(states[size_t(i)], audio);
        internAudio(states[size_t(active)], audio);
    }
    int duplicate(const juce::String& label) {
        if (!occupied(active))
            return -1;
        for (int i = 0; i < count; ++i)
            if (!occupied(i)) {
                states[size_t(i)] = snapshot(active);
                names[size_t(i)] = label.trim().substring(0, 40);
                active = i;
                return i;
            }
        return -1;
    }
    juce::ValueTree encode() const {
        juce::ValueTree root("VARIANTS"), audio("RESOURCES");
        root.setProperty("version", 1, nullptr);
        root.setProperty("active", active, nullptr);
        Resources resources;
        for (int i = 0; i < count; ++i)
            if (occupied(i)) {
                juce::ValueTree entry("VARIANT");
                entry.setProperty("index", i, nullptr);
                entry.setProperty("name", name(i), nullptr);
                auto tree = snapshot(i);
                pack(tree, resources);
                entry.addChild(tree, -1, nullptr);
                root.addChild(entry, -1, nullptr);
            }
        for (const auto& [data, index] : resources) {
            juce::ValueTree item("RESOURCE");
            item.setProperty("index", index, nullptr);
            item.setProperty("data", data, nullptr);
            audio.addChild(item, -1, nullptr);
        }
        root.addChild(audio, -1, nullptr);
        return root;
    }
    static bool readResources(const juce::ValueTree& root, juce::StringArray& audio) {
        const auto nodes = root.getChildWithName("RESOURCES");
        const int size = nodes.getNumChildren();
        if (!nodes.isValid() || size > 4096)
            return false;
        std::vector<bool> used(size_t(size), false);
        for (int i = 0; i < size; ++i)
            audio.add({});
        for (const auto& node : nodes) {
            const auto index = node.getProperty("index");
            if (!node.hasType("RESOURCE") || !integer(index) || int(index) < 0 || int(index) >= size
                || used[size_t(int(index))] || node.getProperty("data").toString().isEmpty())
                return false;
            used[size_t(int(index))] = true;
            audio.set(int(index), node.getProperty("data").toString());
        }
        return true;
    }
    static bool decode(const juce::ValueTree& root, Bank& destination) {
        Bank next;
        if (!root.isValid()) {
            destination = std::move(next);
            return true;
        }
        next.active = int(root.getProperty("active", -1));
        if (!root.hasType("VARIANTS") || int(root.getProperty("version", 0)) != 1
            || !integer(root.getProperty("active")) || !validIndex(next.active)
            || root.getNumChildren() > count + 1)
            return false;
        juce::StringArray audio;
        if (!readResources(root, audio))
            return false;
        for (const auto& entry : root) {
            if (entry.hasType("RESOURCES")) {
                if (entry != root.getChildWithName("RESOURCES"))
                    return false;
                continue;
            }
            const auto index = entry.getProperty("index");
            if (!entry.hasType("VARIANT") || !integer(index) || !validIndex(int(index))
                || next.occupied(int(index)) || entry.getNumChildren() != 1
                || !entry.getChild(0).hasType("ANKS3"))
                return false;
            auto tree = entry.getChild(0).createCopy();
            if (!unpack(tree, audio))
                return false;
            next.states[size_t(int(index))] = tree;
            next.names[size_t(int(index))] = entry.getProperty("name").toString().substring(0, 40);
        }
        if (!next.occupied(0) || !next.occupied(next.active))
            return false;
        destination = std::move(next);
        return true;
    }
};
}
