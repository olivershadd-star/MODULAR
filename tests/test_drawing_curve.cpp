#ifdef NDEBUG
#undef NDEBUG
#endif
#include "DrawingCurve.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace anks::performance;
double average(const Drawing& d) {
    double mean = 0;
    for (int i = 0; i < drawResolution; ++i)
        mean += d.at(double(i) / drawResolution) / drawResolution;
    return mean;
}
double variation(const Drawing& d) {
    double energy = 0, mean = average(d);
    for (int i = 0; i < drawResolution; ++i)
        energy += std::pow(d.at(double(i) / drawResolution) - mean, 2);
    return energy;
}
void checkSmoothing() {
    Drawing d;
    for (int k = 0; k < d.steps(); ++k)
        d.value[size_t(k)] = k % 2 ? .8f : .2f;
    assert(d.at(.01) == d.value[0] && d.at(.07) == d.value[1]);
    const double mean = average(d);
    d.smooth();
    const double first = variation(d);
    d.smooth();
    const double second = variation(d);
    assert(first > second && second > 1);
    d.smooth();
    assert(variation(d) < second && std::abs(average(d) - mean) < 1e-5);
    for (int i = 0; i < 50; ++i)
        d.smooth();
    assert(variation(d) < 1e-8 && std::abs(average(d) - mean) < 1e-5);
    d.fill(.7f);
    d.smooth();
    assert(std::abs(d.at(.33) - .7) < 1e-6);
}
void checkTools() {
    Drawing d;
    d.fill(.2f);
    d.toPoints();
    const int point = d.addPoint(.5, .9);
    assert(point > 0 && std::abs(d.at(.5) - .9) < .001);
    d.nodes[0].tension = .7f;
    d.bake();
    assert(d.at(.25) < .5);
    assert(!d.erasePoint(0) && !d.erasePoint(d.nodeCount - 1));
    assert(d.erasePoint(point));
    d.smooth();
    auto noUnusedNodes = d;
    noUnusedNodes.nodes = {};
    assert(noUnusedNodes == d);
    d.fill(.3f);
    d.stroke(0, .1f, 2048, .9f);
    assert(std::abs(d.at(.5) - .5) < .001);
    for (int shape = 0; shape < 6; ++shape) {
        d.preset(shape);
        for (auto v : d.table)
            assert(std::isfinite(v) && v >= 0 && v <= 1);
    }
}
void checkHistory() {
    Drawing d;
    d.preset(3);
    DrawHistory history;
    history.bind(d);
    history.remember();
    history.current.fill(.65f);
    assert(history.undo() && history.current == d);
    assert(history.redo() && std::abs(history.current.at(.2) - .65) < .001);
    history.current.locked = true;
    assert(!history.undo());
    Drawing legacy;
    legacy.shape = drawCurve;
    legacy.value[0] = .2f;
    legacy.value[1] = .8f;
    assert(std::abs(legacy.at(1. / 16) - .5) < 1e-6);
}
int main() {
    checkSmoothing();
    checkTools();
    checkHistory();
    std::cout << "PASS drawing: legacy steps, progressive smoothing, mean, points, tension, strokes, forms\n";
}
