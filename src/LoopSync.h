#pragma once
#include "Engine.h"
namespace anks::performance {
// 1.15.2 : 16 pistes de boucles (6 avant).
inline constexpr int loopLanes = 16;
// Fixed-memory, stereo-linked WSOLA. Only the global accompaniment readers use it.
// Grain read speed always follows the source sample rate, preserving pitch.
class SyncLoop {
    const Sample* source = nullptr;
    double rate = 48000, step = 1, beats = 4, startA = 0, startB = 0, nativeBlend = 1;
    int hop = 960, age = 0, search = 576;
    bool ready = false, prepared = false;
    double preparedStart = 0, preparedBpm = 0;
    int preparationPhase = 0;
    const double* window = nullptr;
    std::array<double, 64> reference{};
    double refEnergy = 0;
    static double wrap(double p, double length) {
        double x = p - std::floor(p / length) * length;
        return x < 0 || x >= length ? 0 : x;
    }
    static double read(const std::vector<float>& v, double pos) {
        double p = wrap(pos, double(v.size()));
        size_t i = size_t(p), j = i + 1 == v.size() ? 0 : i + 1;
        return v[i] + (v[j] - v[i]) * (p - double(i));
    }
    Stereo at(double p) const {
        if (source->left.size() == source->mono.size() && source->right.size() == source->mono.size())
            return {read(source->left, p), read(source->right, p)};
        double x = read(source->mono, p);
        return {x, x};
    }
    double align(double expected, double old) {
        const auto& mono = source->left.size() == source->mono.size() ? source->left : source->mono;
        double mean = 0;
        for (int n = 0; n < 64; ++n) {
            reference[size_t(n)] = read(mono, old + (double(n) * hop / 64) * step);
            mean += reference[size_t(n)] / 64;
        }
        refEnergy = 0;
        for (auto& v : reference) {
            v -= mean;
            refEnergy += v * v;
        }
        if (refEnergy < 1e-10)
            return expected;
        auto score = [&](int offset) {
            double sum = 0, squares = 0, dot = 0;
            for (int n = 0; n < 64; ++n) {
                double v = read(mono, expected + (offset + double(n) * hop / 64) * step);
                sum += v;
                squares += v * v;
                dot += reference[size_t(n)] * v;
            }
            double variance = std::max(0., squares - sum * sum / 64);
            return dot / std::sqrt(refEnergy * variance + 1e-24) -
                   .002 * std::abs(offset) / std::max(1, search);
        };
        int stride = std::max(4, int(rate * .0005)), best = 0;
        double bestScore = score(0);
        for (int offset = -search; offset <= search; offset += stride) {
            double s = score(offset);
            if (s > bestScore) {
                bestScore = s;
                best = offset;
            }
        }
        const int coarse = best;
        for (int offset = std::max(-search, coarse - stride); offset <= std::min(search, coarse + stride);
             ++offset) {
            double s = score(offset);
            if (s > bestScore) {
                bestScore = s;
                best = offset;
            }
        }
        return expected + best * step;
    }

public:
    void prepare(double sr, const double* shape = nullptr, int phase = 0) {
        window = shape;
        rate = sr;
        hop = std::max(64, int(sr * .02));
        search = std::max(16, int(sr * .012));
        preparationPhase = std::clamp(phase, 0, hop - 1);
        reset();
    }
    void reset() {
        ready = prepared = false;
        age = 0;
        nativeBlend = 1;
        startA = startB = 0;
    }
    void set(const Sample* s, double musicalBeats) {
        if (s != source || beats != musicalBeats) {
            source = s;
            beats = musicalBeats;
            reset();
        }
        step = source ? source->rate / rate : 1;
    }
    Stereo next(double beat, double bpm) {
        if (!source || source->mono.empty())
            return {};
        const double count = double(source->mono.size());
        const double expected = wrap(beat / std::max(.0001, beats), 1.) * count;
        const double speed =
            bpm * count /
            (60 * std::max(.0001, beats) *
             source->rate); // Allow the half-frame rounding of a musical bounce without invoking WSOLA.
        bool native = std::abs(speed - 1) <= std::max(1e-8, std::min(1e-5, .51 / count));
        if (native && nativeBlend >= 1 - 1e-7) {
            nativeBlend = 1;
            ready = false;
            return at(expected);
        }
        if (!ready) {
            startA = expected - hop * step;
            startB = expected;
            age = 0;
            prepared = false;
            ready = true;
        }
        if (age >= hop) {
            startA = startB;
            age = 0;
            startB = prepared && std::abs(preparedBpm - bpm) < 1e-10 ? preparedStart : expected;
            prepared = false;
        }
        // Calculate the next alignment ahead of time; six lanes use different work phases,
        // while their audio grain boundaries and musical positions stay identical.
        if (age == preparationPhase) {
            double nextBeat = beat + (hop - age) * bpm / (60 * rate);
            double future = wrap(nextBeat / std::max(.0001, beats), 1.) * count;
            preparedStart = align(future, startB + hop * step);
            preparedBpm = bpm;
            prepared = true;
        }
        double w = window ? window[age] : .5 - .5 * std::cos(3.14159265358979323846 * age / hop);
        auto a = at(startA + (hop + age) * step), b = at(startB + age * step);
        Stereo wet{a.left * (1 - w) + b.left * w, a.right * (1 - w) + b.right * w};
        ++age;
        double move = 1 / std::max(1., rate * .01);
        nativeBlend = std::clamp(nativeBlend + (native ? move : -move), 0., 1.);
        if (nativeBlend == 0)
            return wet;
        auto dry = at(expected);
        return {wet.left + (dry.left - wet.left) * nativeBlend,
                wet.right + (dry.right - wet.right) * nativeBlend};
    }
};
inline double inferLoopBeats(const Sample& s, double bpm) {
    if (!std::isfinite(bpm))
        bpm = 120;
    double estimate = s.mono.size() / s.rate * std::clamp(bpm, 20., 400.) / 60;
    double value = 1;
    while (value < 128 && estimate > value * 1.5)
        value *= 2;
    return value;
}
struct Loop {
    const Sample* sample = nullptr;
    bool mute = false, solo = false, wasAudible = false;
    // 1.15.2 : Play / Stop. armed = le bouton ; live = la piste joue. Un Play attend le debut du cycle
    // suivant de la boucle (son « 1 ») ; un Stop coupe tout de suite (avec le fondu habituel).
    bool armed = true, live = true;
    // 1.16.2 : volume de la piste (gain, 1 = 0 dB).
    double level = 1, pan = 0, panNow = 0, peak = 0;
    double cycle = 0;
    double gain = 0, beats = 0, offset = 0;
    SyncLoop sync;
};
class Loops {
    std::array<Loop, loopLanes> lanes{};
    std::vector<double> window;
    double rate = 48000, beat = 0, bpm = 120, pendingBeat = 0, fade = .002;
    bool running = false, previousPlay = false, hasSamples = false, pending = false;

