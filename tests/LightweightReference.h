#pragma once
// Frozen 1.4.4 rack for neutral-control regression tests only.
namespace reference {
using namespace anks;
class RackModule {
    struct Grain {
        double read = 0, start = 0, end = 1, step = 1, attackDenom = 1, releaseDenom = 1, span = 1, seam = 0,
               period = 1;
        int age = 0, length = 1;
        bool active = false;
    };

public:
    void setSpectralPhase(int phase) { freeze.setHopPhase(phase); }
    bool isSuspended() const { return sleeping; }
    void setGate(bool gate) { semi.setGate(gate); }
    void prepare(double sr, bool right = false) {
        shifter.prepare(sr);
        freeze.prepare();
        semi.prepare(sr);
        rightChannel = right;
        rate = sr;
        slew = 1 - std::exp(-1 / (sr * .01));
        grainSlew = 1 - std::exp(-16 / (sr * .01));
        for (auto& r : body)
            r.prepare(sr);
        history.prepare(size_t(sr * 2.1) + 8);
        reset();
    }
    void reset() {
        sleeping = false;
        shifter.reset();
        if (params.type == 8)
            freeze.reset();
        semi.reset();
        if (params.type == 1)
            for (auto& r : body)
                r.reset();
        for (auto& e : eq)
            e.reset();
        history.reset();
        for (auto& g : grains)
            g.active = false;
        sv1 = sv2 = toneState = 0;
        phase = 0;
        fxSin = 0;
        fxCos = 1;
        fxState.fill(0);
        fxFeedbackState = fxHeld = 0;
        fxCounter = 0;
        fxRenorm = 0;
        spawn = 0;
        grainControlCounter = 0;
        firstGrain = true;
        random = 0x9182ab31u;
    }
    void configure(const RackParameters& p, double hz, double bpm, double ppq, bool first = false,
                   bool updateClock = true, const RackModule* tuningReference = nullptr) {
        const bool resume = sleeping && p.on && p.type != 0;
        if (resume) {
            reset();
            first = true;
        }
        if (p.type != params.type) {
            reset();
            if (p.type == 8)
                freeze.reset();
            if (p.type == 1)
                for (auto& r : body)
                    r.reset();
            first = true;
        }
        std::array<bool, 2> tuneBody{};
        if (p.type == 1)
            for (size_t i = 0; i < 2; ++i) {
                const auto& a = p.body[i];
                const auto& b = params.body[i];
                tuneBody[i] = first || hz != frequency || a.decay != b.decay ||
                              a.brightness != b.brightness || a.position != b.position ||
                              a.detune != b.detune || a.odd != b.odd;
            }
        const bool updateEq = first || p.type != params.type || p.filterMode != params.filterMode ||
                              p.eqFrequency != params.eqFrequency || p.eqGain != params.eqGain ||
                              p.eqQ != params.eqQ;
        if (first || p.fxFrequency != params.fxFrequency || p.rate != params.rate || p.type != params.type) {
            double f = p.type == 12 ? p.rate : p.fxFrequency;
            double a = 2 * pi * std::min(f, rate * .45) / rate;
            fxRotateSin = std::sin(a);
            fxRotateCos = std::cos(a);
        }
        frequency = hz;
        if (first || p.fxBits != params.fxBits)
            fxScale = std::exp2(p.fxBits - 1);
        if (first || p.drive != params.drive)
            driveTarget = dbGain(p.drive);
        if (first || p.level != params.level)
            levelTarget = dbGain(p.level);
        if (first || p.tone != params.tone)
            toneCoefficient = 1 - std::exp(-2 * pi * std::clamp(p.tone, 30., rate * .45) / rate);
        for (size_t i = 0; i < 2; ++i)
            if (first || p.body[i].level != params.body[i].level)
                bodyLevelTarget[i] = dbGain(p.body[i].level);
        params = p;
        if (p.type == 9)
            semi.configure(p);
        if (p.type == 1)
            for (size_t i = 0; i < 2; ++i)
                if (tuneBody[i]) {
                    if (tuningReference) {
                        body[i].adoptTuning(tuningReference->body[i]);
                        continue;
                    }
                    const auto& b = p.body[i];
                    BodyParameters bp;
                    bp.decay = b.decay;
                    bp.brightness = b.brightness;
                    bp.position = b.position;
                    bp.detune = b.detune;
                    bp.odd = b.odd;
                    body[i].tune(hz * std::exp2(b.detune / 1200), bp);
                }
        if (updateEq && p.type == 2 && p.filterMode == 4)
            for (size_t i = 0; i < 4; ++i)
                eq[i].configure(rate, p.eqFrequency[i], p.eqGain[i], p.eqQ[i]);
        for (size_t i = 0; i < 2; ++i) {
            bodyEnabledTarget[i] = p.body[i].on ? 1 : 0;
            if (first) {
                bodyLevel[i] = bodyLevelTarget[i];
                bodyEnabled[i] = bodyEnabledTarget[i];
            }
        }
        speed = p.lfoSync ? bpm / (60 * p.lfoBeats) : p.lfoRate;
        if (p.lfoSync && updateClock)
            phase = ppq / p.lfoBeats - std::floor(ppq / p.lfoBeats);
        target = p.on && p.type != 0 ? 1 : 0;
        if (first) {
            wet = target;
            grainSize = p.grainSize;
            grainDensity = p.density;
            grainPosition = p.position;
            grainScatter = p.scatter;
            mix = p.mix;
            balance = p.balance;
            cutoff = p.cutoff;
            drive = dbGain(p.drive);
            level = dbGain(p.level);
            delay = p.type == 13 ? rate / std::clamp(p.fxFrequency, 20., 4000.) : p.time * rate;
            sleeping = target == 0;
            if (resume)
                wet = 0;
        }
    }
    double next(double x) {
        if (params.type == 0 || sleeping)
            return x;
        if (target == 0 && wet < 1e-7) {
            wet = 0;
            sleeping = true;
            return x;
        }
        wet += slew * (target - wet);
        mix += slew * (params.mix - mix);
        balance += slew * (params.balance - balance);
        cutoff += slew * (params.cutoff - cutoff);
        drive += slew * (driveTarget - drive);
        level += slew * (levelTarget - level);
        double y = x, alignedDry = x;
        switch (static_cast<ModuleType>(params.type)) {
            case ModuleType::Empty:
                break;
            case ModuleType::Resonator: {
                for (size_t i = 0; i < 2; ++i) {
                    bodyLevel[i] += slew * (bodyLevelTarget[i] - bodyLevel[i]);
                    bodyEnabled[i] += slew * (bodyEnabledTarget[i] - bodyEnabled[i]);
                }
                double a = body[0].next(x) * bodyLevel[0], b = body[1].next(x) * bodyLevel[1];
                double wa = bodyEnabled[0] * (1 - balance * bodyEnabled[1]),
                       wb = bodyEnabled[1] * (1 - (1 - balance) * bodyEnabled[0]);
                double active = bodyEnabled[0] + bodyEnabled[1] - bodyEnabled[0] * bodyEnabled[1];
                y = wa * a + wb * b + (1 - active) * x;
                break;
            }
            case ModuleType::Filter: {
                double lfo = params.lfoShape == 1 ? 1 - 4 * std::abs(phase - .5) : std::sin(2 * pi * phase);
                phase += speed / rate;
                phase -= std::floor(phase);
                double fc = std::clamp(cutoff * std::exp2(params.lfoDepth * lfo), 20., rate * .45),
                       g = std::tan(pi * fc / rate), k = 1 / std::max(.5, params.q),
                       a1 = 1 / (1 + g * (g + k));
                double v1 = a1 * (sv1 + g * (x - sv2)), v2 = sv2 + g * v1;
                sv1 = 2 * v1 - sv1;
                sv2 = 2 * v2 - sv2;
                if (params.filterMode == 0)
                    y = v2;
                else if (params.filterMode == 1)
                    y = x - k * v1 - v2;
                else if (params.filterMode == 2)
                    y = v1;
                else if (params.filterMode == 3)
                    y = x - k * v1;
                else {
                    y = x;
                    for (auto& e : eq)
                        y = e.next(y);
                }
                break;
            }
            case ModuleType::Saturation: {
                double driven = x * drive;
                double z = params.distoMode == 1   ? std::clamp(driven, -1., 1.)
                           : params.distoMode == 2 ? (2 / pi) * std::asin(std::sin(driven * pi * .5))
                                                   : std::tanh(driven);
                toneState += toneCoefficient * (z - toneState);
                y = toneState;
                break;
            }
            case ModuleType::Delay: {
                delay += slew * (params.time * rate - delay);
                y = history.behind(delay);
                toneState += toneCoefficient * (y - toneState);
                history.push(x + std::tanh(toneState) * params.feedback);
                break;
            }
            case ModuleType::Chorus: {
                phase += params.rate / rate;
                phase -= std::floor(phase);
                history.push(x);
                y = 0;
                for (int tap = 0; tap < 3; ++tap) {
                    double angle = 2 * pi * phase + tap * 2 * pi / 3 + (rightChannel ? pi * .5 : 0);
                    double seconds = .014 + tap * .004 + (.001 + .010 * params.depth) * std::sin(angle);
                    y += history.behind(rate * seconds) / 3;
                }
                break;
            }
            case ModuleType::FrequencyShifter:
                y = shifter.next(x, params.shiftHz);
                alignedDry = shifter.dry();
                break;
            case ModuleType::SpectralFreeze:
                y = freeze.next(x, params.freezeHold);
                alignedDry = freeze.dry();
                break;
            case ModuleType::SemiModular:
                y = semi.next(x, params);
                break;
            case ModuleType::RingMod: {
                advanceFx();
                y = x * fxSin;
                break;
            }
            case ModuleType::BitCrusher: {
                if (--fxCounter <= 0) {
                    fxCounter = std::max(1, int(params.fxHold));
                    fxHeld = std::round(std::clamp(x, -1., 1.) * fxScale) / fxScale;
                }
                y = fxHeld;
                break;
            }
            case ModuleType::Phaser: {
                advanceFx();
                if ((fxCounter++ & 31) == 0) {
                    double f =
                        std::clamp(params.fxFrequency * std::exp2(params.depth * 3 * fxSin), 20., rate * .4);
                    double k = std::tan(pi * f / rate);
                    fxCoefficient = (1 - k) / (1 + k);
                }
                double v = x + std::tanh(fxFeedbackState) * params.fxFeedback;
                for (auto& z : fxState) {
                    double out = -fxCoefficient * v + z;
                    z = v + fxCoefficient * out;
                    v = out;
                }
                fxFeedbackState = v;
                y = (x + v) * .5;
                break;
            }
            case ModuleType::Comb: {
                double requested = rate / std::clamp(params.fxFrequency, 20., 4000.);
                delay += slew * (requested - delay);
                y = history.behind(delay);
                history.push(x + std::tanh(y) * params.fxFeedback);
                break;
            }
            case ModuleType::Granular: {
                if (--grainControlCounter <= 0) {
                    grainControlCounter = 16;
                    grainSize += grainSlew * (params.grainSize - grainSize);
                    grainDensity += grainSlew * (params.density - grainDensity);
                    grainPosition += grainSlew * (params.position - grainPosition);
                    grainScatter += grainSlew * (params.scatter - grainScatter);
                }
                history.push(x);
                // Capture real recorded fragments. Never start a grain in negative/unwritten history.
                // A 5 ms capture gives an impact an audible wet onset without a dry bypass.
                const double recorded = double(history.count());
                if (recorded >= rate * .005 && (--spawn <= 0 || firstGrain)) {
                    spawn = rate / std::max(1., grainDensity);
                    firstGrain = false;
                    for (auto& g : grains)
                        if (!g.active) {
                            g.active = true;
                            g.age = 0;
                            g.length = std::max(2, int(grainSize * rate));
                            g.step = std::exp2(params.pitch / 12);
                            double oldest = std::max(0., recorded - rate * 2.0), latest = recorded - 1;
                            double jitter = (rand01() * 2 - 1) * grainScatter * .25 * rate;
                            double desired = latest - grainPosition * rate + jitter;
                            // At startup the requested lookback is clamped to the material actually available.
                            double minimum =
                                std::max(2., std::min({rate * .005, g.length * g.step, latest - oldest}));
                            g.start = std::clamp(desired - g.length * g.step, oldest,
                                                 std::max(oldest, latest - minimum));
                            g.end = std::min(latest, g.start + g.length * g.step);
                            g.read = g.start;
                            g.span = std::max(1., g.end - g.start);
                            g.seam = std::min(rate * .002, g.span * .25);
                            g.period = g.span - g.seam;
                            g.attackDenom = std::max(1., std::min(rate * .005, g.length * .25));
                            g.releaseDenom = std::max(1., g.length * .25);
                            break;
                        }
                }
                y = 0;
                double weight = 0;
                for (auto& g : grains)
                    if (g.active) {
                        double w = std::min(1., double(g.age + 1) / g.attackDenom) *
                                   std::min(1., double(g.length - g.age) / g.releaseDenom);
                        w = w * w * (3 - 2 * w); // Smooth endpoints reduce the hard edge of short grains.
                        double sample = history.absolute(g.read);
                        if (g.read > g.end - g.seam) {
                            double progress = (g.read - (g.end - g.seam)) / g.seam;
                            double head = history.absolute(g.start + g.read - (g.end - g.seam));
                            sample += progress * (head - sample);
                        }
                        y += sample * w;
                        weight += w;
                        g.read += g.step;
                        if (g.read >= g.end)
                            g.read = g.start + g.seam + std::fmod(g.read - g.end, g.period);
                        if (++g.age >= g.length)
                            g.active = false;
                    }
                y /= std::max(1., weight);
                break;
            }
        }
        if (params.type == 7 || params.type == 8)
            return std::clamp(x + wet * (level * (alignedDry + mix * (y - alignedDry)) - x), -16., 16.);
        // Bound interstage extremes before the next module, never a feedback network.
        return std::clamp(x + wet * (mix * (y - x) + (level - 1) * (x + mix * (y - x))), -16., 16.);
    }

private:
    void advanceFx() {
        double s = fxSin * fxRotateCos + fxCos * fxRotateSin;
        fxCos = fxCos * fxRotateCos - fxSin * fxRotateSin;
        fxSin = s;
        if ((++fxRenorm & 4095) == 0) {
            double inv = 1 / std::sqrt(std::max(1e-20, fxSin * fxSin + fxCos * fxCos));
            fxSin *= inv;
            fxCos *= inv;
        }
    }
    std::array<double, 6> fxState{};
    double fxSin = 0, fxCos = 1, fxRotateSin = 0, fxRotateCos = 1, fxCoefficient = 0, fxFeedbackState = 0,
           fxHeld = 0, fxScale = 512;
    int fxCounter = 0;
    unsigned fxRenorm = 0;
    double rand01() {
        random ^= random << 13;
        random ^= random >> 17;
        random ^= random << 5;
        return random / 4294967295.;
    }
    double driveTarget = 2, levelTarget = 1, toneCoefficient = .5;
    std::array<double, 2> bodyLevel{{1, 1}}, bodyLevelTarget{{1, 1}}, bodyEnabled{{1, 1}},
        bodyEnabledTarget{{1, 1}};
    bool rightChannel = false, firstGrain = true, sleeping = false;
    FrequencyShift shifter;
    SpectralHold freeze;
    SemiModular semi;
    RackParameters params;
    std::array<Resonator, 2> body;
    std::array<PeakEq, 4> eq;
    History history;
    std::array<Grain, 16> grains{};
    int grainControlCounter = 0;
    double grainSlew = .03, grainSize = .08, grainDensity = 20, grainPosition = .3, grainScatter = .1;
    double rate = 48000, slew = .001, frequency = 0, wet = 1, target = 1, mix = .8, balance = .5,
           cutoff = 6000, drive = 2, level = 1, delay = 12000, sv1 = 0, sv2 = 0, toneState = 0, phase = 0,
           speed = .5, spawn = 0;
    uint32_t random = 0x9182ab31u;
};
} // namespace reference
