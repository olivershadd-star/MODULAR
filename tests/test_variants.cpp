#include "VariantBank.h"
#include <iostream>
#include <stdexcept>
void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}
juce::ValueTree fixture(const char* audio, int value) {
    juce::ValueTree tree("ANKS3");
    tree.setProperty("audioBase64", audio, nullptr);
    juce::ValueTree parameter("PARAM");
    parameter.setProperty("id", "m1_mix", nullptr);
    parameter.setProperty("value", value, nullptr);
    tree.addChild(parameter, -1, nullptr);
    return tree;
}
void checkCapacity(const juce::ValueTree& first) {
    using namespace modular_variants;
    Bank full;
    full.capture(first);
    for (int i = 1; i < count; ++i)
        require(full.duplicate({}) == i, "capacity filled too early");
    require(full.duplicate({}) == -1 && full.active == 15, "full bank replaced an entry");
    auto invalid = full.encode();
    invalid.getChild(0).setProperty("index", "bad", nullptr);
    require(!Bank::decode(invalid, full) && full.active == 15, "bad index changed bank");
    invalid = full.encode();
    invalid.setProperty("active", "1.5", nullptr);
    require(!Bank::decode(invalid, full), "fractional active index accepted");
}
#include "test_arranger_model.h"
#include "test_arranger_playback.h"
int main() {
    using namespace modular_variants;
    try {
        checkArrangerModel();
        checkArrangerPlayback();
        Bank bank;
        auto first = fixture("c2hhcmVk", 10);
        bank.capture(first);
        require(bank.duplicate("Variation 2") == 1, "duplicate failed");
        auto second = bank.snapshot(1);
        second.getChild(0).setProperty("value", 80, nullptr);
        bank.capture(second);
        bank.capture(fixture(juce::String("c2hhcmVk").toRawUTF8(), 80));
        require(bank.states[0]["audioBase64"].toString().toRawUTF8()
                    == bank.states[1]["audioBase64"].toString().toRawUTF8(),
                "identical audio is not shared in memory after recapture");
        require(int(bank.snapshot(0).getChild(0)["value"]) == 10, "original changed");
        auto encoded = bank.encode();
        require(encoded.getChildWithName("RESOURCES").getNumChildren() == 1,
                "identical audio was duplicated");
        Bank restored;
        encoded = juce::ValueTree::fromXml(*encoded.createXml());
        require(Bank::decode(encoded, restored), "bank did not reopen from XML");
        require(restored.active == 1 && restored.name(1) == "Variation 2", "selection lost");
        require(restored.snapshot(0)["audioBase64"] == "c2hhcmVk", "audio reference lost");
        restored.capture(fixture("bmV3", 90));
        require(restored.snapshot(0)["audioBase64"] == "c2hhcmVk", "rebounce replaced original");
        require(restored.encode().getChildWithName("RESOURCES").getNumChildren() == 2,
                "new audio was not isolated");
        encoded.getChildWithName("RESOURCES").removeAllChildren(nullptr);
        require(!Bank::decode(encoded, restored), "dangling resource accepted");
        require(restored.snapshot(1)["audioBase64"] == "bmV3", "invalid bank mutated destination");
        require(Bank::decode({}, restored) && !restored.enabled(), "legacy state was not neutral");
        checkCapacity(first);
        std::cout << "variant isolation, resource sharing, recall and rejection passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
