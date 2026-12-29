#pragma once
#include "RackTypes.h"
#include <array>
#include <algorithm>
namespace anks {
// Bounded delay for two parallel live paths. Storage is created off the audio thread.
class LiveAlignment {
    static constexpr int capacity = 65536;
    struct Path {
        std::array<Stereo, capacity> history{};
        int write = 0, delay = 0, previous = 0, fade = 128;
        Stereo next(Stereo value, int requested) {
            requested = std::clamp(requested, 0, capacity - 1);
            if (requested != delay) {
                previous = delay;
                delay = requested;
                fade = 0;
            }
            history[size_t(write)] = value;
            auto result = history[size_t((write + capacity - delay) % capacity)];
            if (fade < 128) {
                const auto old = history[size_t((write + capacity - previous) % capacity)];
                const double amount = ++fade / 128.;
                result = {old.left + (result.left - old.left) * amount,
                          old.right + (result.right - old.right) * amount};
            }
            write = (write + 1) % capacity;
            return result;
        }
    };
    std::array<Path, 2> paths;
public:
    Stereo next(int rack, Stereo value, int delay) {
        return paths[size_t(rack)].next(value, delay);
    }
};
} // namespace anks
