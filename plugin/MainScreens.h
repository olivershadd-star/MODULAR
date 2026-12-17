#pragma once
// MODULAR 1.13.0 : bandeau du haut en 4 cases (plan cote, fenetre de reference 1720 x 900).
// Case 1 : logo, version, processeur, MIDI. Case 2 : ecran Fichiers. Case 3 : ecran Moteur.
// Case 4 : Voix & Master. Un ecran = onglets + 5 lignes « nom ... valeur » ; < > change de page,
// molette ou glisser change la valeur de la ligne, OK (ou double-clic) lance l'action de la ligne.
namespace modular_screens {
inline const juce::Colour screenBack{0xff14100a}, screenEdge{0xff3a2c14}, amber{0xffffb347},
    amberLight{0xffffd08a}, panelBack{0xff17161a}, panelEdge{0xff3d3036}, red{0xffe33d49};
inline constexpr const char* version = "1.13.0";
inline juce::Font monoFont(float size) {
    return juce::Font{juce::FontOptions{juce::Font::getDefaultMonospacedFontName(), size, juce::Font::plain}};
}
// Noms des modules, dans l'ordre de ModuleType (menu des emplacements et barre Chaine).
inline const juce::StringArray& moduleNames() {
    static const juce::StringArray names{"Vide",
                                         "Double corps",
                                         "Filtre / EQ",
                                         "Disto / Saturation",
                                         "Granulaire",
                                         "Delay",
                                         "Chorus",
                                         "Decalage de frequence",
                                         "Freeze spectral",
                                         "Semi-modulaire",
                                         "Ring mod",
                                         "Bitcrusher",
                                         "Phaser",
                                         "Peigne / Comb",
                                         "FM",
                                         "Wavetable",
                                         "Surge Waveshaper",
                                         "Surge Treemonster",
                                         "Surge Rotary",
                                         "Surge Combulator",
                                         "LPG / Low-pass gate",
                                         "Texture slew",
                                         "Saturation a memoire",
                                         "Suiveur assignable",
                                         "FX Rack",
                                         "Derive (vie du moteur)",
                                         "Bande magnetique",
                                         "Kick (corps de kick)"};
    return names;
}
// Note MIDI en nom francais : 60 = Do 3.
inline juce::String noteName(int note) {
    const char* names[] = {"Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si"};
    note = juce::jlimit(0, 127, note);
    return juce::String(names[note % 12]) + " " + juce::String(note / 12 - 2);
}
struct Row {
    juce::String name;
    std::function<juce::String()> value;
    std::function<void(int)> step;
    std::function<void()> press;
};
struct Page {
    juce::String tab;
    std::vector<Row> rows;
};
inline Row textRow(juce::String name, juce::String text) {
    return {std::move(name), [text] { return text; }, nullptr, nullptr};
}
// Une ligne qui regle un parametre du plug-in : il reste automatisable et pilotable comme avant.
inline Row parameterRow(juce::AudioProcessorValueTreeState& state, const juce::String& id, juce::String name,
                        std::function<juce::String(float)> format = nullptr) {
    auto* p = state.getParameter(id);
    jassert(p != nullptr);
    Row row;
    row.name = std::move(name);
    row.value = [p, format] {
        const float v = p->convertFrom0to1(p->getValue());
        return format ? format(v) : p->getCurrentValueAsText() + " " + p->getLabel();
    };
    row.step = [p](int direction) {
        const auto range = p->getNormalisableRange();
        const float span = range.end - range.start;
        float inc = range.interval > 0 && span / range.interval <= 200 ? range.interval : span / 100;
        if (juce::ModifierKeys::getCurrentModifiers().isShiftDown())
            inc = range.interval > 0 && span / range.interval <= 200 ? range.interval : span / 1000;
        const float next = range.snapToLegalValue(p->convertFrom0to1(p->getValue()) + float(direction) * inc);
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(next));
        p->endChangeGesture();
    };
    return row;
}
inline Row toggleRow(juce::AudioProcessorValueTreeState& state, const juce::String& id, juce::String name) {
    auto row = parameterRow(state, id, std::move(name),
                            [](float v) { return juce::String(v > .5f ? "Oui" : "Non"); });
    auto* p = state.getParameter(id);
    row.step = [p](int) {
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->getValue() > .5f ? 0.f : 1.f);
        p->endChangeGesture();
    };
    row.press = [step = row.step] {
        step(1);
    };
    return row;
}
class ScreenDisplay final : public juce::Component, private juce::Timer {
public:
    ScreenDisplay() {
        setComponentID("screen_display");
        startTimerHz(8);
    }
    void setPages(std::vector<Page> next) {
        pages = std::move(next);
        page = juce::jlimit(0, juce::jmax(0, int(pages.size()) - 1), page);
        row = 0;
        repaint();
    }
    int currentPage() const { return page; }
    int currentRow() const { return row; }
    const Page& current() const { return pages[size_t(page)]; }
    void showPage(int index) {
        page = (index + int(pages.size())) % juce::jmax(1, int(pages.size()));
        row = 0;
        repaint();
    }
    void selectRow(int index) {
        row = juce::jlimit(0, juce::jmax(0, int(current().rows.size()) - 1), index);
        repaint();
    }
    void step(int direction) {
        if (pages.empty() || current().rows.empty())
            return;
        if (auto& r = current().rows[size_t(row)]; r.step)
            r.step(direction);
        repaint();
    }
    void ok() {
        if (pages.empty() || current().rows.empty())
            return;
        if (auto& r = current().rows[size_t(row)]; r.press)
            r.press();
        repaint();
    }
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override {
        if (rowAt(e.y) >= 0)
            ok();
    }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
        if (int r = rowAt(e.y); r >= 0)
            selectRow(r);
        wheel += w.deltaY;
        if (std::abs(wheel) >= .1f) {
            step(wheel > 0 ? 1 : -1);
            wheel = 0;
        }
    }