    // Une piste remise sur Play repart au debut du cycle suivant de sa boucle.
    void waitForCycle(Loop& l) const {
        const double cycle = std::floor((beat - l.offset) / std::max(.0001, l.beats));
        if (l.armed && !l.live && cycle != l.cycle)
            l.live = true;
        l.cycle = cycle;
    }

public:
    void prepare(double sr) {
        rate = sr;
        fade = 1 - std::exp(-1 / (sr * .01));
        int hop = std::max(64, int(sr * .02));
        window.resize(size_t(hop));
        for (int n = 0; n < hop; ++n)
            window[size_t(n)] = .5 - .5 * std::cos(3.14159265358979323846 * n / hop);
        for (size_t i = 0; i < lanes.size(); ++i)
            lanes[i].sync.prepare(sr, window.data(), int(i) * hop / loopLanes);
        reset();
    }
    void reset() {
        beat = pendingBeat = 0;
        running = previousPlay = pending = false;
        for (auto& l : lanes) {
            l.gain = 0;
            l.panNow = l.pan;
            l.peak = 0;
            l.wasAudible = false;
            l.sync.reset();
        }
    }
    double peak(int id) const { return lanes[size_t(id)].peak; }
    void clock(double tempo, double position) {
        for (auto& lane : lanes)
            lane.peak = 0;
        if (std::isfinite(tempo))
            bpm = std::clamp(tempo, 20., 400.);
        if (std::isfinite(position)) {
            pendingBeat = std::max(0., position);
            pending = true;
        }
    }
    void set(int id, const Sample* s, bool mute, bool solo, double beats = 0, double offset = 0,
             bool play = true, double level = 1, double pan = 0) {
        auto& l = lanes[size_t(id)];
        l.level = std::max(0., level);
        l.pan = std::clamp(pan, -1., 1.);
        if (!play)
            l.live = false;
        else if (!l.armed && !running)
            l.live = true;
        l.armed = play;
        double count = beats > 0 ? beats : s ? double(s->mono.size()) / s->rate * 2 : 4;
        if (l.sample != s || l.beats != count || l.offset != offset) {
            l.gain = 0;
            l.wasAudible = false;
        }
        l.sample = s;
        l.mute = mute;
        l.solo = solo;
        l.beats = count;
        l.offset = offset;
        l.sync.set(s, l.beats);
        hasSamples = false;
        for (auto& v : lanes)
            hasSamples |= v.sample != nullptr;
    }
    Stereo next(bool play) {
        if (play && !previousPlay) {
            beat = pending ? pendingBeat : 0;
            running = true;
            for (auto& l : lanes) {
                l.sync.reset();
                l.live = l.armed;
            }
        }
        if (pending) {
            if (play)
                beat = pendingBeat;
            pending = false;
        }
        previousPlay = play;
        if (!hasSamples) {
            if (play)
                beat += bpm / (60 * rate);
            else {
                beat = 0;
                running = false;
            }
            return {};
        }
        if (!play && !running)
            return {};
        bool any = false;
        for (auto& l : lanes)
            any |= l.solo && l.sample;
        Stereo out;
        for (auto& l : lanes) {
            waitForCycle(l);
            bool audible = play && l.live && l.sample && !l.mute && (!any || l.solo);
            if (audible && !l.wasAudible && l.gain < 1e-5)
                l.sync.reset();
            l.wasAudible = audible;
            l.gain += fade * ((audible ? l.level : 0.) - l.gain);
            if (l.sample && l.gain > 1e-8) {
                auto y = l.sync.next(beat - l.offset, bpm);
                l.panNow += fade * (l.pan - l.panNow);
                const double left = y.left * l.gain * (l.panNow > 0 ? 1 - l.panNow : 1);
                const double right = y.right * l.gain * (l.panNow < 0 ? 1 + l.panNow : 1);
                l.peak = std::max({l.peak, std::abs(left), std::abs(right)});
                out.left += left;
                out.right += right;
            }
        }
        beat += bpm / (60 * rate);
        if (!play) {
            bool silent = true;
            for (auto& l : lanes)
                silent &= l.gain < 1e-7;
            if (silent) {
                running = false;
                beat = 0;
            }
        }
        return out;
    }
};
} // namespace anks::performance
