#pragma once
// MODULAR 1.13.0 : contenu des 4 cases du bandeau du haut. Les reglages sont ceux de l'ancien bandeau,
// ranges dans les pages des ecrans ; aucune fonction n'est retiree.
namespace modular_screens {
// Case 1 : logo, version, taille de l'interface, processeur, MIDI.
class BrandCase final : public juce::Component, private juce::Timer {
public:
    explicit BrandCase(ModularProcessor& p) : processor(p) {
        setComponentID("brand_case");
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
    }

private:
    ModularProcessor& processor;
    juce::Label midi;
    void timerCallback() override {
        if (isShowing())
            repaint(0, getHeight() - 76, getWidth(), 48);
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
    const float load = processor.audioLoad.load(), peak = processor.audioLoadPeak.load();
    g.setFont(11);
    g.drawText("Processeur " + juce::String(juce::roundToInt(load * 100)) + " %  |  pic " +
                   juce::String(juce::roundToInt(peak * 100)) + " %  |  retards " +
                   juce::String(juce::int64(processor.lateCallbacks.load())),
               12, getHeight() - 72, getWidth() - 24, 18, juce::Justification::centredLeft);
    auto bar = juce::Rectangle<float>(12, float(getHeight() - 50), float(getWidth() - 24), 6);
    g.setColour(juce::Colour(0xff2a2328));
    g.fillRoundedRectangle(bar, 3);
    g.setColour(load > .8f ? red : juce::Colour(0xffd7b75d));
    g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * juce::jlimit(0.f, 1.f, load)), 3);
}
// Case 2 : ecran 1, Fichiers (le coffre).
class FilesCase final : public ScreenCase {
public:
    explicit FilesCase(ModularProcessor& p)
        : ScreenCase(juce::CharPointer_UTF8("\xc3\x89"
                                            "cran 1 \xc2\xb7 Fichiers"),
                     44, false),
          processor(p) {
        setComponentID("files_case");
        addAndMakeVisible(import);
        import.setComponentID("import_wav");
        import.setButtonText("Importer");
        import.setTooltip("Importer un WAV comme source du synthe");
        import.onClick = [this] {
            choose(true, false);
        };
        screen.setPages(
            {importPage(), oscillatorPage(), loopPage(), libraryPage(), bouncePage(), presetPage()});
    }
    void choose(bool audio, bool saving);
    int presetKind = 1, bounceBars = 0;

private:
    ModularProcessor& processor;
    juce::TextButton import;
    std::unique_ptr<juce::FileChooser> chooser;
    void layoutExtra(juce::Rectangle<int>, juce::Rectangle<int>) override {
        import.setBounds(getWidth() - 12 - 96, 8, 96, 22);
    }
    Page importPage();
    Page oscillatorPage();
    Page loopPage() {
        return {"Boucle",
                {toggleRow(processor.state, "loop", "Boucle WAV"),
                 toggleRow(processor.state, "source_stereo", "Stereo WAV")}};
    }
    Page libraryPage() {
        return {"Biblio",
                {textRow("Bibliotheque", "prochaine etape"), textRow("Sons, WAV, presets", "a venir")}};
    }
    Page bouncePage();
    Page presetPage();
    juce::String presetKindName() const {
        if (presetKind == 1)
            return "Creation complete";
        if (presetKind == 2)
            return "Chaine";
        return "Module " + juce::String::charToString(juce::juce_wchar('A' + presetKind - 3));
    }
};
inline Page FilesCase::importPage() {
    Row importRow{"Importer un WAV", [] { return juce::String("OK"); }, nullptr,
                  [this] {
                      choose(true, false);
                  }};
    Row name{"WAV charge", [this] { return processor.sampleLabel(); }, nullptr, nullptr};
    auto source = parameterRow(processor.state, "source_mode", "Source", [](float v) {
        return juce::String(v > .5f ? "Oscillateur" : v > -.5f ? "WAV" : "Ancienne");
    });
    auto* mode = processor.state.getParameter("source_mode");
    source.step = [mode](int) {
        const float now = mode->convertFrom0to1(mode->getValue());
        mode->beginChangeGesture();
        mode->setValueNotifyingHost(mode->convertTo0to1(now > -.5f && now < .5f ? 1.f : 0.f));
        mode->endChangeGesture();
    };
    source.press = [step = source.step] {
        step(1);
    };
    return {"Importer", {importRow, name, source}};
}
inline Page FilesCase::oscillatorPage() {
    auto shape = parameterRow(processor.state, "osc_morph", "Forme", [](float v) {
        const char* names[] = {"Sinus", "Triangle", "Scie", "Carre"};
        const float position = v * 3;
        const int frame = juce::jlimit(0, 2, int(position));
        return juce::String(names[frame]) + ">" + names[frame + 1] + " " +
               juce::String(juce::roundToInt((position - float(frame)) * 100)) + "%";
    });
    return {"Oscill",
            {shape, parameterRow(processor.state, "osc_tune", "Accord oscillateur"),
             parameterRow(processor.state, "osc_phase", "Phase de depart")}};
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
// Case 3 : ecran 2, Moteur (le chassis), avec 4 boutons directs.
class EngineCase final : public ScreenCase {
public:
    explicit EngineCase(ModularProcessor& p)
        : ScreenCase(juce::CharPointer_UTF8("\xc3\x89"
                                            "cran 2 \xc2\xb7 Moteur"),
                     120, true),
          processor(p), output(p.state, "output", "Sortie"),
          tune("Accord", "Transposition du synthe : arrive avec le chassis (prochaine etape)"),
          life("Vie", "La vie du moteur arrive avec le chassis (prochaine etape)"),
          release(p.state, "release", "Relachement") {
        setComponentID("engine_case");
        for (auto* k : {&output, &tune, &life, &release})
            addAndMakeVisible(*k);
        auto& s = processor.state;
        auto note = [](float v) {
            return noteName(int(v)) + "  (MIDI " + juce::String(int(v)) + ")";
        };
        auto db = [](float v) {
            return juce::String(v, 1) + " dB";
        };
        auto seconds = [](float v) {
            return juce::String(v, 3) + " s";
        };
        screen.setPages(
            {{"Niveaux",
              {parameterRow(s, "input", "Entree", db), parameterRow(s, "output", "Sortie synthe", db)}},
             {"Hauteur", {textRow("Accord, accord fin, glide", "avec le chassis")}},
             {"Envel.",
              {parameterRow(s, "attack", "Attaque", seconds),
               parameterRow(s, "release", "Relachement", seconds)}},
             {"Vie", {textRow("Vie du moteur", "avec le chassis")}},
             {"Origine",
              {parameterRow(s, "root", "Note d'origine", note),
               textRow("Sert au clavier MIDI", "et au piano roll")}}});
    }

private:
    ModularProcessor& processor;
    DirectKnob output, tune, life, release;
    void layoutExtra(juce::Rectangle<int> column, juce::Rectangle<int>) override {
        auto top = column.withTrimmedBottom(4).withTrimmedTop(-6);
        const int w = top.getWidth() / 2, h = juce::jmin(46, top.getHeight() / 2);
        output.setBounds(top.getX(), top.getY(), w, h);
        tune.setBounds(top.getX() + w, top.getY(), w, h);
        life.setBounds(top.getX(), top.getY() + h, w, h);
        release.setBounds(top.getX() + w, top.getY() + h, w, h);
    }
};
// Case 4 : Voix & Master, avec le niveau de sortie sous l'ecran.
class VoiceCase final : public ScreenCase, private juce::Timer {
public:
    explicit VoiceCase(ModularProcessor& p) : ScreenCase("Voix & Master", 44, false), processor(p) {
        setComponentID("voice_case");
        extraBelow = 14;
        addAndMakeVisible(mixer);
        mixer.setButtonText("Mixage");
        mixer.setEnabled(false);
        mixer.setTooltip("Table de mixage synthe + boucles : version 1.14.0");
        Row voices{"Voix actives",
                   [this] {
                       return juce::String(processor.activeVoiceCount.load()) + " / " +
                              juce::String(int(processor.state.getRawParameterValue("polyphony")->load()));
                   },
                   nullptr, nullptr};
        auto later = textRow("Arrive en", "1.14.0");
        screen.setPages({{"Voix", {parameterRow(p.state, "polyphony", "Polyphonie"), voices}},
                         {"Bande", {later}},
                         {"Chorus", {later}},
                         {"Comp", {later}},
                         {"Lim", {later}}});
        startTimerHz(15);
    }
    void paint(juce::Graphics& g) override;

private:
    ModularProcessor& processor;
    juce::TextButton mixer;
    float meter = 0;
    juce::Rectangle<int> meterArea;
    void layoutExtra(juce::Rectangle<int>, juce::Rectangle<int> area) override {
        mixer.setBounds(getWidth() - 12 - 64, 8, 64, 22);
        meterArea = area.removeFromBottom(8);
    }
    void timerCallback() override {
        meter = std::max(processor.meterPeak.exchange(0), meter * .85f);
        repaint(meterArea.expanded(2));
        repaint(0, 0, getWidth() - 80, 32);
    }
};
inline void VoiceCase::paint(juce::Graphics& g) {
    ScreenCase::paint(g);
    auto bar = meterArea.toFloat();
    g.setColour(juce::Colour(0xff2a2328));
    g.fillRoundedRectangle(bar, 3);
    const float db = meter > 1e-5f ? 20 * std::log10(meter) : -90.f;
    const float fill = juce::jlimit(0.f, 1.f, (db + 60) / 60);
    g.setColour(db > -1 ? red : db > -9 ? juce::Colour(0xffd7b75d) : juce::Colour(0xff6fae6a));
    g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * fill), 3);
    g.setColour(juce::Colour(0xffd7b75d));
    g.setFont(10);
    g.drawText(meter > 1e-5f ? juce::String(db, 1) + " dBFS" : "silence", getWidth() - 160, 12, 74, 18,
               juce::Justification::centredRight);
}
} // namespace modular_screens
