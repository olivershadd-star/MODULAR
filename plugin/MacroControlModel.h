#pragma once
#include <algorithm>
#include <cmath>
namespace modular_macro {
inline constexpr int banks = 4, perBank = 8, count = banks * perBank;
struct Pickup {
    bool caught = true, previousValid = false;
    float previous = 0;
    void reset() {
        caught = false;
        previousValid = false;
    }
    bool accept(float value, float target) {
        if (!std::isfinite(value) || !std::isfinite(target))
            return false;
        const bool crosses = previousValid && (previous - target) * (value - target) <= 0;
        caught |= std::abs(value - target) <= 1.f / 127 || crosses;
        previous = value;
        previousValid = true;
        return caught;
    }
};
} // namespace modular_macro
