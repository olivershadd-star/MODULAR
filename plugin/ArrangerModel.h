#pragma once
#include "VariantBank.h"
#include <set>
namespace modular_arranger {
inline constexpr int capacity = 128;
struct Block {
    juce::String uid = juce::Uuid{}.toString(), name;
    int variant = 0, pattern = 0, steps = 16, repeats = 1, colour = 0;
    bool operator==(const Block&) const = default;
    bool valid() const {
        return uid.isNotEmpty() && uid.length() <= 64 && name.length() <= 40
            && variant >= 0 && variant < modular_variants::count && pattern >= 0 && pattern < 16
            && steps >= 1 && steps <= 1024 && repeats >= 1 && repeats <= 64
            && colour >= 0 && colour < 8;
    }
    juce::ValueTree encode() const {
        juce::ValueTree tree("BLOCK");
        tree.setProperty("uid", uid, nullptr);
        tree.setProperty("name", name, nullptr);
        const std::pair<const char*, int> fields[] = {{"variant", variant}, {"pattern", pattern},
            {"steps", steps}, {"repeats", repeats}, {"colour", colour}};
        for (const auto& [key, value] : fields)
            tree.setProperty(key, value, nullptr);
        return tree;
    }
    static bool decode(const juce::ValueTree& tree, Block& result) {
        if (!tree.hasType("BLOCK") || tree.getNumChildren() != 0)
            return false;
        Block next;
        next.uid = tree.getProperty("uid").toString();
        next.name = tree.getProperty("name").toString();
        const std::pair<const char*, int*> fields[] = {{"variant", &next.variant},
            {"pattern", &next.pattern}, {"steps", &next.steps}, {"repeats", &next.repeats},
            {"colour", &next.colour}};
        for (const auto& [key, value] : fields) {
            if (!modular_variants::integer(tree.getProperty(key)))
                return false;
            *value = int(tree.getProperty(key));
        }
        if (!next.valid())
            return false;
        result = std::move(next);
        return true;
    }
};
struct Document {
    std::vector<Block> blocks;
    int selected = -1;
    bool operator==(const Document&) const = default;
    bool contains(int index) const { return index >= 0 && index < int(blocks.size()); }
    bool valid() const {
        if (blocks.size() > capacity || (selected != -1 && !contains(selected)))
            return false;
        std::set<juce::String> identities;
        for (const auto& block : blocks)
            if (!block.valid() || !identities.insert(block.uid).second)
                return false;
        return true;
    }
    int64_t startStep(int index) const {
        int64_t steps = 0;
        for (int i = 0; i < std::min(index, int(blocks.size())); ++i)
            steps += int64_t(blocks[size_t(i)].steps) * blocks[size_t(i)].repeats;
        return steps;
    }
    int64_t totalSteps() const { return startStep(int(blocks.size())); }
    bool move(int from, int to) {
        if (!contains(from) || !contains(to))
            return false;
        auto block = blocks[size_t(from)];
        blocks.erase(blocks.begin() + from);
        blocks.insert(blocks.begin() + to, std::move(block));
        selected = to;
        return true;
    }
    bool duplicate(int index) {
        if (!contains(index) || blocks.size() >= capacity)
            return false;
        auto block = blocks[size_t(index)];
        block.uid = juce::Uuid{}.toString();
        blocks.insert(blocks.begin() + index + 1, std::move(block));
        selected = index + 1;
        return true;
    }
    juce::ValueTree encode() const {
        juce::ValueTree tree("ARRANGER");
        tree.setProperty("version", 1, nullptr);
        tree.setProperty("selected", selected, nullptr);
        for (const auto& block : blocks)
            tree.addChild(block.encode(), -1, nullptr);
        return tree;
    }
    static bool decode(const juce::ValueTree& tree, Document& result) {
        Document next;
        if (!tree.isValid()) {
            result = std::move(next);
            return true;
        }
        if (!tree.hasType("ARRANGER") || int(tree.getProperty("version", 0)) != 1
            || !modular_variants::integer(tree.getProperty("selected"))
            || tree.getNumChildren() > capacity)
            return false;
        next.selected = int(tree.getProperty("selected"));
        for (const auto& child : tree) {
            Block block;
            if (!Block::decode(child, block))
                return false;
            next.blocks.push_back(std::move(block));
        }
        if (!next.valid())
            return false;
        result = std::move(next);
        return true;
    }
};
struct History {
    std::vector<Document> past, future;
    void commit(const Document& next, const Document& previous) {
        if (next == previous)
            return;
        if (past.size() == 32)
            past.erase(past.begin());
        past.push_back(previous);
        future.clear();
    }
    bool undo(Document& current) {
        if (past.empty())
            return false;
        future.push_back(current);
        current = std::move(past.back());
        past.pop_back();
        return true;
    }
    bool redo(Document& current) {
        if (future.empty())
            return false;
        past.push_back(current);
        current = std::move(future.back());
        future.pop_back();
        return true;
    }
};
}
