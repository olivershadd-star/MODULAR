#include "Engine.h"
#include <atomic>
#include <bit>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>

namespace {
std::atomic<bool> countAllocations{false};
std::atomic<size_t> audioAllocations{0};
void check(bool good, const char* message) {
    if (!good)
        throw std::runtime_error(message);
}
} // namespace
void* operator new(size_t size) {
    if (countAllocations.load(std::memory_order_relaxed))
        ++audioAllocations;
    if (void* p = std::malloc(size ? size : 1))
        return p;
    throw std::bad_alloc();
}
void* operator new[](size_t size) {
    return ::operator new(size);
}
void operator delete(void* p) noexcept {
    std::free(p);
}
void operator delete[](void* p) noexcept {
    std::free(p);
}
void operator delete(void* p, size_t) noexcept {
    std::free(p);
}
void operator delete[](void* p, size_t) noexcept {
    std::free(p);
}

// Frozen pre-1.8 native processors. The opt-out path is compared bit for bit,
// including startup, live automation, hold/release, sleep and resume.
namespace legacy {
using anks::pi;
class FrequencyShift {
    static constexpr int length = 127, centre = 63;
    std::array<double, length> ring{}, kernel{};
    int write = 0;
    double rate = 48000, phase = 0, shift = 0, slew = .001, lastDry = 0;

public:
    void prepare(double sr) {
        rate = sr;
        slew = 1 - std::exp(-1 / (rate * .01));
        for (int k = 0; k < length; ++k) {
            int m = k - centre;
            double w =
                .42 - .5 * std::cos(2 * pi * k / (length - 1)) + .08 * std::cos(4 * pi * k / (length - 1));
            kernel[size_t(k)] = (m && m % 2) ? 2 * w / (pi * m) : 0;
        }
        reset();
    }
    void reset() {
        ring.fill(0);
        write = 0;
        phase = 0;
        shift = 0;
        lastDry = 0;
    }
    double dry() const { return lastDry; }
    double next(double x, double hz) {
        ring[size_t(write)] = x;
        double imaginary = 0;
        for (int k = 0; k < length; k += 2) {
            int idx = write - k;
            if (idx < 0)
                idx += length;
            imaginary += kernel[size_t(k)] * ring[size_t(idx)];
        }
        int realIndex = write - centre;
        if (realIndex < 0)
            realIndex += length;
        double real = ring[size_t(realIndex)];
        lastDry = real;
        if (++write == length)
            write = 0;
        shift += slew * (hz - shift);
        double y = real * std::cos(phase) - imaginary * std::sin(phase);
        phase += 2 * pi * shift / rate;
        phase -= 2 * pi * std::floor(phase / (2 * pi));
        return y;
    }
};
class SpectralHold {
    static constexpr int n = 1024, hop = 256, bins = n / 2 + 1;
    struct Tables {
        std::array<double, n> window{};
        std::array<std::complex<double>, n> twiddle{};
        std::array<int, n> reverse{};
        Tables() {
            for (int i = 0; i < n; ++i) {
                window[size_t(i)] = .5 - .5 * std::cos(2 * pi * i / n);
                twiddle[size_t(i)] = std::polar(1., -2 * pi * i / n);
                int x = i, r = 0;
                for (int b = 0; b < 10; ++b) {
                    r = (r << 1) | (x & 1);
                    x >>= 1;
                }
                reverse[size_t(i)] = r;
            }
        }
    };
    static const Tables& sharedTables() {
        static const Tables value;
        return value;
    }
    const Tables* tables = nullptr;
    std::array<double, n> input{}, output{};
    std::array<std::complex<double>, n> frame{};
    std::array<double, n> previousWindow{};
    bool pendingAnalysis = false;
    std::array<double, bins> previous{}, magnitude{}, advance{}, phase{};
    int position = 0, tick = 0, filled = 0, resetPhase = 0;
    uint64_t frameCount = 0;
    bool analysed = false;
    double lastDry = 0;
    bool captured = false, lastHold = false;
    static double wrap(double x) { return x - 2 * pi * std::floor((x + pi) / (2 * pi)); }
    void fft(bool inverse) {
        for (int i = 0; i < n; ++i)
            if (i < tables->reverse[size_t(i)])
                std::swap(frame[size_t(i)], frame[size_t(tables->reverse[size_t(i)])]);
        for (int size = 2; size <= n; size *= 2)
            for (int base = 0; base < n; base += size)
                for (int j = 0; j < size / 2; ++j) {
                    auto w = tables->twiddle[size_t(j * n / size)];
                    if (inverse)
                        w = std::conj(w);
                    auto a = frame[size_t(base + j)], b = frame[size_t(base + j + size / 2)] * w;
                    frame[size_t(base + j)] = a + b;
                    frame[size_t(base + j + size / 2)] = a - b;
                }
        if (inverse)
            for (auto& x : frame)
                x /= n;
    }
    void processFrame(bool hold) {
        ++frameCount;
        // In live mode IFFT(FFT(windowed input)) is the same windowed signal.
        // Keep the window needed for a later capture, without doing two transforms.
        if (!hold) {
            for (int i = 0; i < n; ++i) {
                double v = input[size_t((position + i) % n)] * tables->window[size_t(i)];
                previousWindow[size_t(i)] = v;
                output[size_t((position + i) % n)] += v * tables->window[size_t(i)] * (2.0 / 3.0);
            }
            pendingAnalysis = true;
            analysed = true;
            return;
        }
        const bool take = hold && !captured && analysed;
        if (hold && captured) {
            // Keep the last input window, but avoid its FFT while the frozen spectrum is used.
            // A rapid off/on between hops can still recover the exact previous analysis.
            for (int i = 0; i < n; ++i)
                previousWindow[size_t(i)] = input[size_t((position + i) % n)] * tables->window[size_t(i)];
            pendingAnalysis = true;
            for (int k = 0; k < bins; ++k) {
                phase[size_t(k)] = wrap(phase[size_t(k)] + advance[size_t(k)]);
                frame[size_t(k)] = std::polar(magnitude[size_t(k)], phase[size_t(k)]);
            }
        } else {
            if (take && pendingAnalysis) {
                for (int i = 0; i < n; ++i)
                    frame[size_t(i)] = {previousWindow[size_t(i)], 0};
                fft(false);
                for (int k = 0; k < bins; ++k)
                    previous[size_t(k)] = std::arg(frame[size_t(k)]);
            }
            pendingAnalysis = false;
            for (int i = 0; i < n; ++i)
                frame[size_t(i)] = {input[size_t((position + i) % n)] * tables->window[size_t(i)], 0};
            fft(false);
            for (int k = 0; k < bins; ++k) {
                double angle = std::arg(frame[size_t(k)]), expected = 2 * pi * k * hop / n;
                double delta = expected + wrap(angle - previous[size_t(k)] - expected);
                previous[size_t(k)] = angle;
                if (take) {
                    magnitude[size_t(k)] = std::abs(frame[size_t(k)]);
                    advance[size_t(k)] = delta;
                    phase[size_t(k)] = angle;
                    frame[size_t(k)] = std::polar(magnitude[size_t(k)], phase[size_t(k)]);
                }
            }
            if (take)
                captured = true;
        }
        analysed = true;
        frame[0] = {frame[0].real(), 0};
        frame[n / 2] = {frame[n / 2].real(), 0};
        for (int k = 1; k < n / 2; ++k)
            frame[size_t(n - k)] = std::conj(frame[size_t(k)]);
        fft(true);
        for (int i = 0; i < n; ++i)
            output[size_t((position + i) % n)] +=
                frame[size_t(i)].real() * tables->window[size_t(i)] * (2.0 / 3.0);
    }

public:
    void prepare() {
        tables = &sharedTables();
        reset();
    }
    void setHopPhase(int phase) { resetPhase = phase & 255; }
    uint64_t processedFrames() const { return frameCount; }
    void reset() {
        input.fill(0);
        output.fill(0);
        previous.fill(0);
        magnitude.fill(0);
        advance.fill(0);
        phase.fill(0);
        position = filled = 0;
        tick = resetPhase;
        frameCount = 0;
        captured = lastHold = analysed = pendingAnalysis = false;
        lastDry = 0;
    }
    double dry() const { return lastDry; }
    double next(double x, bool hold) {
        if (hold != lastHold) {
            if (!hold)
                captured = false;
            lastHold = hold;
        }
        double y = output[size_t(position)];
        output[size_t(position)] = 0;
        lastDry = input[size_t(position)];
        input[size_t(position)] = x;
        position = (position + 1) % n;
        filled = std::min(n, filled + 1);
        if (++tick == hop) {
            tick = 0;
            if (filled == n)
                processFrame(hold);
        }
        return y;
    }
};

class NativeRack {
    FrequencyShift shifter;
    SpectralHold freeze;
    anks::RackParameters parameters;
    double slew = .001, wet = 1, target = 1, mix = .8, level = 1, levelTarget = 1;
    bool sleeping = false;

public:
    void prepare(double rate) {
        slew = 1 - std::exp(-1 / (rate * .01));
        shifter.prepare(rate);
        freeze.prepare();
        reset();
    }
    void reset() {
        sleeping = false;
        shifter.reset();
        if (parameters.type == 8)
            freeze.reset();
    }
    void configure(const anks::RackParameters& p, bool first = false) {
        const bool resume = sleeping && p.on && p.type != 0;
        if (resume) {
            reset();
            first = true;
        }
        if (p.type != parameters.type) {
            reset();
            if (p.type == 8)
                freeze.reset();
            first = true;
        }
        if (p.type == 0 || (!p.on && (first || sleeping))) {
            parameters = p;
            wet = target = 0;
            sleeping = true;
            return;
        }
        if (first || p.level != parameters.level)
            levelTarget = p.level == 0 ? 1 : anks::dbGain(p.level);
        parameters = p;
        target = p.on && p.type != 0 ? 1 : 0;
        if (first) {
            wet = target;
            mix = p.mix;
            level = levelTarget;
            sleeping = target == 0;
            if (resume)
                wet = 0;
        }
    }
    double next(double x) {
        if (parameters.type == 0 || sleeping)
            return x;
        if (target == 0 && wet < 1e-7) {
            wet = 0;
            sleeping = true;
            return x;
        }
        wet += slew * (target - wet);
        mix += slew * (parameters.mix - mix);
        level += slew * (levelTarget - level);
        double y = x, alignedDry = x;
        if (parameters.type == 7) {
            y = shifter.next(x, parameters.shiftHz + parameters.fineHz);
            alignedDry = shifter.dry();
        }
        if (parameters.type == 8) {
            y = freeze.next(x, parameters.freezeHold);
            alignedDry = freeze.dry();
        }
        return std::clamp(x + wet * (level * (alignedDry + mix * (y - alignedDry)) - x), -16., 16.);
    }
};
} // namespace legacy

