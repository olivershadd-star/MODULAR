#include "Engine.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <memory>
#include <vector>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#if defined(__SSE__) || defined(_M_X64)
#include <xmmintrin.h>
#endif

namespace {
constexpr double sampleRate = 48000;
constexpr int blockSize = 128, voices = 8, warmBlocks = 750, measuredBlocks = 1000;
using Clock = std::chrono::steady_clock;
double cpuMicros() {
#if defined(_WIN32)
    FILETIME creation, exit, kernel, user;
    if (!GetProcessTimes(GetCurrentProcess(), &creation, &exit, &kernel, &user))
        return 0;
    ULARGE_INTEGER k, u;
    k.LowPart = kernel.dwLowDateTime;
    k.HighPart = kernel.dwHighDateTime;
    u.LowPart = user.dwLowDateTime;
    u.HighPart = user.dwHighDateTime;
    return double(k.QuadPart + u.QuadPart) / 10.;
#else
    return 1e6 * double(std::clock()) / CLOCKS_PER_SEC;
#endif
}
void controls(anks::RackParameters& p, bool dense, bool sweep, int block) {
    const double t = .5 - .5 * std::cos(2 * anks::pi * block / measuredBlocks);
    p.grainSize = dense ? .25 : .08;
    p.density = dense ? 64 : 20;
    p.position = dense ? .1 : .3;
    p.scatter = dense ? .8 : .1;
    p.pitch = dense ? 12 : 0;
    p.grainWidth = dense ? 1 : .6;
    p.grainScan = dense ? .5 : 1;
    if (sweep) {
        p.grainSize = dense ? .12 + .13 * t : .02 + .1 * t;
        p.density = dense ? 32 + 32 * t : 4 + 28 * t;
        p.position = dense ? .005 + .25 * t : .02 + .4 * t;
        p.scatter = dense ? .5 + .5 * t : .05 + .3 * t;
        p.pitch = dense ? -12 + 24 * t : -7 + 14 * t;
        p.grainWidth = t;
        p.grainScan = -1 + 3 * t;
    }
}
} // namespace

// Standalone diagnostic, not a unit test or an Ableton CPU percentage.
// configure() and eight independent stereo DSP states are measured. Inputs are
// precomputed; allocations, prepare(), startup and two seconds of warmup are not.
int main() {
#if defined(__SSE__) || defined(_M_X64)
    _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
    std::vector<anks::Stereo> input(size_t(warmBlocks + measuredBlocks) * blockSize);
    for (size_t n = 0; n < input.size(); ++n) {
        double t = double(n) / sampleRate;
        input[n] = {.1 * std::sin(2 * anks::pi * 220 * t) + .03 * std::sin(2 * anks::pi * 887 * t),
                    .09 * std::sin(2 * anks::pi * 227 * t) + .02 * std::sin(2 * anks::pi * 1451 * t)};
    }
    std::cout
        << "mode,preset,sweep,voices,sample_rate,block_size,warmup_blocks,measured_blocks,cpu_mean_us,wall_mean_us,wall_p99_us,wall_max_us,peak,energy,lr_energy\n";
    std::cout << std::fixed << std::setprecision(6);
    for (int mode = 0; mode <= 3; ++mode)
        for (bool dense : {false, true})
            for (bool sweep : {false, true}) {
                auto modules = std::make_unique<std::array<anks::StereoRackModule, voices>>();
                anks::RackParameters p;
                p.type = 4;
                p.mix = 1;
                p.modernDsp = mode != 0;
                p.grainMode = mode;
                controls(p, dense, sweep, 0);
                for (auto& m : *modules) {
                    m.prepare(sampleRate);
                    m.configure(p, 220, 120, 0, true);
                    m.setGate(true);
                }
                auto render = [&](int block, bool measure, double& peak, double& energy, double& stereo) {
                    controls(p, dense, sweep, measure ? block - warmBlocks : 0);
                    const double ppq = double(block * blockSize) * 120 / (60 * sampleRate);
                    auto start = Clock::now();
                    for (auto& m : *modules)
                        m.configure(p, 220, 120, ppq);
                    for (int n = 0; n < blockSize; ++n) {
                        const auto x = input[size_t(block * blockSize + n)];
                        for (auto& m : *modules) {
                            const auto y = m.next(x);
                            if (!std::isfinite(y.left) || !std::isfinite(y.right))
                                return -1.;
                            if (measure) {
                                peak = std::max({peak, std::abs(y.left), std::abs(y.right)});
                                energy += y.left * y.left + y.right * y.right;
                                stereo += (y.left - y.right) * (y.left - y.right);
                            }
                        }
                    }
                    return std::chrono::duration<double, std::micro>(Clock::now() - start).count();
                };
                double peak = 0, energy = 0, stereo = 0;
                for (int b = 0; b < warmBlocks; ++b)
                    if (render(b, false, peak, energy, stereo) < 0)
                        return 2;
                std::vector<double> times(size_t(measuredBlocks), 0);
                const double cpuStart = cpuMicros();
                for (int b = 0; b < measuredBlocks; ++b) {
                    times[size_t(b)] = render(warmBlocks + b, true, peak, energy, stereo);
                    if (times[size_t(b)] < 0)
                        return 2;
                }
                const double cpu = (cpuMicros() - cpuStart) / measuredBlocks;
                double sum = 0;
                for (double t : times)
                    sum += t;
                std::sort(times.begin(), times.end());
                std::cout << mode << ',' << (dense ? "dense" : "neutral") << ',' << sweep << ',' << voices
                          << ',' << int(sampleRate) << ',' << blockSize << ',' << warmBlocks << ','
                          << measuredBlocks << ',' << cpu << ',' << sum / measuredBlocks << ','
                          << times[size_t(measuredBlocks * .99)] << ',' << times.back() << ',' << peak << ','
                          << energy << ',' << stereo << '\n';
            }
}
