#define anks before
#include ANKS_REFERENCE_ENGINE
#undef anks
#include "Engine.h"
#include <ctime>
#include <memory>
#include <iostream>
#include <cstdlib>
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
template <class E> void setup(E& e) {
    e.parameters.polyphony = 8;
    e.parameters.rack.enabled = true;
    e.parameters.fm.enabled = true;
    int types[] = {7, 1, 4, 9, 6, 8};
    for (int i = 0; i < 6; ++i)
        e.parameters.rack.modules[i].type = types[i];
    e.prepare(48000);
}
template <class E> double burst(E& e) {
    auto start = cpuMicros();
    e.panic();
    for (int i = 0; i < 9; ++i)
        e.noteOn(48 + i, 1, .2);
    e.beginBlock();
    return cpuMicros() - start;
}
// Preparation only: panic, nine MIDI notes with an eight-voice limit, beginBlock.
int main(int argc, char** argv) {
    int rounds = argc > 1 ? std::atoi(argv[1]) : 10000;
    if (argc > 2 || rounds < 1)
        return 2;
#if defined(__SSE__) || defined(_M_X64)
    _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
    std::cout << "rep,note_events,voice_limit,bursts,before_cpu_us,after_cpu_us\n";
    auto a = std::make_unique<before::Engine>();
    auto b = std::make_unique<anks::Engine>();
    setup(*a);
    setup(*b);
    for (int pass = 0; pass < 3; ++pass) {
        double old = 0, now = 0;
        for (int i = 0; i < rounds; ++i) {
            if (i % 2) {
                now += burst(*b);
                old += burst(*a);
            } else {
                old += burst(*a);
                now += burst(*b);
            }
        }
        std::cout << pass << ",9,8," << rounds << ',' << old / rounds << ',' << now / rounds << '\n';
    }
}
