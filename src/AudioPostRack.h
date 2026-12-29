#pragma once
#include "Engine.h"
#include "PostRackSchema.h"
namespace anks {
struct PostRackSettings {
    bool enabled = false, reverse = false;
    RackParameters tone, fx;
};
// One prototype audio-track insert. Shared by file playback and live construction audition.
class AudioPostRack {
    RackModule left, right;
    FxRackDsp fx;
    bool enabled = false, reversed = false, first = true;
    double wet = 0, slew = 1, rate = 48000;
    int transition = 0, transitionLength = 1;
    Stereo last{}, from{};

public:
    void prepare(double sr) {
        rate = sr;
        slew = 1 - std::exp(-1 / (sr * .005));
        left.prepare(sr);
        right.prepare(sr, true);
        fx.prepare(sr, true);
        reset();
    }
    void reset() {
        left.reset();
        right.reset();
        fx.reset();
        wet = 0;
        first = true;
        transition = 0;
        last = {};
    }
    void configure(const PostRackSettings& p, double bpm, double ppq) {
        enabled = p.enabled;
        if (!active())
            return;
        if (!first && reversed != p.reverse) {
            transitionLength = std::max(1, int(rate * .003));
            transition = transitionLength;
            from = last;
        }
        reversed = p.reverse;
        left.configure(p.tone, 440, bpm, ppq, first);
        right.configure(p.tone, 440, bpm, ppq, first, true, &left);
        fx.configure(p.fx);
        first = false;
    }
    bool active() const { return enabled || wet > 1e-8; }
    Stereo next(Stereo x) {
        if (!active())
            return x;
        wet += slew * ((enabled ? 1. : 0.) - wet);
        if (!enabled && wet <= 1e-8) {
            reset();
            return x;
        }
        auto y = reversed ? fx.next(x) : x;
        y = {left.next(y.left), right.next(y.right)};
        if (!reversed)
            y = fx.next(y);
        if (transition > 0) {
            const double previous = double(transition--) / transitionLength;
            y.left += (from.left - y.left) * previous;
            y.right += (from.right - y.right) * previous;
        }
        last = y;
        return {x.left + (y.left - x.left) * wet, x.right + (y.right - x.right) * wet};
    }
};
} // namespace anks
