#include "Engine.h"
#include <chrono>
#include <ctime>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include <iostream>
#include <memory>
#include <vector>
#include <algorithm>
#if defined(__SSE__) || defined(_M_X64)
#include <xmmintrin.h>
#endif
double processCpuMicros() {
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
// Offline diagnostic: independent stereo modules, 48 kHz / 128 samples, one or nine voices.
// Wall-clock outliers include scheduling. CPU time is process time, not Live CPU %.
int main() {
#if defined(__SSE__) || defined(_M_X64)
    _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
    std::cout << "type,voices,sweep,cpu_mean_us,mean_us,p99_us,max_us,peak\n";
    for (int type = 1; type <= 19; ++type)
        for (int voices : {1, 9})
            for (bool sweep : {false, true}) {
                auto modules = std::make_unique<std::array<anks::StereoRackModule, 9>>();
                anks::RackParameters p;
                p.type = type;
                p.mix = 1;
                p.freezeHold = true;
                p.smDrone = true;
                for (int v = 0; v < voices; ++v) {
                    (*modules)[v].prepare(48000);
                    (*modules)[v].configure(p, anks::midiHz(40 + v), 120, 0, true);
                    (*modules)[v].setGate(true);
                }
                std::vector<double> times;
                double peak = 0, cpuTotal = 0;
                for (int offset = 0; offset < 24000; offset += 128) {
                    double t = offset / 24000.;
                    if (sweep) {
                        p.body[0].brightness = .1 + .85 * t;
                        p.body[0].decay = .05 + 7.95 * t;
                        p.smResonance = .95 * t;
                        p.smCutoff = 100 + 17000 * t;
                        p.density = 1 + 63 * t;
                        p.grainSize = .01 + .24 * t;
                        p.position = t;
                        p.cutoff = p.smCutoff;
                        p.q = .5 + 11.5 * t;
                        p.drive = 36 * t;
                        p.time = .01 + 1.99 * t;
                        p.feedback = .95 * t;
                        p.rate = .05 + 4.95 * t;
                        p.depth = t;
                        p.shiftHz = -2000 + 4000 * t;
                        p.fxFrequency = 20 + 3980 * t;
                        p.fxFeedback = .95 * t;
                        p.fxBits = 4 + 12 * t;
                        p.fxHold = 1 + 31 * t;
                        p.genIndex = 12 * t;
                        p.genFeedback = .95 * t;
                        p.wtPosition = t;
                        p.wtDepth = t;
                        p.genTune = 24 * t;
                        p.sgDrive = 24 * t;
                        p.sgSpeed = t;
                        p.sgPitch = 24 * t;
                        p.sgRate = .05 + 9.95 * t;
                        p.sgDoppler = t;
                        p.sgFeedback = .95 * t;
                        p.sgNoise = t;
                        p.sgOffset2 = -24 * t;
                        p.sgOffset3 = 24 * t;
                        p.sgWidth = 2 * t;
                    }
                    auto cpuStart = processCpuMicros();
                    auto start = std::chrono::steady_clock::now();
                    for (int v = 0; v < voices; ++v)
                        (*modules)[v].configure(p, anks::midiHz(40 + v), 120, 0);
                    for (int n = 0; n < 128; ++n) {
                        double x = .1 * std::sin(2 * anks::pi * 220 * (offset + n) / 48000.);
                        for (int v = 0; v < voices; ++v) {
                            auto y = (*modules)[v].next({x, x});
                            if (!std::isfinite(y.left))
                                return 2;
                            peak = std::max(peak, std::abs(y.left));
                        }
                    }
                    cpuTotal += processCpuMicros() - cpuStart;
                    times.push_back(
                        std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start)
                            .count());
                }
                double sum = 0;
                for (auto t : times)
                    sum += t;
                std::sort(times.begin(), times.end());
                std::cout << type << ',' << voices << ',' << sweep << ',' << cpuTotal / times.size() << ','
                          << sum / times.size() << ',' << times[size_t(times.size() * .99)] << ','
                          << times.back() << ',' << peak << '\n';
            }
}
