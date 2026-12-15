#include "RackGenerators.h"
#include <bit>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>

// Frozen DSP from Modular 1.7.0. Keep this reference independent of the modern
// implementation: old projects must reproduce the same double sample stream.
namespace frozen17 {
struct FmParameters {
    bool enabled = false;
    double ratio = 2, index = 2, feedback = 0, modAttack = .005, modDecay = .6, modSustain = 0,
           modRelease = .3, velocity = .5, ampDecay = .5, ampSustain = 1;
};
// Two sine operators, phase modulation, one-sample modulator feedback.
// Fixed 2x synthesis followed by a 63-tap Blackman lowpass decimator.
class FmSource {
    static constexpr double tau = 6.28318530717958647692;
    struct Envelope {
        double value = 0, attack = 1, decay = .001, sustain = 0, sustainTarget = 0, sustainStep = .001,
               release = .001;
        int stage = 1;
        double cachedRate = -1, cachedAttack = -1, cachedDecay = -1, cachedRelease = -1;
        void configure(double sr, double a, double d, double s, double r, bool first) {
            bool rateChanged = sr != cachedRate;
            if (rateChanged)
                sustainStep = 1 - std::exp(-1 / (sr * .005));
            if (rateChanged || a != cachedAttack)
                attack = a <= 0 ? 1 : 1 / (sr * a);
            if (rateChanged || d != cachedDecay)
                decay = 1 - std::exp(-6.907755 / (sr * std::max(.005, d)));
            sustainTarget = std::clamp(s, 0., 1.);
            if (first)
                sustain = sustainTarget;
            if (rateChanged || r != cachedRelease)
                release = std::exp(-11.512925 / (sr * std::max(.005, r)));
            cachedRate = sr;
            cachedAttack = a;
            cachedDecay = d;
            cachedRelease = r;
        }

