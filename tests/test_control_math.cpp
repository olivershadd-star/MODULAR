#include "Engine.h"
#include "SemiModularReference.h"
#include <iostream>
#include <stdexcept>
#include <limits>
void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
int main() {
    const auto& table = anks::TangentTable::shared();
    double tangentError = 0, clipError = 0, previous = 0;
    for (int i = 0; i <= 1000000; ++i) {
        double f = .45 * i / 1000000.;
        double y = table.at(f);
        tangentError = std::max(tangentError, std::abs(y - std::tan(anks::pi * f)));
        check(y >= previous, "tangent interpolation not monotonic");
        previous = y;
        double x = -1 + 2. * i / 1000000.;
        clipError = std::max(clipError, std::abs(anks::softClip(x) - std::tanh(x)));
    }
    check(tangentError < 1e-10, "tangent approximation too coarse");
    check(clipError < 2e-12, "small-signal saturation changed curve");
    check(table.at(-1) == 0 && table.at(std::numeric_limits<double>::quiet_NaN()) == 0,
          "tangent lower boundary invalid");
    check(table.at(1) == table.at(.45), "tangent upper boundary invalid");
    for (double x : {-20., -4., -1.01, 1.01, 4., 20.})
        check(anks::softClip(x) == std::tanh(x), "strong-drive path changed");
    double outputError = 0;
    for (double sr : {44100., 48000., 96000.})
        for (double drive : {0., 12., 24.})
            for (double resonance : {0., .5, 1.})
                for (bool highpass : {false, true}) {
                    anks::SemiModular now;
                    reference::SemiModular old;
                    now.prepare(sr);
                    old.prepare(sr);
                    anks::RackParameters p;
                    p.smDrive = drive;
                    p.smResonance = resonance;
                    p.smHighpass = highpass;
                    p.smDrone = true;
                    now.configure(p);
                    old.configure(p);
                    now.setGate(true);
                    old.setGate(true);
                    for (int i = 0; i < int(sr * .5); ++i) {
                        if (i % 128 == 0) {
                            p.smCutoff = 30 + (sr * .4 - 30) * i / (sr * .5);
                            p.smLfoRate = .02 + 29 * i / (sr * .5);
                            now.configure(p);
                            old.configure(p);
                        }
                        double x = .8 * std::sin(2 * anks::pi * 1000 * i / sr) +
                                   .1 * std::sin(2 * anks::pi * 7193 * i / sr);
                        double a = now.next(x, p), b = old.next(x, p);
                        check(std::isfinite(a) && std::isfinite(b), "semi-modular control sweep nonfinite");
                        outputError = std::max(outputError, std::abs(a - b));
                    }
                }
    check(outputError < 1e-8, "semi-modular approximation changed response");
    std::cout << "PASS: tangent maximum error " << tangentError << ", clip error " << clipError
              << ", semi-modular response error " << outputError
              << "; monotonic/bounded table and unchanged strong-drive path.\n";
}
