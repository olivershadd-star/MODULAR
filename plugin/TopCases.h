#pragma once
#include "FactoryBank.h"
// MODULAR 1.13.0 : contenu des 4 cases du bandeau du haut. Les reglages sont ceux de l'ancien bandeau,
// ranges dans les pages des ecrans ; aucune fonction n'est retiree.
namespace modular_screens {
// Case 1 : logo, version, taille de l'interface, processeur, MIDI.
class BrandCase final : public juce::Component, private juce::Timer {
public:
    explicit BrandCase(ModularProcessor& p)
        : processor(p), output(p.state, "output", "Sortie"), release(p.state, "release",
                                                                     juce::CharPointer_UTF8("Rel\xc3\xa2"
                                                                                            "chement")),
          life(p.state, "life_engine", "Vie"), transpose(p.state, "transpose", "Transposition"),
          loopLevel(p.state, "loop_level", "Niveau boucles") {
        setComponentID("brand_case");
        // 1.15.1 : les 4 boutons directs du moteur (tout le synthe) vivent sous le logo.
        for (auto* k : {&output, &release, &life, &transpose, &loopLevel})
            addAndMakeVisible(*k);
        addAndMakeVisible(zoom);
        zoom.setComponentID("interface_zoom");
        zoom.addItemList(juce::StringArray{"100 %", "125 %", "150 %"}, 1);
        zoom.setTooltip("Taille de l'interface, retenue d'une ouverture a l'autre");
        addAndMakeVisible(midi);
        midi.setText("MIDI externe / Ableton", juce::dontSendNotification);
        midi.setFont(juce::Font{juce::FontOptions{11.f}});
        midi.setColour(juce::Label::textColourId, juce::Colour(0xffa59992));
        startTimerHz(6);
    }
    juce::ComboBox zoom;
    void paint(juce::Graphics& g) override;
    void resized() override {
        zoom.setBounds(getWidth() - 92, 14, 80, 22);
        midi.setBounds(12, getHeight() - 30, getWidth() - 24, 18);
        const int w = (getWidth() - 24) / 5;
        int x = 12;
        for (auto* k : {&output, &release, &life, &transpose, &loopLevel}) {
            k->setBounds(x, 56, w, 44);
            x += w;
        }
    }

private:
    ModularProcessor& processor;
    DirectKnob output, release, life, transpose, loopLevel;
    juce::Label midi;
    void timerCallback() override {
        if (isShowing())
            repaint(0, getHeight() - 70, getWidth(), 42);
    }
};
inline void BrandCase::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(.5f);
    g.setColour(panelBack);
    g.fillRoundedRectangle(r, 8);
    g.setColour(panelEdge);
    g.drawRoundedRectangle(r, 8, 1);
    juce::Path mark;
    mark.startNewSubPath(14, 38);
    mark.lineTo(29, 6);
    mark.lineTo(36, 6);
    mark.lineTo(23, 38);
    mark.closeSubPath();
    mark.startNewSubPath(32, 38);
    mark.lineTo(44, 12);
    mark.lineTo(58, 38);
    mark.lineTo(49, 38);
    mark.lineTo(44, 27);
    mark.lineTo(40, 38);
    mark.closeSubPath();
    mark.applyTransform(juce::AffineTransform::translation(0, 6));
    g.setColour(red);
    g.fillPath(mark);
    g.setColour(juce::Colour(0xffded6c7));
    g.setFont(juce::Font{juce::FontOptions{25.f, juce::Font::bold}});
    g.drawText("MODULAR", 70, 10, 150, 30, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xffa59992));
    g.setFont(9);
    g.drawText("ANKS LABS  /  " + juce::String(version), 72, 40, 150, 14, juce::Justification::centredLeft);
    const float load = processor.chassis().audioLoad.load(), peak = processor.chassis().audioLoadPeak.load();
    g.setFont(11);
    g.drawText("Processeur " + juce::String(juce::roundToInt(load * 100)) + " %  |  pic " +
                   juce::String(juce::roundToInt(peak * 100)) + " %  |  retards " +
                   juce::String(juce::int64(processor.chassis().lateCallbacks.load())),
               12, getHeight() - 66, getWidth() - 24, 18, juce::Justification::centredLeft);
    auto bar = juce::Rectangle<float>(12, float(getHeight() - 45), float(getWidth() - 24), 6);
    g.setColour(juce::Colour(0xff2a2328));
    g.fillRoundedRectangle(bar, 3);
    g.setColour(load > .8f ? red : juce::Colour(0xffd7b75d));
    g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * juce::jlimit(0.f, 1.f, load)), 3);
}
// Les 4 lignes de l'enveloppe complete : les memes reglages partout ou elles s'affichent.
inline std::vector<Row> envelopeRows(juce::AudioProcessorValueTreeState& s) {
    auto seconds = [](float v) {
        return juce::String(v, 3) + " s";
    };
    return {parameterRow(s, "attack", "Attaque", seconds), parameterRow(s, "env_decay", "Decay", seconds),
            parameterRow(s, "env_sustain", "Sustain", percentText),
            parameterRow(s, "release",
                         juce::CharPointer_UTF8("Rel\xc3\xa2"
                                                "chement"),
                         seconds)};
}
// Case 2 : ecran 1, la wave (le coffre) : bibliotheque, travail du sample, bounce, presets.
class FilesCase final : public ScreenCase, private juce::Timer {
public:
    explicit FilesCase(ModularProcessor& p)
        : ScreenCase(juce::CharPointer_UTF8("\xc3\x89"
                                            "cran A"),
                     "Wave",
                     juce::CharPointer_UTF8("Biblioth\xc3\xa8"
                                            "que"),
                     44, false),
          processor(p) {
        setComponentID("files_case");
        addAndMakeVisible(import);
        // 1.16.2 : Clear vide la wave (silence ; sequenceur et boucles continuent).
        headerReserve = 384;
        addAndMakeVisible(presets);
        presets.setComponentID("preset_browser");
        presets.setButtonText("Presets");
        presets.onClick = [this] {
            refreshBank();
            screen.showPage(4);
        };
        addAndMakeVisible(clear);
        clear.setComponentID("clear_wav");
        clear.setButtonText("Clear");
        clear.setTooltip("Vider la wave : le synthe se tait, le sequenceur et les boucles continuent");
        clear.onClick = [this] {
            processor.clearSample();
        };
        import.setComponentID("import_wav");
        import.setButtonText("Importer");
        import.setTooltip("Importer un WAV comme source du synthe");
        import.onClick = [this] {
            choose(true, false);
        };
        setupOscillatorPlay();
        screen.setPages({libraryPage(), wavePage(), bouncePage(), presetPage(), bankPage(),
                         Page{"Oscillateurs", {}}, zcrPage()});
        refreshLibrary();
        startTimerHz(8);
    }
    ~FilesCase() override { processor.stopPreview(); }
    void choose(bool audio, bool saving);
    void refreshLibrary() {
        auto page = libraryPage();
        page.rows = libraryRows();
        page.lent = libraryContents();
        page.lentTitle = "Contenu / " + library.path();
        screen.replacePage(0, std::move(page));
        if (menuIsActive() && screen.currentPage() == 0)
            lendToPartner();
    }
    void connectOscillators(std::function<Page()> provider) {
        oscillatorProvider = std::move(provider);
        refreshOscillators();
    }
    void refreshOscillators() {
        if (!oscillatorProvider)
            return;
        screen.replacePage(5, oscillatorProvider());
        if (menuIsActive() && screen.currentPage() == 5)
            lendToPartner();
    }
    int presetKind = 1, bounceBars = 0;
    LibraryBrowser library;

private:
    ModularProcessor& processor;
    juce::TextButton import, clear, presets, play;
    std::function<Page()> oscillatorProvider;
    juce::File selectedSound;
    void setupOscillatorPlay();
    void timerCallback() override {
        const bool on = processor.state.getRawParameterValue("source_mode")->load() > .5f
            && processor.state.getRawParameterValue("zcr_source")->load() < .5f;
        play.setButtonText(on ? "Stop osc." : "Play osc.");
    }
    void menuSelected() override {
        if (screen.currentPage() == 1)
            processor.chooseWaveSource();
        if (screen.currentPage() == 5)
            processor.chooseOscillatorSource();
        if (screen.currentPage() == 6)
            processor.chooseZcrSource();
    }
    int bankFamily = 0;
    juce::String bankCaption;
    Page zcrPage();
    void chooseZcrPreset(int);
    Page bankPage();
    void refreshBank();
    void appendUserSounds(std::vector<Row>&);
    void appendFactorySounds(std::vector<Row>&);
    void chooseInstrument(bool saving);
    std::unique_ptr<juce::FileChooser> chooser;
    void layoutExtra(juce::Rectangle<int>, juce::Rectangle<int>) override {
        presets.setBounds(140, 8, 62, 22);
        play.setBounds(210, 8, 112, 22);
        clear.setBounds(330, 8, 64, 22);
        import.setBounds(402, 8, getWidth() - 414, 22);
    }
    Page libraryPage() {
        Page page{"Bibliotheque", {}, {}, {}, {}, true, [this] {
                      return library.path();
                  }};
        return page;
    }
    std::vector<Row> libraryRows();
    std::vector<Row> libraryContents();
    std::vector<Row> libraryList();
    Row fileRow(const juce::File& f);
    void open(const juce::File& f);
    void addLibrary();
    Page wavePage();
    Page bouncePage();
    Page presetPage();
    int recipeSlot() const;
    juce::String presetKindName() const {
        if (presetKind == 1)
            return "Creation complete";
        if (presetKind == 2)
            return "Chaine";
        return "Module " + juce::String::charToString(juce::juce_wchar('A' + presetKind - 3));
    }
};
#include "ZcrPage.h"
// Premier niveau : les bibliotheques ; ensuite le contenu du dossier ouvert.
inline std::vector<Row> FilesCase::libraryContents() {
    if (library.folder == juce::File{} || !library.folder.isDirectory())
        return {};
    std::vector<Row> rows;
    rows.push_back({"..", [] { return juce::String("remonter"); }, nullptr,
                    [this] {
                        library.up();
                        refreshLibrary();
                    }});
    rows.back().select = [this] {
        processor.stopPreview();
    };
    for (const auto& f : library.entries())
        rows.push_back(fileRow(f));
    if (library.atRoot()) {
        rows.push_back({"- Retirer cette bibliotheque", [] { return juce::String("OK"); }, nullptr,
                        [this] {
                            library.removeCurrent();
                            refreshLibrary();
                        }});
        rows.back().select = [this] {
            processor.stopPreview();
        };
    }
    return rows;
}
inline void FilesCase::setupOscillatorPlay() {
    addAndMakeVisible(play);
    play.setComponentID("osc_play");
    play.setButtonText("Play / Stop osc.");
    play.onClick = [this] {
        if (processor.state.getRawParameterValue("source_mode")->load() > .5f
            && processor.state.getRawParameterValue("zcr_source")->load() < .5f)
            processor.chooseWaveSource(true);
        else
            screen.showPage(5);
    };
}
inline std::vector<Row> FilesCase::libraryRows() {
    auto rows = libraryList();
    if (library.folder.isDirectory()) {
        rows.push_back(textRow("Dossier", library.path()));
        for (const auto& file : library.entries())
            if (file.isDirectory())
                rows.push_back(fileRow(file));
    }
    return rows;
}
inline std::vector<Row> FilesCase::libraryList() {
    std::vector<Row> rows;
    for (const auto& path : library.libraries) {
        juce::File root(path);
        rows.push_back({root.getFileName(), [] { return juce::String("bibliotheque"); }, nullptr,
                        [this, root] {
                            library.enter(root);
                            refreshLibrary();
                        }});
        rows.back().clickToOpen = true;
    }
    rows.push_back({"+ Ajouter une bibliotheque", [] { return juce::String("OK"); }, nullptr,
                    [this] {
                        addLibrary();
                    }});
    rows.push_back(parameterRow(processor.state, "preview_level",
                                juce::CharPointer_UTF8("Volume pr\xc3\xa9-"
                                                       "\xc3\xa9"
                                                       "coute"),
                                dbText));
    rows.push_back(toggleRow(processor.state, "preview_on",
                             juce::CharPointer_UTF8("Pr\xc3\xa9-"
                                                    "\xc3\xa9"
                                                    "coute")));
    for (auto& r : rows)
        if (!r.select)
            r.select = [this] {
                processor.stopPreview();
            };
    return rows;
}
inline Row FilesCase::fileRow(const juce::File& f) {
    const bool directory = f.isDirectory();
    const juce::String kind = directory                       ? "dossier"
                              : LibraryBrowser::isSound(f)    ? "WAV"
                              : f.hasFileExtension("anksosc") ? "oscillateur"
                              : f.hasFileExtension("ankssrc") ? "source"
                                                              : "preset";
    Row row{directory ? f.getFileName() + "/" : f.getFileName(), [kind] { return kind; }, nullptr,
            [this, f] {
                open(f);
            }};
    row.clickToOpen = directory || LibraryBrowser::isSound(f);
    row.select = [this] { processor.stopPreview(); };
    return row;
}
// Double-clic : entrer dans un dossier, charger un WAV (source WAV, racine detectee) ou un preset.
inline void FilesCase::open(const juce::File& f) {
    if (f.isDirectory()) {
        processor.stopPreview();
        library.enter(f);
        refreshLibrary();
        return;
    }
    processor.stopPreview();
    // 1.16.0 : un oscillateur se charge dans A ou dans B ; une source remplace les deux oscillateurs.
    if (f.hasFileExtension("anksosc")) {
        juce::PopupMenu menu;
        menu.addItem(1, "Charger dans l'oscillateur A");
        menu.addItem(2, "Charger dans l'oscillateur B");
        juce::Component::SafePointer<FilesCase> safe(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&screen), [safe, f](int choice) {
            if (safe && choice > 0 && !safe->processor.loadOscillator(f, choice - 1))
                juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Fichier",
                                                       "Lecture impossible : " + f.getFileName());
        });
        return;
    }
    bool ok = true;
    if (f.hasFileExtension("ankssrc"))
        ok = processor.loadSource(f);
    else if (LibraryBrowser::isSound(f)) {
        if (selectedSound == f && processor.hasWave()) {
            processor.clearSample();
            selectedSound = juce::File{};
            return;
        }
        ok = processor.loadSample(f).isEmpty();
        if (ok) {
            selectedSound = f;
            processor.chooseWaveSource();
        }
    }
    else if (f.hasFileExtension("anksres"))
        ok = processor.loadPreset(f);
    else
        ok = processor.loadRecipe(f, f.hasFileExtension("anksmod"), recipeSlot());
    if (!ok)
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Fichier",
                                               "Lecture impossible : " + f.getFileName());
}
// Un module charge depuis la bibliotheque va dans le premier emplacement libre (sinon A).
inline int FilesCase::recipeSlot() const {
    auto chain = processor.rackChain();
    for (int id : chain)
        if (processor.moduleType(id) == Module::Empty)
            return id;
    return chain[0];
}
inline void FilesCase::addLibrary() {
    chooser = std::make_unique<juce::FileChooser>("Choisir un dossier de bibliotheque", juce::File{});
    juce::Component::SafePointer<FilesCase> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode |
                             juce::FileBrowserComponent::canSelectDirectories,
                         [safe](const juce::FileChooser& c) {
                             if (!safe || c.getResult() == juce::File{})
                                 return;
                             safe->library.add(c.getResult());
                             safe->refreshLibrary();
                         });
}
// Page Wave : le sample sur l'ecran 1 ; hauteur, racine et enveloppe sur l'ecran 2.
inline Page FilesCase::wavePage() {
    auto& s = processor.state;
    auto ms = [](float v) {
        return juce::String(juce::roundToInt(v)) + " ms";
    };
    auto cents = [](float v) {
        return juce::String(v, 1) + " ct";
    };
    auto st = [](float v) {
        return juce::String(v, 2) + " st";
    };
    Page page;
    page.tab = "Wave";
    page.lentTitle = "Wave : hauteur, enveloppe";
    page.rows = {parameterRow(s, "wv_start",
                              juce::CharPointer_UTF8("D\xc3\xa9"
                                                     "but"),
                              percentText),
                 parameterRow(s, "wv_end", "Fin", percentText),
                 toggleRow(s, "loop", "Boucle"),
                 toggleRow(s, "wv_reverse", "Envers"),
                 toggleRow(s, "source_stereo",
                           juce::CharPointer_UTF8("St\xc3\xa9"
                                                  "r\xc3\xa9"
                                                  "o")),
                 parameterRow(s, "wv_fade_in",
                              juce::CharPointer_UTF8("Fondu d'entr\xc3\xa9"
                                                     "e"),
                              ms),
                 parameterRow(s, "wv_fade_out", "Fondu de sortie", ms),
                 parameterRow(s, "wv_gain", "Gain", dbText),
                 Row{juce::CharPointer_UTF8("WAV charg\xc3\xa9"), [this] { return processor.sampleLabel(); },
                     nullptr, nullptr}};
    auto root = parameterRow(s, "root", "Racine", [this](float v) {
        const int status = processor.rootStatus.load();
        return noteName(int(v)) + (status == 1   ? juce::String(juce::CharPointer_UTF8(" (d\xc3\xa9"
                                                                                         "tect\xc3\xa9"
                                                                                         "e)"))
                                   : status == 2 ? juce::String(" (pas de note nette)")
                                                 : juce::String());
    });
    page.lent = {parameterRow(s, "wv_tune", "Accord", st), parameterRow(s, "wv_fine", "Accord fin", cents),
                 root};
    for (auto& row : envelopeRows(s))
        page.lent.push_back(row);
    return page;
}
inline Page FilesCase::bouncePage() {
    Row start{"Bounce -> piste vide",
              [this] { return juce::String(processor.bounceBusy() ? "Annuler" : "OK"); }, nullptr,
              [this] {
                  if (processor.bounceBusy()) {
                      processor.cancelBounce();
                      return;
                  }
                  auto error = processor.startBounce(1 << bounceBars);
                  if (error.isNotEmpty())
                      juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Bounce", error);
              }};
    Row length{"Longueur", [this] { return juce::String(1 << bounceBars) + " mesure(s)"; },
               [this](int d) {
                   if (!processor.bounceBusy())
                       bounceBars = juce::jlimit(0, 3, bounceBars + d);
               },
               nullptr};
    Row status{"Etat", [this] { return processor.bounceMessage(); }, nullptr, nullptr};
    return {"Bounce", {start, length, toggleRow(processor.state, "synth_mute", "Couper synthe"), status}};
}
inline Page FilesCase::presetPage() {
    Row kind{"Type", [this] { return presetKindName(); },
             [this](int d) { presetKind = juce::jlimit(1, 2 + ModularProcessor::slotCount, presetKind + d); },
             nullptr};
    Row load{"Charger", [] { return juce::String("OK"); }, nullptr,
             [this] {
                 choose(false, false);
             }};
    Row save{"Sauver", [] { return juce::String("OK"); }, nullptr,
             [this] {
                 choose(false, true);
             }};
    Row migrate{"Migrer vers le rack",
                [this] {
                    return juce::String(processor.state.getRawParameterValue("rack_on")->load() > .5f ? "-"
                                                                                                      : "OK");
                },
                nullptr,
                [this] {
                    if (processor.state.getRawParameterValue("rack_on")->load() < .5f)
                        processor.convertLegacy();
                }};
    return {"Presets", {kind, load, save, migrate}};
}
#include "PresetBrowser.h"
// Ouvre la fenetre de fichiers : import d'un WAV, ou chargement / sauvegarde du type de preset choisi.
inline void FilesCase::choose(bool audio, bool saving) {
    const int kind = presetKind, pos = juce::jlimit(0, ModularProcessor::slotCount - 1, kind - 3);
    const int identity = processor.rackChain()[size_t(pos)];
    juce::String ext = audio       ? "*.wav;*.aif;*.aiff"
                       : kind == 1 ? "*.anksres"
                       : kind == 2 ? "*.ankschain"
                                   : "*.anksmod";
    chooser = std::make_unique<juce::FileChooser>(audio    ? "Importer un son"
                                                  : saving ? "Sauver le preset"
                                                           : "Charger le preset",
                                                  juce::File{}, ext);
    juce::Component::SafePointer<FilesCase> safe(this);
    int flags = (saving ? juce::FileBrowserComponent::saveMode : juce::FileBrowserComponent::openMode) |
                juce::FileBrowserComponent::canSelectFiles;
    if (saving)
        flags |= juce::FileBrowserComponent::warnAboutOverwriting;
    chooser->launchAsync(flags, [safe, audio, saving, kind, identity](const juce::FileChooser& c) {
        if (!safe || c.getResult() == juce::File{})
            return;
        auto f = c.getResult();
        juce::String suffix = kind == 1 ? "anksres" : kind == 2 ? "ankschain" : "anksmod";
        if (saving && !f.hasFileExtension(suffix)) {
            juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Preset",
                                                   "Ajouter ." + suffix + " au nom du fichier.");
            return;
        }
        auto& p = safe->processor;
        bool ok = audio       ? p.loadSample(f).isEmpty()
                  : kind == 1 ? (saving ? p.savePreset(f) : p.loadPreset(f))
                              : (saving ? p.saveRecipe(f, kind >= 3, identity)
                                        : p.loadRecipe(f, kind >= 3, identity));
        if (!ok)
            juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon, "Fichier",
                                                   "Lecture ou ecriture impossible.");
    });
}
// 1.16.0 : affichage d'un reglage de type d'oscillateur selon son unite.
inline std::function<juce::String(float)> oscFormat(const anks::OscKnob& k) {
    switch (k.unit) {
        case anks::OscUnit::Percent:
            return percentText;
        case anks::OscUnit::Bipolar:
            return [](float v) {
                return (v > 0 ? "+" : "") + juce::String(juce::roundToInt(v * 100)) + " %";
            };
        case anks::OscUnit::Hz:
            return [](float v) {
                return v >= 1000 ? juce::String(v / 1000, 2) + " kHz"
                                 : juce::String(v, v < 10 ? 2 : 0) + " Hz";
            };
        case anks::OscUnit::Cents:
            return [](float v) {
                return juce::String(v, 1) + " ct";
            };
        case anks::OscUnit::Ms:
            return [](float v) {
                return juce::String(v, v < 10 ? 1 : 0) + " ms";
            };
        case anks::OscUnit::Seconds:
            return [](float v) {
                return juce::String(v, 3) + " s";
            };
        case anks::OscUnit::Count:
            return [](float v) {
                return juce::String(juce::roundToInt(v));
            };
        case anks::OscUnit::Semis:
            return [](float v) {
                return (v > 0 ? "+" : "") + juce::String(v, 1) + " st";
            };
        case anks::OscUnit::Db:
            return [](float v) {
                return juce::String(v, 1) + " dB";
            };
        case anks::OscUnit::Ratio:
            return [](float v) {
                return juce::String(v, 2);
            };
        case anks::OscUnit::Choice:
            break;
    }
    const auto* names = k.names;
    const int last = juce::roundToInt(k.max);
    return [names, last](float v) {
        return juce::String::fromUTF8(names[juce::jlimit(0, last, juce::roundToInt(v))]);
    };
}
inline juce::String oscTypeText(float v) {
    const auto& info = anks::oscInfo(anks::oscTypeOf(v));
    const char* cost = info.cost == anks::OscCost::Leger   ? ""
                       : info.cost == anks::OscCost::Moyen ? " (moyen)"
                                                           : " (lourd)";
    return juce::String::fromUTF8(info.name) + cost;
}
// Case 3 : ecran 2, Moteur (le chassis) : oscillateurs, base, melange, enveloppe, niveaux, hauteur, vie, Figer.
class EngineCase final : public ScreenCase, private juce::Timer {
public:
    explicit EngineCase(ModularProcessor& p)
        : ScreenCase(juce::CharPointer_UTF8("\xc3\x89"
                                            "cran B"),
                     "Moteur", "Moteur", 44, false),
          processor(p) {
        setComponentID("engine_case");
        rebuildPages();
        screen.showPage(niveauxPage);
        startTimerHz(8);
    }

private:
    static constexpr int niveauxPage = 2;
    ModularProcessor& processor;
    std::array<int, 2> shownTypes{{-1, -1}};
    // 1.16.0 : les pages Oscill suivent le type choisi pour A et B ; elles sont refaites quand il change.
    void rebuildPages() {
        auto& s = processor.state;
        for (int slot = 0; slot < 2; ++slot)
            shownTypes[size_t(slot)] =
                juce::roundToInt(s.getRawParameterValue(slot == 0 ? "oa_type" : "ob_type")->load());
        auto db = [](float v) {
            return juce::String(v, 1) + " dB";
        };
        Page envelope{"Enveloppe", envelopeRows(s)};
        Page levels{"Niveaux",
                    {parameterRow(s, "input",
                                  juce::CharPointer_UTF8("Entr\xc3\xa9"
                                                         "e"),
                                  db),
                     parameterRow(s, "output", juce::CharPointer_UTF8("Sortie synth\xc3\xa9"), db),
                     parameterRow(s, "polyphony", "Polyphonie")}};
        screen.setPages(
            {mixPage(), envelope, levels, pitchPage(), lifePage(), freezePage()});
    }
    void timerCallback() override {
        followTypes();
    }

public:
    std::function<void()> onOscillatorsChanged;
    Page oscillatorPage();
    // Refait les pages si le type de A ou de B a change (appele 8 fois par seconde).
    void followTypes() {
        auto& s = processor.state;
        for (int slot = 0; slot < 2; ++slot)
            if (juce::roundToInt(s.getRawParameterValue(slot == 0 ? "oa_type" : "ob_type")->load()) !=
                shownTypes[size_t(slot)]) {
                rebuildPages();
                if (menuIsActive())
                    lendToPartner();
                if (onOscillatorsChanged)
                    onOscillatorsChanged();
                return;
            }
    }

private:
    std::vector<Row> formRows(int slot);
    std::vector<Row> baseRows(int slot);
    Row typeRow(int slot);
    Page mixPage();
    Page pitchPage();
    Page lifePage();
    Page freezePage();
};
inline Row EngineCase::typeRow(int slot) {
    auto row = parameterRow(processor.state, slot == 0 ? "oa_type" : "ob_type", "Type", oscTypeText);
    row.knob = false;
    return row;
}
// Page Forme d'un emplacement : les 16 reglages du type (Historique : forme et largeur d'avant).
inline std::vector<Row> EngineCase::formRows(int slot) {
    auto& s = processor.state;
    std::vector<Row> rows{typeRow(slot)};
    const auto type = anks::oscTypeOf(float(shownTypes[size_t(slot)]));
    if (type == anks::OscType::Historique) {
        rows.push_back(parameterRow(s, slot == 0 ? "osc_morph" : "ob_morph", "Forme", shapeText));
        rows.push_back(parameterRow(s, slot == 0 ? "oa_width" : "ob_width", "Largeur",
                                    [](float v) { return juce::String(juce::roundToInt(v)) + " %"; }));
        return rows;
    }
    const auto& knobs = *anks::oscKnobs(type);
    for (int k = 0; k < anks::oscKnobCount; ++k) {
        const auto& knob = knobs[size_t(k)];
        rows.push_back(parameterRow(s, ModularProcessor::oscKnobId(slot, type, k),
                                    juce::String::fromUTF8(knob.label), oscFormat(knob)));
    }
    return rows;
}
// 1.16.2 : Oscillateur A sur l'ecran 1, Oscillateur B sur l'ecran 2, face a face, memes lignes : le type,
// ses reglages (les modules Controle en prennent 8 puis 8), puis la base (hauteur, niveau, phase...).
inline Page EngineCase::oscillatorPage() {
    auto name = [this](int slot) {
        return juce::String::fromUTF8(slot == 0 ? "Oscillateur A \xc2\xb7 " : "Oscillateur B \xc2\xb7 ") +
               juce::String::fromUTF8(anks::oscInfo(anks::oscTypeOf(float(shownTypes[size_t(slot)]))).name);
    };
    Page page;
    page.tab = "Oscillateurs";
    page.title = name(0);
    page.lentTitle = name(1);
    for (int slot = 0; slot < 2; ++slot) {
        auto rows = formRows(slot);
        for (auto& row : baseRows(slot))
            rows.push_back(row);
        (slot == 0 ? page.rows : page.lent) = rows;
    }
    return page;
}
// Base d'un oscillateur : hauteur, niveau, phase, depart, suivi du clavier ; enregistrer l'oscillateur.
inline std::vector<Row> EngineCase::baseRows(int slot) {
    auto& s = processor.state;
    auto st = [](float v) {
        return juce::String(v, 2) + " st";
    };
    auto cents = [](float v) {
        return juce::String(v, 1) + " ct";
    };
    auto octave = [](float v) {
        return (v > 0 ? "+" : "") + juce::String(juce::roundToInt(v));
    };
    auto phase = [](float v) {
        return juce::String(v, 3);
    };
    auto start = [](float v) {
        const int n = juce::roundToInt(v);
        return juce::String(n == 0 ? "fixe" : n == 1 ? "libre" : "au hasard");
    };
    auto rows = [&](int slot) {
        const juce::String o = slot == 0 ? "oa_" : "ob_";
        std::vector<Row> r{parameterRow(s, o + "octave", "Octave", octave),
                           parameterRow(s, slot == 0 ? "osc_tune" : "ob_tune", "Accord", st),
                           parameterRow(s, o + "fine", "Accord fin", cents),
                           parameterRow(s, o + "level", "Niveau", dbText),
                           parameterRow(s, slot == 0 ? "osc_phase" : "ob_phase", "Phase", phase),
                           parameterRow(s, o + "start", juce::CharPointer_UTF8("D\xc3\xa9part"), start),
                           toggleRow(s, o + "track", "Suit le clavier")};
        Row save{juce::String("Enregistrer l'oscillateur ") + (slot == 0 ? "A" : "B"),
                 [] { return juce::String("OK"); }, nullptr,
                 [this, slot] {
                     const auto file = processor.saveOscillator(slot);
                     juce::AlertWindow::showMessageBoxAsync(
                         juce::AlertWindow::InfoIcon, "Oscillateur",
                         file.existsAsFile() ? juce::String::fromUTF8("Enregistré : ") + file.getFileName()
                                             : juce::String::fromUTF8("Écriture impossible."));
                 }};
        r.push_back(save);
        return r;
    };
    return rows(slot);
}
inline Page EngineCase::mixPage() {
    auto& s = processor.state;
    auto color = [](float v) {
        return v < .01f ? juce::String("blanc") : v > .99f ? juce::String("rose") : percentText(v) + " rose";
    };
    auto seconds = [](float v) {
        return v <= 0 ? juce::String("non") : juce::String(v, 3) + " s";
    };
    auto names = [](std::initializer_list<const char*> list) {
        std::vector<juce::String> n;
        for (auto* x : list)
            n.push_back(juce::String::fromUTF8(x));
        return [n](float v) {
            return n[size_t(juce::jlimit(0, int(n.size()) - 1, juce::roundToInt(v)))];
        };
    };
    auto bipolar = [](float v) {
        return (v > 0 ? "+" : "") + juce::String(juce::roundToInt(v * 100)) + " %";
    };
    auto hz = [](float v) {
        return juce::String(v, 2) + " Hz";
    };
    Row save{"Enregistrer la source", [] { return juce::String("OK"); }, nullptr,
             [this] {
                 const auto file = processor.saveSource();
                 juce::AlertWindow::showMessageBoxAsync(
                     juce::AlertWindow::InfoIcon, "Source",
                     file.existsAsFile() ? juce::String::fromUTF8("Enregistrée : ") + file.getFileName()
                                         : juce::String::fromUTF8("Écriture impossible."));
             }};
    return {
        juce::CharPointer_UTF8("M\xc3\xa9"
                               "lange"),
        {parameterRow(s, "wave_level", juce::CharPointer_UTF8("Niveau wave (avec les oscillateurs)"), dbText),
         parameterRow(s, "noise_level", "Bruit", dbText),
         parameterRow(s, "noise_color", "Couleur du bruit", color),
         parameterRow(s, "sub_level", "Sous-oscillateur", dbText),
         parameterRow(s, "sub_shape", "Sous-osc forme", names({"sinus", "carré", "impulsion"})),
         parameterRow(s, "sub_octave", "Sous-osc octave", names({"-1", "-2"})),
         parameterRow(s, "sub_follow", "Sous-osc suit", names({"A", "B"})),
         parameterRow(s, "sync_amount", "Sync B sur A", percentText),
         parameterRow(s, "fm_amount", "FM de B vers A", percentText),
         parameterRow(s, "ring_level", juce::CharPointer_UTF8("Anneau A \xc3\x97 B"), dbText),
         parameterRow(s, "pm_source", "Poly Mod source", names({"enveloppe", "oscillateur B"})),
         parameterRow(s, "pm_dest", "Poly Mod vers", names({"hauteur de A", "forme de A", "largeur de A"})),
         parameterRow(s, "pm_amount", juce::CharPointer_UTF8("Poly Mod quantit\xc3\xa9"), bipolar),
         parameterRow(s, "menv_attack", "Env. mod attaque", seconds),
         parameterRow(s, "menv_decay",
                      juce::CharPointer_UTF8("Env. mod d\xc3\xa9"
                                             "clin"),
                      seconds),
         toggleRow(s, "b_lfo", "B en mode lent"),
         parameterRow(s, "b_lfo_rate", "Vitesse de B lent", hz),
         parameterRow(s, "osc_thick",
                      juce::CharPointer_UTF8("\xc3\x89"
                                             "paisseur"),
                      [](float v) { return juce::String(v, 1) + " ct"; }),
         parameterRow(s, "glide", juce::CharPointer_UTF8("Gliss\xc3\xa9"), seconds),
         parameterRow(s, "glide_target", juce::CharPointer_UTF8("Gliss\xc3\xa9 sur"),
                      names({"A et B", "A", "B"})),
         parameterRow(s, "oa_level", "Niveau A", dbText),
         parameterRow(s, "ob_level", "Niveau B", dbText),
         save}};
}
// 1.16.0 : Figer la source seule en WAV (note, boucle ou cycle unique), avec sa note ecrite dedans.
inline Page EngineCase::freezePage() {
    auto& s = processor.state;
    auto mode = [](float v) {
        const int n = juce::roundToInt(v);
        return juce::String(n == 0 ? "note" : n == 1 ? "boucle" : "cycle unique");
    };
    auto seconds = [](float v) {
        return juce::String(v, 2) + " s";
    };
    Row both{"Figer et charger", [] { return juce::String("OK"); }, nullptr,
             [this] {
                 processor.freezeSource(true);
             }};
    Row only{"Figer seulement", [] { return juce::String("OK"); }, nullptr,
             [this] {
                 processor.freezeSource(false);
             }};
    Row message{">", [this] { return processor.freezeMessage(); }, nullptr, nullptr};
    return {"Figer",
            {parameterRow(s, "fz_mode", "Mode", mode),
             parameterRow(s, "fz_note", "Note", [](float v) { return noteName(juce::roundToInt(v)); }),
             parameterRow(s, "fz_length",
                          juce::CharPointer_UTF8("Dur\xc3\xa9"
                                                 "e"),
                          seconds),
             both, only, message}};
}
// 1.15.0 : hauteur de tout le synthe (transposition, plage du bend) et molette de modulation.
inline Page EngineCase::pitchPage() {
    auto& s = processor.state;
    auto semis = [](float v) {
        const int n = juce::roundToInt(v);
        return (n > 0 ? "+" : "") + juce::String(n) + " st";
    };
    auto range = [](float v) {
        return juce::String(juce::CharPointer_UTF8("\xc2\xb1")) + juce::String(juce::roundToInt(v)) + " st";
    };
    return {"Hauteur",
            {parameterRow(s, "transpose", "Transposition", semis),
             parameterRow(s, "bend_range", "Plage du bend", range),
             parameterRow(s, "mod_wheel", "Molette de modulation", wheelText)}};
}
// 1.15.0 : page Vie. Vie du rack sur l'ecran 2 (l'ancienne DERIVE), vie de la source sur l'ecran 1.
inline Page EngineCase::lifePage() {
    auto& s = processor.state;
    auto seconds = [](float v) {
        return juce::String(v, v < 10 ? 2 : 1) + " s";
    };
    auto cents = [](float v) {
        return juce::String(v, 2) + " ct";
    };
    auto spread = [](float v) {
        return juce::String(juce::CharPointer_UTF8("\xc2\xb1")) +
               juce::String(v * float(anks::sourceLifeSpread) * 100, 1) + " %";
    };
    auto character = [](float v) {
        const int n = juce::roundToInt(v);
        return juce::String(n == 0 ? "Lent" : n == 1 ? "Cible" : "Retour");
    };
    Page page;
    page.tab = "Vie";
    // 1.18.0 : la Vie du moteur est un seul dosage. Dessous, les reglages d'avant (anciens projets).
    page.title = "Vie du moteur";
    page.lentTitle = "Ancienne vie : source";
    page.rows = {parameterRow(s, "life_engine", "Vie du moteur", percentText),
                 toggleRow(s, "life_on", "Ancienne vie (interrupteur)"),
                 parameterRow(s, "lr_character", juce::CharPointer_UTF8("Caract\xc3\xa8re"), character),
                 parameterRow(s, "lr_amount", juce::CharPointer_UTF8("Quantit\xc3\xa9"), percentText),
                 parameterRow(s, "lr_speed", "Vitesse", seconds),
                 parameterRow(s, "lr_pitch", "Hauteur", cents),
                 parameterRow(s, "lr_start", juce::CharPointer_UTF8("D\xc3\xa9part au hasard"), percentText),
                 parameterRow(s, "lr_spread",
                              juce::CharPointer_UTF8("\xc3\x89"
                                                     "cart entre voix"),
                              percentText)};
    page.lent = {parameterRow(s, "ls_drift", juce::CharPointer_UTF8("D\xc3\xa9rive des oscillateurs"), cents),
                 parameterRow(s, "ls_speed", "Vitesse", seconds),
                 parameterRow(s, "ls_phase", juce::CharPointer_UTF8("D\xc3\xa9part au hasard"), percentText),
                 parameterRow(s, "ls_env", "Variation enveloppe", spread),
                 parameterRow(s, "ls_level", "Variation niveau", spread)};
    return page;
}
// Case 4 : Voix & Master, avec le niveau de sortie sous l'ecran.
class VoiceCase final : public ScreenCase, private juce::Timer {
public:
    explicit VoiceCase(ModularProcessor& p)
        : ScreenCase("Voix & Master", "Voix", "Voix", 44, false), processor(p) {
        setComponentID("voice_case");
        extraBelow = 14;
        addAndMakeVisible(mixer);
        mixer.setButtonText("Mixage");
        mixer.setComponentID("show_mixer");
        mixer.setTooltip("Table de mixage : synthe, 15 pistes audio et master");
        const auto reserved = textRow("Etat", "Reserve / non actif");
        screen.setPages({voicePage(), {"Bande", {reserved}}, {"Chorus", {reserved}},
                         compressorPage(), limiterPage()});
        startTimerHz(15);
    }
    void paint(juce::Graphics& g) override;
    juce::TextButton mixer;

private:
    ModularProcessor& processor;
    float meter = 0;
    std::array<float, modular_master::MeterCount> levels{};
    Page voicePage();
    Page compressorPage();
    Page limiterPage();
    Row masterParameter(modular_master::Field, juce::String,
                        std::function<juce::String(float)> format = nullptr);
    Row masterMeter(juce::String, modular_master::Meter, bool reduction = false);
    juce::Rectangle<int> meterArea;
    void layoutExtra(juce::Rectangle<int>, juce::Rectangle<int> area) override {
        mixer.setBounds(getWidth() - 12 - 64, 8, 64, 22);
        meterArea = area.removeFromBottom(8);
    }
    void timerCallback() override {
        meter = std::max(processor.chassis().meterPeak.exchange(0), meter * .85f);
        for (size_t i = 0; i < levels.size(); ++i)
            levels[i] = std::max(processor.chassis().masterMeters[i].exchange(0), levels[i] * .85f);
        repaint(meterArea.expanded(2));
        repaint(0, 0, getWidth() - 80, 32);
    }
};
#include "MasterPages.h"
inline void VoiceCase::paint(juce::Graphics& g) {
    ScreenCase::paint(g);
    auto bar = meterArea.toFloat();
    g.setColour(juce::Colour(0xff2a2328));
    g.fillRoundedRectangle(bar, 3);
    const float db = meter > 1e-5f ? 20 * std::log10(meter) : -90.f;
    const float fill = juce::jlimit(0.f, 1.f, (db + 60) / 60);
    g.setColour(meter >= 1 ? red : db > -9 ? juce::Colour(0xffd7b75d) : juce::Colour(0xff6fae6a));
    g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * fill), 3);
    g.setColour(juce::Colour(0xffd7b75d));
    g.setFont(10);
    g.drawText(meter > 1e-5f ? juce::String(db, 1) + " dBFS" : "silence", getWidth() - 160, 12, 74, 18,
               juce::Justification::centredRight);
}
} // namespace modular_screens
