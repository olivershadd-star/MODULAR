#pragma once
// Inclus dans modular_screens, apres la declaration de FilesCase.
inline Page FilesCase::bankPage() {
    Page page;
    page.tab = "Atelier";
    page.list = true;
    page.caption = [this] {
        return bankCaption.isEmpty() ? processor.currentPresetName() : bankCaption;
    };
    return page;
}
inline void FilesCase::refreshBank() {
    static const juce::StringArray families{"Toutes", "Basses", "Stabs et plucks", "Nappes",
                                            "Percussions", "Textures", "Mes sons"};
    std::vector<Row> rows;
    rows.push_back({"Famille", [this] { return families[bankFamily]; }, [this](int d) {
                        bankFamily = (bankFamily + d + families.size()) % families.size();
                        juce::Component::SafePointer<FilesCase> safe(this);
                        juce::MessageManager::callAsync([safe] {
                            if (safe)
                                safe->refreshBank();
                        });
                    }, nullptr});
    rows.push_back({"Sauver mon son...", [] { return juce::String("OK"); }, nullptr,
                   [this] { chooseInstrument(true); }});
    rows.push_back({"Ouvrir un son...", [] { return juce::String("OK"); }, nullptr,
                   [this] { chooseInstrument(false); }});
    appendFactorySounds(rows);
    if (bankFamily == 0 || bankFamily == 6)
        appendUserSounds(rows);
    screen.setRows(4, std::move(rows));
    if (menuIsActive() && screen.currentPage() == 4)
        lendToPartner();
}
inline void FilesCase::appendFactorySounds(std::vector<Row>& rows) {
    const auto& bank = anks::factory::bank();
    for (size_t i = 0; i < bank.size(); ++i) {
        const auto& patch = bank[i];
        if (bankFamily == 6)
            continue;
        const auto first = size_t(std::max(0, bankFamily - 1) * 6);
        if (bankFamily > 0 && patch.family != bank[first].family)
            continue;
        Row row{juce::String(int(i + 1)).paddedLeft('0', 2) + " " + juce::String(patch.name),
                [i] {
                    const auto& p = anks::factory::bank()[i];
                    return "MIDI " + juce::String(p.low) + "-" + juce::String(p.high);
                }, nullptr,
                [this, i] {
                    if (processor.loadFactoryPreset(int(i)))
                        bankCaption = "Charge : " + processor.currentPresetName();
                }};
        row.select = [this, i] {
            bankCaption = juce::String::fromUTF8(anks::factory::bank()[i].description.c_str());
        };
        row.knob = false;
        rows.push_back(std::move(row));
    }
}
inline void FilesCase::appendUserSounds(std::vector<Row>& rows) {
    const auto folder = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                            .getChildFile("ANKS Labs/MODULAR/Presets");
    for (const auto& file : folder.findChildFiles(juce::File::findFiles, true, "*.anksres")) {
        Row row{file.getFileNameWithoutExtension(), [] { return juce::String("Personnel"); }, nullptr,
                [this, file] {
                    bankCaption = processor.loadInstrumentPreset(file) ? "Charge : " + file.getFileName()
                                                                      : "Lecture impossible";
                }};
        row.knob = false;
        rows.push_back(std::move(row));
    }
}
inline void FilesCase::chooseInstrument(bool saving) {
    const auto folder = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                            .getChildFile("ANKS Labs/MODULAR/Presets");
    if (saving && folder.createDirectory().failed())
        return;
    chooser = std::make_unique<juce::FileChooser>(saving ? "Sauver un son" : "Charger un son",
                                                 folder, "*.anksres");
    int flags = saving ? juce::FileBrowserComponent::saveMode : juce::FileBrowserComponent::openMode;
    flags |= juce::FileBrowserComponent::canSelectFiles;
    if (saving)
        flags |= juce::FileBrowserComponent::warnAboutOverwriting;
    juce::Component::SafePointer<FilesCase> safe(this);
    chooser->launchAsync(flags, [safe, saving](const juce::FileChooser& result) {
        if (!safe || result.getResult() == juce::File{})
            return;
        auto file = result.getResult();
        if (saving)
            file = file.withFileExtension("anksres");
        const bool ok = saving ? safe->processor.saveInstrumentPreset(file)
                               : safe->processor.loadInstrumentPreset(file);
        safe->bankCaption = ok ? (saving ? "Son sauvegarde" : "Charge : " + file.getFileName())
                               : "Lecture ou ecriture impossible";
        safe->refreshBank();
    });
}
