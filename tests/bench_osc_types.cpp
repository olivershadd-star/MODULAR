// MODULAR 1.16.0 : cout de chaque type d'oscillateur, A et B du meme type, 8 voix qui sonnent, sans rack.
// Compare au melange d'avant (1.15, oscillateur A seul) : rapport > 1 = plus lourd.
#include "Engine.h"
#include <chrono>
#include <cstdio>
#include <memory>
static double measure(anks::OscType type, bool legacy) {
    auto e = std::make_unique<anks::Engine>();
    auto& p = e->parameters;
    p.morphSource = true;
    p.bodiesOn = false;
    p.polyphony = 8;
    if (!legacy) {
        p.chassis[anks::osc_layout] = 1;
        p.chassis[anks::ob_level] = -6;
        p.setOscType(0, type);
        p.setOscType(1, type);
    }
    e->prepare(48000);
    const int frames = 48000 * 2;
    const auto start = std::chrono::steady_clock::now();
    double sink = 0;
    for (int n = 0; n < frames; ++n) {
        if (n % 128 == 0)
            e->beginBlock();
        if (n == 0)
            for (int k = 0; k < 8; ++k)
                e->noteOn(48 + 3 * k, 1, 1);
        sink += e->next();
    }
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    if (sink == 12345)
        std::puts("");
    return seconds / (frames / 48000.) * 100;
}
int main() {
    const double reference = measure(anks::OscType::Historique, true);
    std::printf("Melange 1.15 (A seul, 8 voix) : %.2f %% d'un coeur\n", reference);
    for (int t = 0; t < anks::oscTypeCount; ++t) {
        const double load = measure(anks::OscType(t), false);
        std::printf("%-16s A + B, 8 voix : %6.2f %% d'un coeur (x%.1f)\n", anks::oscTypes[size_t(t)].key,
                    load, load / reference);
    }
    return 0;
}
