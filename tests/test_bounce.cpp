#include "BounceCapture.h"
#include <stdexcept>
#include <cstdlib>
#include <iostream>
#include <new>
static bool forbid = false;
void* operator new(size_t n) {
    if (forbid)
        std::abort();
    if (auto* p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept {
    std::free(p);
}
void operator delete(void* p, size_t) noexcept {
    std::free(p);
}
using B = anks::performance::BounceCapture;
void check(bool ok) {
    if (!ok)
        throw std::runtime_error("bounce test failed");
}
int main() {
    for (double sr : {44100., 48000., 96000.})
        for (double bpm : {97., 120., 137.})
            for (int bars : {1, 2, 4, 8}) {
                const auto frames = B::frameCount(sr, bpm, bars);
                check(frames > 0);
                B b;
                std::vector<float> buffer(frames * 2);
                b.arm(std::move(buffer), sr, bpm, bars, 3.8, true);
                const double delta = bpm / (60 * sr);
                double beat = 3.8;
                size_t recording = 0;
                bool saw = false;
                size_t blocks = 0;
                forbid = true;
                while (b.state() != B::Ready) {
                    if (++blocks > frames / 64 + 2000)
                        std::abort();
                    b.block(true, bpm, beat, sr, false);
                    for (int i = 0; i < 127; ++i) {
                        const bool capture = beat + delta * 1e-5 >= 4 && recording < frames;
                        if (capture) {
                            ++recording;
                            saw = true;
                        }
                        b.push(.125f, -.375f, true);
                        beat += delta;
                    }
                }
                forbid = false;
                check(saw && recording == frames);
                auto audio = b.take();
                check(audio.size() == 2 * frames);
                for (size_t i = 0; i < frames; ++i)
                    check(audio[i * 2] == .125f && audio[i * 2 + 1] == -.375f);
            }
    B b;
    auto arm = [&] {
        b.arm(std::vector<float>(B::frameCount(48000, 120, 1) * 2), 48000, 120, 1, 0, false);
    };
    arm();
    b.block(false, 120, 0, 48000, false);
    for (int i = 0; i < 100; ++i)
        b.push(1, 1, false);
    check(b.state() == B::Armed);
    b.block(true, 120, 0, 48000, false);
    b.push(.1f, .2f, true);
    check(b.state() == B::Recording);
    b.block(false, 120, 0, 48000, false);
    check(b.state() == B::Stopped);
    b.take();
    arm();
    b.block(true, 121, 0, 48000, false);
    check(b.state() == B::TempoChanged);
    b.take();
    arm();
    b.block(true, 120, 0, 96000, false);
    check(b.state() == B::Interrupted);
    b.take();
    arm();
    b.block(true, 120, 0, 48000, true);
    check(b.state() == B::Muted);
    b.take();
    arm();
    b.block(true, 120, 0, 48000, false);
    b.push(1, 1, true);
    b.block(true, 120, 4, 48000, false);
    check(b.state() == B::Interrupted);
    b.take();
    arm();
    b.abort();
    check(b.state() == B::Cancelled);
    b.take();
    check(!B::frameCount(48000, 20, 8));
    check(!B::frameCount(192000, 60, 8));
    check(!B::frameCount(48000, 120, 3));
    check(!B::frameCount(0, 120, 1));
    std::cout
        << "bounce capture: musical boundaries, stereo, limits, cancellation and no audio allocation PASS\n";
}
