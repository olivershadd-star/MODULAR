#pragma once
// 1.18.0 : la Vie du moteur. Un seul bouton (life_engine) dose l'ensemble ; rien ne touche aux briques.
// Ce n'est pas une modulation : c'est un circuit imparfait, dont les pieces agissent les unes sur les autres.
//  - chaque voix est une « carte » avec ses petits defauts, toujours les memes ;
//  - une chaleur commune, tres lente, monte quand le moteur travaille et fait bouger toutes les cartes,
//    chacune a sa facon ; elle continue d'une note a l'autre ;
//  - l'alimentation flechit quand le son est fort ;
//  - le melange et l'ampli resistent (saturation douce), avec une memoire de ce qui vient de passer ;
//  - un souffle tres bas nait avant le melange et traverse tout.
// Aucune allocation pendant le calcul.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "DriftDsp.h"
namespace anks {
// Les defauts fixes d'une voix (-1 a 1) : ils ne changent jamais, comme ceux d'une vraie carte.
struct LifeCard {
    uint32_t seed = 1;
    std::array<double, 3> tune{}, heat{}, envelope{};
    double level = 0, bias = 0, push = 0, hiss = 0;
    void build(int voice) {
        seed = drift::scramble(uint32_t(voice) * 2654435761u + 0xa17a5u);
        for (int k = 0; k < 3; ++k) {
            tune[size_t(k)] = drift::unit(seed, 10 + k);
            heat[size_t(k)] = .45 + .55 * drift::unit(seed, 20 + k);
            envelope[size_t(k)] = drift::unit(seed, 30 + k);
        }
        level = drift::unit(seed, 40);
        bias = drift::unit(seed, 41);
        push = drift::unit(seed, 42);
        hiss = drift::unit(seed, 43);
    }
};
// Ce que toutes les voix partagent : la chaleur et l'alimentation.
class LifeShared {
public:
    void prepare(double sr, uint32_t instance) {
        rate = sr;
        seed = drift::scramble(instance ^ 0x51f3a7u);
        // Chaque exemplaire demarre a un autre moment de sa vie.
        clock = (drift::unit(seed, 1) + 1) * 5000;
        attack = 1 - std::exp(-1 / (rate * .004));
        release = 1 - std::exp(-1 / (rate * .14));
        reset();
    }
    void reset() {
        fast = mean = 0;
        warm = .35;
        count = 0;
        update();
    }
    // Niveau total des sources, a chaque echantillon.
    void push(double level) {
        fast += (level > fast ? attack : release) * (level - fast);
        mean += level;
        if (++count >= step) {
            const double seconds = count / rate;
            const double target = std::min(1., 2.2 * mean / count);
            // Ca chauffe plus vite que ca ne refroidit.
            warm += (target - warm) * (1 - std::exp(-seconds / (target > warm ? 35. : 80.)));
            clock += seconds;
            mean = 0;
            count = 0;
            update();
        }
    }
    double heat() const { return heatNow; }
    double sag() const { return std::min(1., fast * 1.4); }
    double time() const { return clock; }

private:
    static constexpr int step = 64;
    // La chaleur du travail, plus l'air de la piece : trois mouvements dont les durees ne retombent
    // jamais ensemble.
    void update() {
        const double room = .5 * drift::glide(seed ^ 0x11u, clock / 23.7) +
                            .3 * drift::glide(seed ^ 0x22u, clock / 61.3) +
                            .2 * drift::glide(seed ^ 0x33u, clock / 9.1);
        heatNow = std::clamp(1.3 * (warm - .35) + .7 * room, -1., 1.);
    }
    double rate = 48000, attack = .01, release = .001, fast = 0, mean = 0, warm = .35, heatNow = 0, clock = 0;
    uint32_t seed = 1;
    int count = 0;
};
// Un etage qui resiste : plus le son est fort, plus il plie. x / racine(1 + x2), calcule par sa primitive
// pour ne pas ajouter de repliement numerique.
// En simple precision : l'ecart reste sous -130 dB et le calcul coute deux fois moins.
class FrictionStage {
public:
    void rest(double bias) {
        previous = float(bias);
        area = std::sqrt(1 + previous * previous);
    }
    // inverse = 1 / gain, calcule une fois pour toutes par l'appelant.
    double next(double x, float gain, float inverse, float bias) {
        const float now = gain * float(x) + bias;
        const float areaNow = std::sqrt(1 + now * now);
        // (racine(1 + a2) - racine(1 + b2)) / (a - b), ecrit sans division par un ecart presque nul.
        const float y = (now + previous) / (areaNow + area);
        previous = now;
        area = areaNow;
        // Le point de repos est petit : ses deux premiers termes suffisent.
        return double((y - bias * (1 - .5f * bias * bias)) * inverse);
    }

private:
    float previous = 0, area = 1;
};
// La vie d'une voix : les ecarts de ses oscillateurs, puis les deux etages (melange et ampli).
class VoiceLife {
public:
    void prepare(double sr, int voice) {
        rate = sr;
        card.build(voice);
        noise = card.seed | 1u;
        charging = 1 - std::exp(-1 / (rate * .06));
        blocking = 1 - std::exp(-2 * 3.14159265358979323846 * 4 / rate);
        charge = warm = dc = pink = level = 0;
        last = -1;
    }
    void connect(const LifeShared* s) { shared = s; }
    void setAmount(double a) {
        amount = shared ? std::clamp(a, 0., 1.) : 0;
        blend = std::min(1., amount / .08);
        hissGain = .0011 * std::pow(amount, 1.5) * (1 + .5 * card.hiss);
    }
    bool on() const { return amount > 0; }
    // Nouvelle note : les memoires ne repartent pas de zero, elles ont juste eu le temps de se calmer.
    void start() {
        level = 0;
        if (!on())
            return;
        const double away = last < 0 ? 1e9 : std::max(0., shared->time() - last);
        warm *= std::exp(-away / 9);
        charge *= std::exp(-away / .25);
        dc = 0;
        refresh();
        mixer.rest(mixBias);
        amplifier.rest(ampBias);
    }
    // Ecart d'un oscillateur en centiemes de demi-ton (0 = A, 1 = B, 2 = sous-oscillateur).
    double cents(int osc) const {
        if (!on())
            return 0;
        const auto k = size_t(osc);
        static constexpr std::array<double, 3> period{{13.3, 19.9, 31.7}};
        const double own = drift::wander(card.seed ^ uint32_t(0x100 + osc), shared->time() / period[k]);
        return amount * (4.5 * card.tune[k] + 6 * card.heat[k] * shared->heat() + 3.5 * own -
                         1.5 * warm * card.heat[k] - 1.8 * shared->sag());
    }
    double envelopeScale(int stage, double chance) const {
        return 1 + amount * (.07 * card.envelope[size_t(stage)] + .05 * chance);
    }
    double levelScale(double chance) const { return 1 + amount * (.06 * card.level + .04 * chance); }
    // L'attaque garde sa frappe : la phase de depart ne bouge que d'un vingtieme de tour au plus.
    double startPhase(double chance) const { return amount * .05 * (chance + 1) * .5; }
    // Une trace de l'autre oscillateur passe par l'alimentation (en tours de cycle).
    double leak(double other) const { return amount * .012 * other; }
    // Tous les 128 echantillons : la chaleur de la voix et les reglages lents des etages.
    void refresh() {
        const double now = shared->time();
        const double seconds = last < 0 ? 0 : std::max(0., now - last);
        last = now;
        warm += (std::min(1., 3 * level) - warm) * (1 - std::exp(-seconds / 6));
        const double heat = shared->heat();
        mixGain = .7 + amount * (1.9 + .35 * card.push + .25 * heat);
        ampGain = .5 + amount * (1.4 - .3 * card.push + .2 * warm);
        mixBias = amount * (.13 + .05 * card.bias + .04 * heat);
        ampBias = -amount * (.07 - .03 * card.bias + .03 * warm);
        mixInverse = 1 / mixGain;
        ampInverse = 1 / ampGain;
        hissNow = hissGain * (1 + .35 * heat);
        makeup = 1 + .13 * amount;
    }
    // Le melange des oscillateurs : le souffle entre avec eux, puis tout frotte ensemble.
    double mix(double x) {
        noise ^= noise << 13;
        noise ^= noise >> 17;
        noise ^= noise << 5;
        const double white = double(noise) / 2147483647.5 - 1;
        pink += .12 * (white - pink);
        x += hissNow * (.35 * white + 1.6 * pink);
        const double size = std::abs(x);
        level += .0008 * (size - level);
        // Ce qui vient de passer deplace le point de repos de l'etage.
        charge += charging * (size - charge);
        const double y =
            mixer.next(x, float(mixGain), float(mixInverse), float(mixBias - .3 * amount * charge));
        return x + blend * (y - x);
    }
    // L'ampli, apres l'enveloppe. Quand l'alimentation flechit, il plie plus tot et donne un peu moins.
    double amplify(double x) {
        const double sag = shared->sag();
        const double strain = .3 * amount * sag;
        const double bent =
            amplifier.next(x, float(ampGain * (1 + strain)),
                           float(ampInverse * (1 - strain + strain * strain)), float(ampBias));
        const double y = bent * (1 - .05 * amount * sag);
        const double out = (x + blend * (y - x)) * makeup;
        dc += blocking * (out - dc);
        return out - dc;
    }

private:
    LifeCard card;
    const LifeShared* shared = nullptr;
    FrictionStage mixer, amplifier;
    double rate = 48000, amount = 0, blend = 0, charging = .001, blocking = .0005, charge = 0, warm = 0,
           dc = 0, pink = 0, level = 0, last = -1, mixGain = 1, ampGain = 1, mixInverse = 1, ampInverse = 1,
           mixBias = 0, ampBias = 0, hissGain = 0, hissNow = 0, makeup = 1;
    uint32_t noise = 1;
};
} // namespace anks
