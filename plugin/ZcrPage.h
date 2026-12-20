#pragma once
// Included within modular_screens, after FilesCase.
inline void FilesCase::chooseZcrPreset(int index) {
    auto* p = processor.state.getParameter("zcr_preset");
    p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1(float(index)));
    p->endChangeGesture();
    processor.chooseZcrSource();
}
inline Page FilesCase::zcrPage() {
    Page page{"ZCR", {}};
    page.list = true;
    page.rows.push_back(textRow("Banque RMC7", "200 presets / 8 familles"));
    page.rows.push_back(parameterRow(processor.state, "zcr_preset", "Preset ZCR", [](float value) {
        return juce::String(int(value) + 1) + " / " + mcr7::zcrName(int(value));
    }));
    page.rows.push_back({"Famille", [this] {
        const int preset = int(processor.state.getRawParameterValue("zcr_preset")->load());
        return juce::String(mcr7::zcrCategory(preset));
    }, nullptr, nullptr});
    page.rows.push_back(textRow("Source", "Tone seule / sans MFX"));
    page.rows.push_back({"Activer ZCR", [] { return juce::String("OK"); }, nullptr,
        [this] { processor.chooseZcrSource(); }});
    for (int i = 0; i < mcr7::zcrPresetCount; ++i) {
        Row row{juce::String(i + 1) + "  " + mcr7::zcrName(i), [this, i] {
            return processor.state.getRawParameterValue("zcr_preset")->load() == float(i)
                ? juce::String("Selectionne") : juce::String(mcr7::zcrCategory(i));
        }, nullptr, [this, i] { chooseZcrPreset(i); }};
        row.select = [this, i] { chooseZcrPreset(i); };
        row.clickToOpen = true;
        page.lent.push_back(std::move(row));
    }
    page.lentTitle = "ZCR / 200 presets RMC7";
    return page;
}
