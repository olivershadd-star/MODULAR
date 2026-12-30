#pragma once
#include <algorithm>
#include <array>
#include <string>
#include <vector>

// Metadata only. Never read or mutated by the audio callback.
namespace modular_control {
inline std::vector<std::string> complementPage(const std::vector<std::string>& all,
                                              const std::vector<std::string>& visible, int page) {
    std::vector<std::string> remaining;
    for (const auto& id : all)
        if (std::find(visible.begin(), visible.end(), id) == visible.end()
            && std::find(remaining.begin(), remaining.end(), id) == remaining.end())
            remaining.push_back(id);
    if (page < 0 || size_t(page) >= (remaining.size() + 7) / 8)
        return {};
    const auto first = remaining.begin() + page * 8;
    return {first, first + std::min(size_t(8), size_t(remaining.end() - first))};
}
struct Instance {
    std::string uid;
    int type = -1;
};
struct Binding {
    bool enabled = false;
    std::string target;
    int page = 0;
};
struct SuiteModel {
    static constexpr int count = 10;
    std::array<Instance, count> instances{};
    std::array<Binding, count> bindings{};

    void update(int slot, int type, const std::string& uid) {
        if (slot < 0 || slot >= count || instances[size_t(slot)].type == type)
            return;
        renew(slot, type, uid);
    }
    void renew(int slot, int type, const std::string& uid) {
        instances[size_t(slot)] = {uid, type};
        bindings[size_t(slot)] = {};
    }
    int target(int control) const {
        if (control < 0 || control >= count || !bindings[size_t(control)].enabled)
            return -1;
        for (int i = 0; i < count; ++i)
            if (!bindings[size_t(control)].target.empty()
                && instances[size_t(i)].uid == bindings[size_t(control)].target)
                return i;
        return -1;
    }
    bool link(int control, int destination) {
        if (control < 0 || control >= count || destination < 0 || destination >= count
            || control == destination || instances[size_t(destination)].uid.empty())
            return false;
        auto& binding = bindings[size_t(control)];
        const auto& uid = instances[size_t(destination)].uid;
        if (binding.enabled && binding.target == uid)
            return true;
        int page = 0;
        while (std::any_of(bindings.begin(), bindings.end(), [&](const auto& other) {
            return &other != &binding && other.enabled && other.target == uid && other.page == page;
        }))
            ++page;
        if (page >= count)
            return false;
        binding = {true, uid, page};
        return true;
    }
};
} // namespace modular_control