private:
    std::vector<Page> pages;
    int page = 0, row = 0, dragAnchor = 0;
    float wheel = 0;
    static constexpr int tabHeight = 18;
    float rowHeight() const { return (float(getHeight()) - tabHeight - 10) / 5.f; }
    int rowAt(int y) const {
        if (y < tabHeight + 4 || pages.empty())
            return -1;
        int r = int((float(y) - tabHeight - 6) / rowHeight());
        return r >= 0 && r < int(current().rows.size()) ? r : -1;
    }
    std::vector<juce::Rectangle<int>> tabAreas() const;
    void timerCallback() override {
        if (isShowing())
            repaint();
    }
};
inline std::vector<juce::Rectangle<int>> ScreenDisplay::tabAreas() const {
    std::vector<juce::Rectangle<int>> areas;
    auto font = monoFont(10.5f);
    int x = 8;
    for (auto& p : pages) {
        int w = juce::GlyphArrangement::getStringWidthInt(font, p.tab) + 8;
        areas.emplace_back(x, 4, w, tabHeight - 4);
        x += w + 6;
    }
    return areas;
}
inline void ScreenDisplay::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(.5f);
    g.setColour(screenBack);
    g.fillRoundedRectangle(r, 6);
    g.setColour(screenEdge);
    g.drawRoundedRectangle(r, 6, 1);
    if (pages.empty())
        return;
    g.setFont(monoFont(10.5f));
    auto tabs = tabAreas();
    for (size_t i = 0; i < tabs.size(); ++i) {
        if (int(i) == page) {
            g.setColour(amber);
            g.fillRect(tabs[i]);
            g.setColour(screenBack);
        } else
            g.setColour(amber.withAlpha(.65f));
        g.drawText(pages[i].tab, tabs[i], juce::Justification::centred);
    }
    g.setColour(screenEdge.brighter(.4f));
    g.drawHorizontalLine(tabHeight + 2, 8, float(getWidth() - 8));
    g.setFont(monoFont(11.f));
    for (size_t i = 0; i < current().rows.size() && i < 5; ++i) {
        auto& line = current().rows[i];
        auto area = juce::Rectangle<float>(10, tabHeight + 6 + float(i) * rowHeight(), float(getWidth() - 20),
                                           rowHeight())
                        .toNearestInt();
        g.setColour(int(i) == row ? amberLight : amber);
        g.drawText((int(i) == row ? "> " : "  ") + line.name, area, juce::Justification::centredLeft);
        g.drawText(line.value ? line.value() : juce::String{}, area, juce::Justification::centredRight);
    }
}
inline void ScreenDisplay::mouseDown(const juce::MouseEvent& e) {
    auto tabs = tabAreas();
    for (size_t i = 0; i < tabs.size(); ++i)
        if (tabs[i].expanded(3).contains(e.getPosition())) {
            showPage(int(i));
            return;
        }
    if (int r = rowAt(e.y); r >= 0)
        selectRow(r);
    dragAnchor = e.y;
}
inline void ScreenDisplay::mouseDrag(const juce::MouseEvent& e) {
    const int distance = dragAnchor - e.y;
    if (std::abs(distance) >= 6) {
        step(distance > 0 ? 1 : -1);
        dragAnchor = e.y;
    }
}
// Petit bouton rotatif direct (environ 26 px) avec son etiquette au-dessus.
class DirectKnob final : public juce::Component {
public:
    DirectKnob(juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& name) {
        setup(name);
        slider.setComponentID(id);
        attachment =
            std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state, id, slider);
    }
    // Reglage pas encore construit : bouton grise, sans effet.
    explicit DirectKnob(const juce::String& name, const juce::String& later) {
        setup(name);
        slider.setEnabled(false);
        slider.setTooltip(later);
    }
    void resized() override {
        label.setBounds(0, 0, getWidth(), 10);
        slider.setBounds(getWidth() / 2 - 17, 10, 34, 34);
    }
    juce::Slider slider;