        void reset() {
            value = 0;
            stage = 1;
        }
        double next(bool held) {
            sustain += sustainStep * (sustainTarget - sustain);
            if (!held)
                stage = 4;
            if (stage == 1) {
                value = std::min(1., value + attack);
                if (value >= 1)
                    stage = 2;
            } else if (stage == 2) {
                value += (sustain - value) * decay;
                if (std::abs(value - sustain) < 1e-6)
                    stage = 3;
            } else if (stage == 3)
                value = sustain;
            else
                value *= release;
            return value;
        }
    } modEnvelope, ampEnvelope;
    std::array<double, 63> history{}, kernel{};
    double rate = 96000, slew = .001, carrier = 0, modulator = 0, lastMod = 0, hz = 440, ratio = 2, index = 2,
           feedback = 0, ratioTarget = 2, indexTarget = 2, feedbackTarget = 0;
    int write = 0;
    static double wrap(double phase) { return phase - tau * std::floor(phase / tau); }

public:
    void prepare(double sr) {
        rate = sr * 2;
        slew = 1 - std::exp(-1 / (rate * .01));
        double sum = 0;
        for (int k = 0; k < 63; ++k) {
            int m = k - 31;
            double sinc = m ? std::sin(tau * .225 * m) / (3.14159265358979323846 * m) : .45;
            double window = .42 - .5 * std::cos(tau * k / 62) + .08 * std::cos(2 * tau * k / 62);
            kernel[size_t(k)] = sinc * window;
            sum += kernel[size_t(k)];
        }
        for (auto& v : kernel)
            v /= sum;
        reset();
    }
    void reset() {
        carrier = modulator = lastMod = 0;
        write = 0;
        history.fill(0);
        modEnvelope.reset();
        ampEnvelope.reset();
    }
    void configure(double frequency, const FmParameters& p, double attack, double release, double velocity,
                   bool first = false) {
        hz = std::clamp(frequency, 0., rate * .45);
        ratioTarget = std::clamp(p.ratio, .125, 16.);
        indexTarget = std::clamp(p.index, 0., 12.) *
                      (1 - std::clamp(p.velocity, 0., 1.) * (1 - std::clamp(velocity, 0., 1.)));
        feedbackTarget = std::clamp(p.feedback, 0., .95);
        modEnvelope.configure(rate, p.modAttack, p.modDecay, p.modSustain, p.modRelease, first);
        ampEnvelope.configure(rate, attack, p.ampDecay, p.ampSustain, release, first);
        if (first) {
            ratio = ratioTarget;
            index = indexTarget;
            feedback = feedbackTarget;
        }
    }
    double next(bool held, double external = 0, bool useExternal = false) {
        for (int sub = 0; sub < 2; ++sub) {
            ratio += slew * (ratioTarget - ratio);
            index += slew * (indexTarget - index);
            feedback += slew * (feedbackTarget - feedback);
            double mod = std::sin(modulator + feedback * 3.14159265358979323846 * lastMod);
            lastMod = mod;
            double y = .25 *
                       std::sin(carrier + index * modEnvelope.next(held) * (useExternal ? external : mod)) *
                       ampEnvelope.next(held);
            history[size_t(write)] = y;
            if (++write == 63)
                write = 0;
            carrier = wrap(carrier + tau * hz / rate);
            modulator = wrap(modulator + tau * std::min(hz * ratio, rate * .45) / rate);
        }
        double out = 0;
        for (int k = 0; k < 63; ++k) {
            int at = write - 1 - k;
            if (at < 0)
                at += 63;
            out += kernel[size_t(k)] * history[size_t(at)];
        }
        return out;
    }
};
} // namespace frozen17
namespace frozen17 {
using anks::RackParameters;
using anks::Stereo;
// Four native frames, octave-bandlimited Fourier tables. Built once outside audio.
class NativeWavetable {
    static constexpr int size = 1024, bands = 8, frames = 4;
    std::array<std::array<std::array<float, size + 1>, frames>, bands> data{};

public:
    NativeWavetable() {
        for (int b = 0; b < bands; ++b)
            for (int f = 0; f < frames; ++f) {
                int limit = std::max(1, 128 >> b);
                for (int i = 0; i <= size; ++i) {
                    double phase = 6.283185307179586 * i / size, y = 0;
                    for (int h = 1; h <= limit; ++h) {
                        double a = f == 0   ? (h == 1 ? 1. : 0.)
                                   : f == 1 ? (h % 2 ? ((h % 4 == 1 ? 1. : -1.) / (h * double(h))) : 0.)
                                   : f == 2 ? ((h % 2 ? 1. : -1.) / h)
                                            : (h % 2 ? 1. / h : 0.);
                        y += a * std::sin(phase * h);
                    }
                    data[size_t(b)][size_t(f)][size_t(i)] = float(y * (f == 0   ? 1
                                                                       : f == 1 ? .810569469
                                                                       : f == 2 ? .636619772
                                                                                : 1.273239545));
                }
            }
    }
    static const NativeWavetable& shared() {
        static const NativeWavetable table;
        return table;
    }
    double read(double phase, double position, double frequency, double rate) const {
        int band = 0;
        while (band < bands - 1 && frequency * (128 >> band) > rate * .45)
            ++band;
        double p = phase - std::floor(phase), x = p * size, pos = std::clamp(position, 0., 1.) * 3;
        int frame = std::min(2, int(pos)), i = int(x);
        double t = pos - frame;
        const auto& a = data[size_t(band)][size_t(frame)];
        const auto& b = data[size_t(band)][size_t(frame + 1)];
        double ya = a[size_t(i)] + (a[size_t(i + 1)] - a[size_t(i)]) * (x - i),
               yb = b[size_t(i)] + (b[size_t(i + 1)] - b[size_t(i)]) * (x - i);
        return ya + t * (yb - ya);
    }
};
// A single processor design, two channel states. Input drives phase modulation;
// no input connection uses internal operators/tables. Silence is never a mode switch.
class RackGenerator {
    struct Channel {
        FmSource fm;
        double phase = 0, amplitude = 0, low = 0;
    };
    std::array<Channel, 2> channels;
    const NativeWavetable* table = nullptr;
    RackParameters params;
    double rate = 48000, slew = .002, hz = 220, index = 2, morph = 0, depth = 0, lfo = 0, increment = 0,
           targetIncrement = 0, color = .5, colorTarget = .5, mix = 1, level = 1, levelTarget = 1, wet = 1,
           envelope = 0;

public:
    void prepare(double sr) {
        rate = sr;
        slew = 1 - std::exp(-1 / (sr * .01));
        table = &NativeWavetable::shared();
        for (auto& c : channels)
            c.fm.prepare(sr);
        reset();
    }
    void reset() {
        for (auto& c : channels) {
            c.fm.reset();
            c.phase = c.amplitude = c.low = 0;
        }
        lfo = 0;
        envelope = 0;
    }
    void setEnvelope(double value) { envelope = value; }
    void configure(const RackParameters& p, double frequency, bool first) {
        if (p.type != params.type || p.inputConnected != params.inputConnected) {
            reset();
            first = true;
        }
        params = p;
        hz = std::clamp(frequency * std::exp2(p.genTune / 12), 1., rate * .4);
        targetIncrement = hz / rate;
        colorTarget = 1 - std::exp(-6.283185307179586 * std::clamp(p.wtColor, 30., rate * .45) / rate);
        levelTarget = std::pow(10., p.level / 20);
        if (p.type == 14) {
            FmParameters f;
            f.ratio = p.genRatio;
            f.index = p.genIndex;
            f.feedback = p.genFeedback;
            f.modDecay = p.genDecay;
            f.modSustain = p.genSustain;
            f.velocity = 0;
            for (auto& c : channels)
                c.fm.configure(hz, f, 0, .01, 1, first);
        }
        if (first) {
            index = p.genIndex;
            morph = p.wtPosition;
            depth = p.wtDepth;
            increment = targetIncrement;
            color = colorTarget;
            mix = p.mix;
            level = levelTarget;
            wet = p.on ? 1 : 0;
        }
    }
    Stereo next(Stereo input) {
        if (!params.on && wet < 1e-7) {
            wet = 0;
            return input;
        }
        wet += slew * ((params.on ? 1. : 0.) - wet);
        index += slew * (params.genIndex - index);
        morph += slew * (params.wtPosition - morph);
        depth += slew * (params.wtDepth - depth);
        increment += slew * (targetIncrement - increment);
        color += slew * (colorTarget - color);
        mix += slew * (params.mix - mix);
        level += slew * (levelTarget - level);
        lfo += params.wtRate / rate;
        lfo -= std::floor(lfo);
        double position = std::clamp(morph + depth * .5 * std::sin(6.283185307179586 * lfo), 0., 1.);
        Stereo out;
        double monoSource = 0;
        for (size_t i = 0; i < 2; ++i) {
            auto& c = channels[i];
            double x = i ? input.right : input.left;
            double amplitude;
            if (params.inputConnected) {
                double a = std::min(4., std::abs(x));
                c.amplitude += (a > c.amplitude ? .05 : .002) * (a - c.amplitude);
                if (a == 0 && c.amplitude < 1e-10)
                    c.amplitude = 0;
                amplitude = c.amplitude * 1.41421356237;
            } else
                amplitude = envelope;
            double y;
            if (!params.inputConnected && i == 1)
                y = monoSource;
            else if (params.type == 14)
                y = c.fm.next(true, std::clamp(x, -4., 4.), params.inputConnected) * 4;
            else {
                double phase =
                    c.phase + (params.inputConnected ? std::clamp(x, -4., 4.) * index / 6.283185307179586
                                                     : .03 * index * std::sin(6.283185307179586 * c.phase));
                y = table->read(phase, position, hz, rate);
                c.phase += increment;
                c.phase -= std::floor(c.phase);
                c.low += color * (y - c.low);
                y = c.low;
            }
            if (!params.inputConnected && i == 0)
                monoSource = y;
            y *= amplitude * (params.inputConnected ? 1. : .25);
            double result = std::clamp(x + wet * (level * (x + mix * (y - x)) - x), -16., 16.);
            if (i)
                out.right = result;
            else
                out.left = result;
        }
        return out;
    }
};
} // namespace frozen17

