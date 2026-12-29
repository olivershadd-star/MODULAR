#include "ControlSuiteModel.h"
#include "RackTypes.h"
namespace Module = anks::Module;
#include <iostream>
#include <stdexcept>

void check(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void checkPages() {
    std::vector<std::string> all;
    for (int i = 0; i < 20; ++i)
        all.push_back("p" + std::to_string(i));
    const std::vector<std::string> visible{"p2", "p4", "p6", "p8", "p10", "p12", "p14", "p16"};
    const auto first = modular_control::complementPage(all, visible, 0);
    const auto second = modular_control::complementPage(all, visible, 1);
    check(first.size() == 8 && second.size() == 4, "complement page sizes");
    check(first[2] == "p3" && second.back() == "p19", "raw skip instead of visible IDs");
    for (const auto& id : first)
        check(std::find(visible.begin(), visible.end(), id) == visible.end(), "duplicate visible knob");
    check(modular_control::complementPage(all, visible, -1).empty(), "negative page accepted");
    check(modular_control::complementPage(all, visible, 1000000).empty(), "overflow page accepted");
    all.resize(18);
    check(modular_control::complementPage(all, visible, 1).size() == 2, "18-parameter complement");
    all.resize(12);
    const std::vector<std::string> custom{"p0", "p1", "p3", "p4", "p5", "p7", "p9", "p11"};
    const std::vector<std::string> four{"p2", "p6", "p8", "p10"};
    check(modular_control::complementPage(all, custom, 0) == four, "12-parameter custom face");
}
void checkIdentity() {
    modular_control::SuiteModel model;
    model.update(0, Module::Granular, "grain-original");
    model.update(1, Module::Control1, "control-original");
    check(model.link(1, 0), "link rejected");
    check(model.target(1) == 0, "wrong linked instance");
    model.update(0, Module::Granular, "ignored-same-type");
    check(model.target(1) == 0, "refresh changed identity");
    auto copy = model;
    copy.update(0, Module::Empty, "removed");
    copy.update(0, Module::Granular, "grain-replacement");
    check(copy.target(1) == -1 && copy.bindings[1].enabled, "replacement silently retargeted");
    check(model.target(1) == 0, "copy changed original");
    model.update(2, Module::Control1, "control-two");
    check(model.link(2, 0) && model.bindings[2].page == 1, "successive pages overlap");
    check(model.link(1, 0) && model.bindings[1].page == 0, "relinking same target changed page");
    for (int i = 0; i < 20; ++i) {
        model.update(1, Module::Empty, "deleted-" + std::to_string(i));
        model.update(1, Module::Control1, "copy-" + std::to_string(i));
        check(model.link(1, 0) && model.bindings[1].page == 0, "page holes grew past save limit");
    }
    check(!model.link(1, 1) && !model.link(12, 0), "invalid control link accepted");
    model.update(1, Module::Empty, "control-deleted");
    check(!model.bindings[1].enabled, "deleted control retained binding");
}
int main() {
    try {
        checkPages();
        checkIdentity();
        std::cout << "PASS: complement pages, persistent targets, deletion and copy isolation\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