namespace {
double inputAt(int i) {
    return .13 * std::sin(.041 * i) + .07 * std::cos(.113 * i) + (i % 337 == 0 ? .02 : 0);
}

void impulseAndReset(double rate, int type, double mix, bool on, int hopPhase) {
    auto module = std::make_unique<anks::RackModule>();
    module->prepare(rate);
    module->setSpectralPhase(hopPhase);
    anks::RackParameters p;
    p.modernDsp = true;
    p.type = type;
    p.mix = mix;
    p.shiftHz = 0;
    p.on = on;
    const int latency = anks::nativeLatency(p);
    check(latency == (type == 7 ? 63 : 1024), "native latency declaration");
    for (int reset = 0; reset < 2; ++reset) {
        module->reset();
        module->configure(p, 440, 120, 0, true);
        for (int i = 0; i < latency + 1300; ++i) {
            double value = module->next(i == 0 ? .25 : 0);
            double expected = i == latency ? .25 : 0;
            check(std::abs(value - expected) < 1e-12, "cold impulse, mix or reset changed latency/level");
        }
    }
    if (!on) {
        check(module->isSuspended(), "disabled native processor did not suspend");
        check(module->spectralFrameCount() == 0, "disabled freeze performed spectral frames");
    }
}

void steadySignalAndBypass(double rate, int type) {
    auto module = std::make_unique<anks::RackModule>();
    module->prepare(rate);
    module->setSpectralPhase(173);
    anks::RackParameters p;
    p.modernDsp = true;
    p.type = type;
    p.shiftHz = 0;
    p.mix = .5;
    module->configure(p, 440, 120, 0, true);
    const int off = int(rate * .12), on = int(rate * .50), sleepCheck = int(rate * .49),
              length = int(rate * .8);
    const int latency = anks::nativeLatency(p);
    uint64_t frozenFrames = 0;
    audioAllocations = 0;
    countAllocations = true;
    for (int i = 0; i < length; ++i) {
        if (i == off || i == on) {
            p.on = i == on;
            module->configure(p, 440, 120, 0);
        }
        const double y = module->next(inputAt(i));
        const double expected = i >= latency ? inputAt(i - latency) : 0;
        if (std::abs(y - expected) > 2e-12) {
            countAllocations = false;
            throw std::runtime_error("bypass/resume moved latency or lost continuous dry history");
        }
        if (i == sleepCheck) {
            check(module->isSuspended(), "bypass did not finish fading");
            frozenFrames = module->spectralFrameCount();
        }
        if (i > sleepCheck && i < on)
            check(module->spectralFrameCount() == frozenFrames,
                  "sleeping freeze still performs spectral frames");
    }
    countAllocations = false;
    check(audioAllocations == 0, "native configure/process allocated on audio thread");
}

void legacyIdentity(double rate, int type, bool initiallyOn) {
    auto actual = std::make_unique<anks::RackModule>();
    auto expected = std::make_unique<legacy::NativeRack>();
    actual->prepare(rate);
    expected->prepare(rate);
    anks::RackParameters p;
    p.type = type;
    p.on = initiallyOn;
    p.shiftHz = -183;
    p.mix = .37;
    actual->configure(p, 440, 120, 0, true);
    expected->configure(p, true);
    check(anks::nativeLatency(p) == 0, "legacy unexpectedly declares compensation");
    for (int i = 0; i < int(rate * .9); ++i) {
        bool changed = false;
        if (i == int(rate * .02)) {
            p.on = true;
            changed = true;
        }
        if (i == int(rate * .22)) {
            p.on = false;
            changed = true;
        }
        if (i == int(rate * .60)) {
            p.on = true;
            changed = true;
        }
        if (i % 257 == 0) {
            p.mix = .5 + .4 * std::sin(.003 * i);
            p.level = -2 - std::cos(.013 * i);
            p.shiftHz = 190 * std::sin(.002 * i);
            p.freezeHold = (i > int(rate * .06) && i < int(rate * .18)) || (i > int(rate * .67));
            changed = true;
        }
        if (changed) {
            actual->configure(p, 440, 120, 0);
            expected->configure(p);
        }
        const double x = inputAt(i), a = actual->next(x), b = expected->next(x);
        check(std::bit_cast<uint64_t>(a) == std::bit_cast<uint64_t>(b), "legacy native render changed bits");
    }
    actual->reset();
    expected->reset();
    actual->configure(p, 440, 120, 0, true);
    expected->configure(p, true);
    for (int i = 0; i < 4096; ++i)
        check(std::bit_cast<uint64_t>(actual->next(inputAt(i))) ==
                  std::bit_cast<uint64_t>(expected->next(inputAt(i))),
              "legacy reset changed bits");
}

void shiftedMix(double rate) {
    auto actual = std::make_unique<anks::RackModule>();
    anks::FrequencyShift shift;
    actual->prepare(rate);
    shift.prepare(rate);
    anks::RackParameters p;
    p.modernDsp = true;
    p.type = 7;
    p.mix = .5;
    p.shiftHz = -211;
    actual->configure(p, 440, 120, 0, true);
    for (int i = 0; i < 10000; ++i) {
        const double x = inputAt(i), wet = shift.next(x, p.shiftHz), dry = i >= 63 ? inputAt(i - 63) : 0;
        check(std::abs(actual->next(x) - (dry + .5 * (wet - dry))) < 1e-14,
              "shifted dry/wet phase alignment");
    }
}
} // namespace
int main() {
    for (double rate : {44100., 48000., 96000.}) {
        for (int type : {7, 8}) {
            for (double mix : {0., .5, 1.})
                for (bool on : {false, true})
                    for (int phase : {0, 1, 63, 255})
                        impulseAndReset(rate, type, mix, on, phase);
            steadySignalAndBypass(rate, type);
            legacyIdentity(rate, type, false);
            legacyIdentity(rate, type, true);
        }
        shiftedMix(rate);
    }
    for (int type = 0; type < 20; ++type) {
        anks::RackParameters p;
        p.type = type;
        check(anks::nativeLatency(p) == 0, "legacy latency helper");
        p.modernDsp = true;
        if (type != 7 && type != 8)
            check(anks::nativeLatency(p) == 0, "unrelated native latency helper");
    }
    std::cout
        << "PASS: cold impulse at dry/mixed/wet levels, hop phases, fixed bypass latency and continuous resume, suspended FFT, no audio allocations, strict legacy identity and resets at 44.1/48/96 kHz.\n";
}