namespace {
constexpr double tau = 6.28318530717958647692;
void check(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
bool identical(double a, double b) {
    return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b);
}
anks::Stereo inputAt(int n, double sr) {
    return {.17 * std::sin(tau * 231 * n / sr) + .06 * std::sin(tau * 7403 * n / sr),
            .13 * std::sin(tau * 327 * n / sr) + .04 * std::cos(tau * 6101 * n / sr)};
}
anks::RackParameters parameters(bool source = false) {
    anks::RackParameters p;
    p.type = 14;
    p.modernDsp = true;
    p.inputConnected = !source;
    p.mix = 1;
    p.genIndex = 3.2;
    p.genRatio = 2.3;
    p.genFeedback = .27;
    p.genDecay = .17;
    p.genSustain = .62;
    return p;
}
std::vector<double> render(anks::RackParameters p, double sr = 48000) {
    anks::RackGenerator g;
    g.prepare(sr);
    g.configure(p, 220, true);
    g.setEnvelope(.8);
    std::vector<double> out;
    out.reserve(16384);
    for (int n = 0; n < 16384; ++n) {
        auto y = g.next(p.inputConnected ? inputAt(n, sr) : anks::Stereo{});
        check(std::isfinite(y.left) && std::isfinite(y.right), "nonfinite modern FM");
        check(std::abs(y.left) <= 16 && std::abs(y.right) <= 16, "unsafe modern FM output");
        out.push_back(y.left);
    }
    return out;
}
double distance(const std::vector<double>& a, const std::vector<double>& b) {
    double sum = 0;
    for (size_t n = 0; n < a.size(); ++n)
        sum += std::abs(a[n] - b[n]);
    return sum / a.size();
}
void legacySourceReference() {
    for (double sr : {44100., 48000., 96000.})
        for (bool external : {false, true})
            for (bool optimized : {false, true}) {
                if (optimized && !external)
                    continue;
                anks::FmSource actual;
                frozen17::FmSource reference;
                actual.prepare(sr);
                reference.prepare(sr);
                anks::FmParameters p;
                p.ratio = 1.7;
                p.index = 3.2;
                p.feedback = .8;
                p.modAttack = .003;
                p.modDecay = .11;
                p.modSustain = .41;
                p.modRelease = .08;
                p.ampDecay = .14;
                p.ampSustain = .7;
                p.velocity = .63;
                auto configure = [&](bool first) {
                    frozen17::FmParameters old;
                    old.ratio = p.ratio;
                    old.index = p.index;
                    old.feedback = p.feedback;
                    old.modAttack = p.modAttack;
                    old.modDecay = p.modDecay;
                    old.modSustain = p.modSustain;
                    old.modRelease = p.modRelease;
                    old.ampDecay = p.ampDecay;
                    old.ampSustain = p.ampSustain;
                    old.velocity = p.velocity;
                    actual.configure(333, p, .002, .07, .83, first, optimized);
                    reference.configure(333, old, .002, .07, .83, first);
                };
                configure(true);
                for (int n = 0; n < 12000; ++n) {
                    if (n == 2500) {
                        p.ratio = 7.1;
                        p.feedback = .17;
                        p.index = 6.7;
                        p.modSustain = .8;
                        configure(false);
                    }
                    if (n == 8000) {
                        actual.reset();
                        reference.reset();
                        configure(true);
                    }
                    double x = inputAt(n, sr).left;
                    bool held = n < 6300 || n >= 8000;
                    check(identical(actual.next(held, x, external), reference.next(held, x, external)),
                          "FM source differs from frozen 1.7 DSP");
                }
            }
}
void legacyRackReference() {
    for (double sr : {44100., 48000., 96000.})
        for (int type : {14, 15})
            for (bool connected : {false, true}) {
                auto p = parameters(!connected);
                p.modernDsp = false;
                p.type = type;
                p.mix = .63;
                p.level = -1.3;
                p.wtPosition = .32;
                p.wtRate = 1.3;
                p.wtDepth = .2;
                p.wtColor = 4100;
                anks::RackGenerator actual;
                frozen17::RackGenerator reference;
                actual.prepare(sr);
                reference.prepare(sr);
                actual.configure(p, 237, true);
                reference.configure(p, 237, true);
                for (int n = 0; n < 10000; ++n) {
                    if (n == 1800 || n == 4200 || n == 6200) {
                        p.genIndex = 5.1;
                        p.genRatio = 3.7;
                        p.genFeedback = .52;
                        p.genDecay = .4;
                        p.genSustain = .25;
                        p.genTune = 7;
                        p.mix = .42;
                        p.wtPosition = .71;
                        p.wtDepth = .38;
                        p.wtColor = 7000;
                        p.on = n != 4200;
                        p.fmInputGain = 29;
                        p.fmInputTone = 90;
                        actual.configure(p, 311, false);
                        reference.configure(p, 311, false);
                    }
                    if (n == 8000) {
                        actual.reset();
                        reference.reset();
                        actual.configure(p, 311, true);
                        reference.configure(p, 311, true);
                    }
                    actual.setEnvelope(.7);
                    reference.setEnvelope(.7);
                    auto in = connected ? inputAt(n, sr) : anks::Stereo{};
                    auto a = actual.next(in), b = reference.next(in);
                    check(identical(a.left, b.left) && identical(a.right, b.right),
                          "legacy rack differs from frozen 1.7 DSP");
                }
            }
}
void controlActivity() {
    auto p = parameters();
    auto base = render(p);
    auto q = p;
    q.fmInputGain = -12;
    check(distance(base, render(q)) > .01, "FM input gain inactive");
    q = p;
    q.fmInputTone = 650;
    check(distance(base, render(q)) > .005, "FM input tone inactive");
    q = p;
    q.genIndex = .4;
    check(distance(base, render(q)) > .01, "FM input index inactive");
    q = p;
    q.genTune = 7;
    check(distance(base, render(q)) > .01, "FM input tune inactive");
    q = p;
    q.genDecay = .01;
    check(distance(base, render(q)) > .001, "FM input decay inactive");
    q = p;
    q.genSustain = .1;
    check(distance(base, render(q)) > .01, "FM input sustain inactive");
    // The two internal-operator controls belong to source mode only.
    q = p;
    q.genRatio = 7;
    q.genFeedback = .93;
    check(distance(base, render(q)) == 0, "source controls affect external modulation");
    p = parameters(true);
    base = render(p);
    q = p;
    q.genRatio = 5.7;
    check(distance(base, render(q)) > .01, "FM source ratio inactive");
    q = p;
    q.genFeedback = .85;
    check(distance(base, render(q)) > .01, "FM source feedback inactive");
    q = p;
    q.modernDsp = false;
    check(distance(base, render(q)) == 0, "modern FM source changed legacy sound");
    // A neutral modern input retains the existing FM tone and filter timing.
    p = parameters();
    q = p;
    q.modernDsp = false;
    check(distance(render(p), render(q)) == 0, "neutral modern FM input changed legacy sound");
}
void dryStereoSilenceReset() {
    for (double sr : {44100., 48000., 96000.}) {
        auto p = parameters();
        p.fmInputGain = 12;
        p.fmInputTone = 800;
        anks::RackGenerator g;
        g.prepare(sr);
        g.configure(p, 220, true);
        for (int n = 0; n < 4096; ++n) {
            auto y = g.next({});
            check(y.left == 0 && y.right == 0, "silent input invented a generator");
        }
        for (int n = 0; n < 12000; ++n) {
            auto x = inputAt(n, sr);
            auto y = g.next({x.left, 0});
            check(y.right == 0, "FM input leaked between stereo channels");
        }
        for (int n = 0; n < 32768; ++n)
            g.next({});
        check(g.next({}).left == 0, "FM input does not settle on silence");
        // Each channel produces the same stream when driven by the same signal.
        anks::RackGenerator a, b;
        a.prepare(sr);
        b.prepare(sr);
        a.configure(p, 220, true);
        b.configure(p, 220, true);
        for (int n = 0; n < 12000; ++n) {
            auto x = inputAt(n, sr);
            auto y = a.next(x), z = b.next({x.right, x.left});
            check(identical(y.left, z.right) && identical(y.right, z.left),
                  "FM channels are not independent");
        }
        p.mix = 0;
        g.reset();
        g.configure(p, 220, true);
        for (int n = 0; n < 4096; ++n) {
            auto x = inputAt(n, sr), y = g.next(x);
            check(identical(x.left, y.left) && identical(x.right, y.right), "FM zero mix changes dry signal");
        }
        p.on = false;
        g.configure(p, 220, false);
        for (int n = 0; n < 20000; ++n)
            g.next(inputAt(n, sr));
        auto bypass = g.next({.123, -.25});
        check(bypass.left == .123 && bypass.right == -.25, "FM bypass not transparent");
        p.on = true;
        p.mix = 1;
        g.reset();
        g.configure(p, 220, true);
        anks::RackGenerator fresh;
        fresh.prepare(sr);
        fresh.configure(p, 220, true);
        for (int n = 0; n < 10000; ++n) {
            auto x = inputAt(n, sr), y = g.next(x), z = fresh.next(x);
            check(identical(y.left, z.left) && identical(y.right, z.right),
                  "FM reset differs from fresh state");
        }
    }
}
void smoothingAndBounds() {
    auto p = parameters();
    anks::RackGenerator g;
    g.prepare(48000);
    g.configure(p, 220, true);
    for (int n = 0; n < 18000; ++n) {
        if (n % 1000 == 0) {
            p.fmInputGain = n % 2000 == 0 ? 48 : -48;
            p.fmInputTone = n % 2000 == 0 ? 30 : 18000;
            g.configure(p, 220, false);
        }
        auto y = g.next(inputAt(n, 48000));
        check(std::isfinite(y.left) && std::isfinite(y.right) && std::abs(y.left) <= 16 &&
                  std::abs(y.right) <= 16,
              "FM input automation unsafe");
    }
    // Both controls must also update after an ordinary block reconfiguration.
    for (bool gain : {false, true}) {
        p = parameters();
        anks::RackGenerator automated, unchanged;
        automated.prepare(48000);
        unchanged.prepare(48000);
        automated.configure(p, 220, true);
        unchanged.configure(p, 220, true);
        double difference = 0;
        for (int n = 0; n < 10000; ++n) {
            if (n == 2000) {
                if (gain)
                    p.fmInputGain = -12;
                else
                    p.fmInputTone = 650;
                automated.configure(p, 220, false);
            }
            auto in = inputAt(n, 48000);
            auto a = automated.next(in), b = unchanged.next(in);
            if (n < 2000)
                check(identical(a.left, b.left), "FM histories differ before automation");
            else
                difference += std::abs(a.left - b.left);
        }
        check(difference > 20, "live FM gain/tone automation inactive");
    }
}
} // namespace
int main() {
    legacySourceReference();
    legacyRackReference();
    controlActivity();
    dryStereoSilenceReset();
    smoothingAndBounds();
    std::cout
        << "PASS: frozen 1.7 FM/rack equality at 3 rates; modern input gain/tone/index/tune/envelopes, source ratio/feedback, dry/stereo/silence/reset and bounds.\n";
}
