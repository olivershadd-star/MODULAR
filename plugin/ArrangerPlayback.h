#pragma once
#include "ArrangerModel.h"
#include <cmath>
namespace modular_arranger {
struct Run {
    int variant = 0, pattern = 0, steps = 16;
    int64_t first = 0, end = 0;
};
struct Plan {
    double bpm = 120, rate = 48000;
    int64_t frames = 0;
    std::vector<int64_t> cues;
    std::vector<Run> runs;
    static bool build(const Document& doc, double bpm, double rate, Plan& result) {
        if (!doc.valid() || doc.blocks.empty() || !std::isfinite(bpm) || !std::isfinite(rate)
            || bpm < 20 || bpm > 400 || rate < 8000 || rate > 192000)
            return false;
        const double length = doc.totalSteps() * rate * 15. / bpm;
        if (length > rate * 600 || length > (256 * 1024 * 1024) / (2 * sizeof(float)))
            return false;
        Plan next;
        next.bpm = bpm;
        next.rate = rate;
        next.frames = std::llround(length);
        for (int i = 0; i < int(doc.blocks.size()); ++i) {
            const auto& b = doc.blocks[size_t(i)];
            const auto first = std::llround(doc.startStep(i) * rate * 15. / bpm);
            const auto end = std::llround((doc.startStep(i) + int64_t(b.steps) * b.repeats)
                                          * rate * 15. / bpm);
            next.cues.push_back(first);
            if (!next.runs.empty() && next.runs.back().variant == b.variant
                && next.runs.back().pattern == b.pattern && next.runs.back().steps == b.steps)
                next.runs.back().end = end;
            else
                next.runs.push_back({b.variant, b.pattern, b.steps, first, end});
        }
        next.cues.push_back(next.frames);
        result = std::move(next);
        return true;
    }
};
inline bool sameSound(const Document& a, const Document& b) {
    if (a.blocks.size() != b.blocks.size())
        return false;
    for (size_t i = 0; i < a.blocks.size(); ++i) {
        const auto& x = a.blocks[i];
        const auto& y = b.blocks[i];
        if (x.variant != y.variant || x.pattern != y.pattern || x.steps != y.steps
            || x.repeats != y.repeats)
            return false;
    }
    return true;
}
struct Prepared {
    Plan plan;
    Document document;
    std::array<std::vector<float>, 2> channels;
};
struct Cursor {
    int64_t position = 0, first = 0, end = 0, age = 0;
    int fade = 1, remaining = -1;
    bool running = false, loop = false;
    void start(int64_t length, int64_t from, int64_t to, bool repeat, int ramp) {
        first = std::clamp(from, int64_t(0), length);
        end = std::clamp(to, first, length);
        position = first;
        age = 0;
        fade = std::max(1, ramp);
        remaining = -1;
        loop = repeat;
        running = first < end;
    }
    void stop() {
        if (remaining < 0)
            remaining = fade;
    }
    float gain() const {
        const double head = std::min(1., double(age) / fade);
        const double tail = std::min(1., double(end - position - 1) / fade);
        const double release = remaining < 0 ? 1. : double(remaining) / fade;
        return float(std::max(0., std::min({head, tail, release})));
    }
    void advance() {
        if (!running)
            return;
        ++position;
        ++age;
        if (remaining >= 0 && --remaining <= 0)
            running = false;
        if (position >= end) {
            if (loop && remaining < 0) {
                position = first;
                age = 0;
            } else
                running = false;
        }
    }
};
}
