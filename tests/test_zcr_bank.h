#pragma once
void zcrBankTests() {
    check(mcr7::zcrPresetCount == 200, "ZCR bank must contain all 200 presets");
    auto bank = std::make_unique<ToneBank>();
    bank->prepare(48000);
    auto* source = bank->pointers()[0];
    int types = 0;
    for (int p = 0; p < mcr7::zcrPresetCount; ++p) {
        mcr7::ToneData data;
        mcr7::loadZcrTone(data, p);
        for (int i = 0; i < mcr7::kNumPartials; ++i)
            if (data.getP(i, mcr7::PartialP::Switch))
                types |= 1 << data.getP(i, mcr7::PartialP::OscType);
        allocations = 0;
        trackAlloc = true;
        source->start(60, .7, 0, 6 + p, 120);
        double energy = 0;
        for (int i = 0; i < 24000; ++i) {
            const auto x = source->next();
            check(std::isfinite(x.left) && std::isfinite(x.right), "ZCR nonfinite output");
            energy += x.left * x.left + x.right * x.right;
        }
        source->release();
        source->reset();
        trackAlloc = false;
        check(allocations == 0, "ZCR allocated during note/render/release");
        if (energy <= 1e-10)
            throw std::runtime_error(std::string("silent ZCR preset: ") + mcr7::zcrName(p));
    }
    using namespace mcr7::Choices;
    for (int type : {OscVA, OscSuperSaw, OscNoise, OscFM, OscWT, OscPluck, OscMetal})
        check(types & (1 << type), "ZCR source family missing from bank");
    check(std::string(mcr7::zcrName(0)) == "SUB RUMBLE"
          && std::string(mcr7::zcrCategory(199)) == "ORGANIC", "ZCR bank order changed");
}
