#pragma once
#include "RackGenerators.h"
namespace anks {
// Single oscillator, interpolated band-limited Fourier frames; no FFT in audio.
class MorphSource {
    const NativeWavetable* table = nullptr;
    double rate = 48000, phase = 0, position = 0, target = 0, hz = 220, increment = 0, slew = .002;

public:
    void prepare(double sr) {
        rate = sr;
        table = &NativeWavetable::shared();
        slew = 1 - std::exp(-1 / (rate * .015));
        reset(0, 0);
    }
    void reset(double morph, double startPhase) {
        position = target = std::clamp(morph, 0., 1.);
        phase = startPhase - std::floor(startPhase);
    }
    void configure(double frequency, double morph) {
        hz = std::clamp(frequency, 1., rate * .44);
        increment = hz / rate;
        target = std::clamp(morph, 0., 1.);
    }
    double next() {
        position += slew * (target - position);
        double y = table->read(phase, position, hz, rate) * .25;
        phase += increment;
        phase -= std::floor(phase);
        return y;
    }
};
} // namespace anks