private:
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    void setup(const juce::String& name) {
        addAndMakeVisible(label);
        addAndMakeVisible(slider);
        label.setText(name, juce::dontSendNotification);
        label.setFont(juce::Font{juce::FontOptions{10.f}});
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colour(0xffa59992));
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setColour(juce::Slider::rotarySliderFillColourId, red);
    }
};
// Une case du bandeau : titre, ecran, colonne de commandes (< OK >).
class ScreenCase : public juce::Component {
public:
    ScreenCase(juce::String title, int column, bool sideBySide)
        : heading(std::move(title)), columnWidth(column), across(sideBySide) {
        addAndMakeVisible(screen);
        for (auto* b : {&previous, &ok, &next})
            addAndMakeVisible(*b);
        previous.setButtonText(juce::CharPointer_UTF8("\xe2\x97\x80"));
        next.setButtonText(juce::CharPointer_UTF8("\xe2\x96\xb6"));
        ok.setButtonText("OK");
        ok.setColour(juce::TextButton::buttonColourId, red.darker(.35f));
        previous.onClick = [this] {
            screen.showPage(screen.currentPage() - 1);
        };
        next.onClick = [this] {
            screen.showPage(screen.currentPage() + 1);
        };
        ok.onClick = [this] {
            screen.ok();
        };
        previous.setTooltip("Page precedente");
        next.setTooltip("Page suivante");
        ok.setTooltip("Valider la ligne choisie (molette ou glisser : changer la valeur)");
    }
    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat().reduced(.5f);
        g.setColour(panelBack);
        g.fillRoundedRectangle(r, 8);
        g.setColour(panelEdge);
        g.drawRoundedRectangle(r, 8, 1);
        g.setColour(red);
        g.setFont(juce::Font{juce::FontOptions{11.f, juce::Font::bold}});
        g.drawText(heading.toUpperCase(), 12, 12, getWidth() - 24, 18, juce::Justification::centredLeft);
    }
    void resized() override {
        auto area = getLocalBounds().reduced(12).withTrimmedTop(24);
        auto column = area.removeFromRight(columnWidth);
        area.removeFromRight(12);
        screen.setBounds(area.withTrimmedBottom(extraBelow));
        if (across) {
            auto row = column.removeFromBottom(28);
            int x = row.getX() + (row.getWidth() - 114) / 2;
            previous.setBounds(x, row.getY(), 34, 28);
            ok.setBounds(x + 38, row.getY(), 38, 28);
            next.setBounds(x + 80, row.getY(), 34, 28);
        } else {
            int x = column.getCentreX(), y = column.getCentreY() - 46;
            previous.setBounds(x - 17, y, 34, 28);
            ok.setBounds(x - 19, y + 32, 38, 28);
            next.setBounds(x - 17, y + 64, 34, 28);
        }
        layoutExtra(column, area);
    }
    ScreenDisplay screen;

protected:
    virtual void layoutExtra(juce::Rectangle<int>, juce::Rectangle<int>) {}
    juce::TextButton previous, ok, next;
    juce::String heading;
    int columnWidth = 44, extraBelow = 0;
    bool across = false;
};
} // namespace modular_screens
