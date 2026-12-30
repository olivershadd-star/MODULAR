#include "MacroControlModel.h"
#include "ControlSuiteModel.h"
#include "PerformanceCore.h"
#include <iostream>
#include <stdexcept>
void check(bool b, const char* text) {
    if (!b)
        throw std::runtime_error(text);
}
int main() {
    try {
        check(modular_macro::count == 32 && modular_macro::banks == 4, "four banks of eight required");
        modular_macro::Pickup pickup;
        pickup.reset();
        check(!pickup.accept(.1f, .7f) && !pickup.accept(.4f, .7f), "pickup jumped to hardware value");
        check(pickup.accept(.8f, .7f) && pickup.accept(.2f, .7f), "pickup did not catch crossing");
        modular_control::SuiteModel model;
        model.update(0, anks::Module::Resonator, "first");
        model.update(1, anks::Module::Control1, "control");
        check(model.link(1, 0), "identity fixture");
        model.renew(0, anks::Module::Resonator, "replacement");
        check(model.target(1) == -1, "same-type replacement reused old identity");
        anks::RackParameters module;
        module.type = anks::Module::Granular;
        anks::performance::apply(module, 137, .75);
        check(std::abs(module.grainScan - 1.) < 1e-6, "hidden grain scan mapping failed");
        anks::performance::apply(module, 12, .25);
        check(module.body[1].decay > .05 && module.body[1].decay < 8,
              "hidden second-body control mapping failed");
        std::cout << "PASS: four banks, pickup crossing and same-type identity invalidation.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
