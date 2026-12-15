#define anks before
#include ANKS_REFERENCE_ENGINE
#undef anks
#include "Engine.h"
#include <ctime>
#include <iostream>
#include <memory>
#include <array>
#if defined(__SSE__) || defined(_M_X64)
#include <xmmintrin.h>
#endif
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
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
template <class P> void setup(P& p, int type) {
    p.type = std::min(type, 13);
    p.mix = 1;
    p.smDrone = true;
    p.freezeHold = true;
    if (type == 14) {
        p.type = 2;
        p.filterMode = 4;
        p.eqGain[1] = 6;
    }
    if (type == 15) {
        p.type = 1;
        p.body[1].on = false;
    }
    if (type == 16) {
        p.type = 3;
        p.distoMode = 2;
    }
}
template <class M, class P> double block(std::array<M, 9>& m, P& p, int offset) {
    for (auto& v : m)
        v.configure(p, 110, 120, 0);
    double sum = 0;
    for (int i = 0; i < 128; ++i) {
        double x = .05 * std::sin(2 * anks::pi * 220 * (offset + i) / 48000.);
        for (auto& v : m) {
            auto y = v.next({x, .7 * x});
            sum += y.left + y.right;
        }
    }
    return sum;
}
// Offline paired module benchmark. Types 14/15/16 are EQ, one body OFF, wavefold.
int main() {
#if defined(__SSE__) || defined(_M_X64)
    _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
    std::cout << "rep,type,before_cpu_us,after_cpu_us,checksum\n";
    for (int rep = 0; rep < 3; ++rep)
        for (int type = 1; type <= 16; ++type) {
            auto a = std::make_unique<std::array<before::StereoRackModule, 9>>();
            auto b = std::make_unique<std::array<anks::StereoRackModule, 9>>();
            before::RackParameters p;
            anks::RackParameters q;
            setup(p, type);
            setup(q, type);
            for (auto& m : *a)
                m.prepare(48000);
            for (auto& m : *b)
                m.prepare(48000);
            double sums = 0, ta = 0, tb = 0;
            int n = 0;
            for (int offset = 0; offset < 48000; offset += 128) {
                auto run = [&](int who) {
                    auto start = cpuMicros();
                    if (who == 0)
                        sums += block(*a, p, offset);
                    else
                        sums += block(*b, q, offset);
                    double us = cpuMicros() - start;
                    if (who == 0)
                        ta += us;
                    else
                        tb += us;
                };
                if ((n + rep) % 2) {
                    run(1);
                    run(0);
                } else {
                    run(0);
                    run(1);
                }
                ++n;
            }
            std::cout << rep << ',' << type << ',' << ta / n << ',' << tb / n << ',' << sums << '\n';
        }
}
