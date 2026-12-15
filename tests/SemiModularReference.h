#pragma once
// Frozen 1.4.1 implementation used only as a numerical test reference.
namespace reference {
using namespace anks;
class SemiModular {
    double rate = 48000, env = 0, lfo = 0, follow = 0, frequency = 6000, a1 = 0, a2 = 0, b1 = 0, b2 = 0,
           attack = 1, decay = .001, release = .001, followStep = .001, cutoffStep = .001, driveGain = 1;
    double cachedRate = -1, cachedAttack = -1, cachedDecay = -1, cachedRelease = -1, cachedDrive = -1;
    int stage = 0;
    bool gate = false;

public:
    void prepare(double sr) {
        rate = sr;
        followStep = 1 - std::exp(-1 / (rate * .02));
        cutoffStep = 1 - std::exp(-1 / (rate * .005));
        reset();
    }
    void configure(const RackParameters& p) {
        bool rateChanged = rate != cachedRate;
        if (rateChanged || p.smAttack != cachedAttack)
            attack = 1 / (rate * std::max(.001, p.smAttack));
        if (rateChanged || p.smDecay != cachedDecay)
            decay = 1 - std::exp(-6.907755 / (rate * std::max(.005, p.smDecay)));
        if (rateChanged || p.smRelease != cachedRelease)
            release = std::exp(-11.512925 / (rate * std::max(.005, p.smRelease)));
        if (rateChanged || p.smDrive != cachedDrive)
            driveGain = dbGain(p.smDrive);
        cachedRate = rate;
        cachedAttack = p.smAttack;
        cachedDecay = p.smDecay;
        cachedRelease = p.smRelease;
        cachedDrive = p.smDrive;
    }
    void reset() {
        env = lfo = follow = a1 = a2 = b1 = b2 = 0;
        frequency = std::min(6000., rate * .4);
        stage = 0;
        gate = false;
    }
    void setGate(bool on) {
        if (on && !gate)
            stage = 1;
        if (!on && gate)
            stage = 4;
        gate = on;
    }
    double next(double x, const RackParameters& p) {
        if (stage == 1) {
            env += attack;
            if (env >= 1) {
                env = 1;
                stage = 2;
            }
        } else if (stage == 2) {
            env += (p.smSustain - env) * decay;
            if (std::abs(env - p.smSustain) < 1e-5)
                stage = 3;
        } else if (stage == 3)
            env = p.smSustain;
        else if (stage == 4) {
            env *= release;
            if (env < 1e-6) {
                env = 0;
                stage = 0;
            }
        }
        lfo += p.smLfoRate / rate;
        lfo -= std::floor(lfo);
        double wave = p.smLfoShape ? 1 - 4 * std::abs(lfo - .5) : std::sin(2 * pi * lfo);
        follow += (std::abs(x) - follow) * followStep;
        double cutoffMod = 0, ampMod = 0;
        for (int r = 0; r < 2; ++r) {
            double source = p.smSource[size_t(r)] == 1   ? wave
                            : p.smSource[size_t(r)] == 2 ? env
                            : p.smSource[size_t(r)] == 3 ? std::min(1., follow)
                                                         : 0;
            double value = source * p.smAmount[size_t(r)];
            if (p.smDestination[size_t(r)] == 0)
                cutoffMod += value * 5;
            else
                ampMod += value;
        }
        double target = std::clamp(p.smCutoff * std::exp2(std::clamp(cutoffMod, -10., 10.)), 20., rate * .4);
        frequency += (target - frequency) * cutoffStep;
        double g = std::tan(pi * frequency / rate), k = 2 - 1.9 * p.smResonance, c = 1 / (1 + g * (g + k));
        auto filter = [&](double in, double& s1, double& s2) {
            double v1 = c * (s1 + g * (in - s2)), v2 = s2 + g * v1;
            s1 = 2 * v1 - s1;
            s2 = 2 * v2 - s2;
            return p.smHighpass ? in - k * v1 - v2 : v2;
        };
        double y = filter(std::tanh(x * driveGain), a1, a2);
        y = filter(y, b1, b2);
        double amplitude = std::clamp((p.smDrone ? 1. : env) + ampMod, 0., 1.);
        return y * amplitude;
    }
};
} // namespace reference
