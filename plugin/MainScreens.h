#pragma once
// MODULAR 1.13.0 : bandeau du haut en 4 cases (plan cote, fenetre de reference 1720 x 900).
// Case 1 : logo, version, processeur, MIDI. Case 2 : ecran Fichiers. Case 3 : ecran Moteur.
// Case 4 : Voix & Master. Un ecran = onglets + 5 lignes « nom ... valeur » ; < > change de page,
// molette ou glisser change la valeur de la ligne, OK (ou double-clic) lance l'action de la ligne.
namespace modular_screens {
inline const juce::Colour screenBack{0xff14100a}, screenEdge{0xff3a2c14}, amber{0xffffb347},
    amberLight{0xffffd08a}, panelBack{0xff17161a}, panelEdge{0xff3d3036}, red{0xffe33d49};
inline constexpr const char* version = "1.16.10";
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
                                         "Derive (dans la page Vie)",
                                         "Bande magnetique",
                                         "Kick (corps de kick)",
                                         "Controle 1 (ecran 1)",
                                         "Controle 2 (ecran 2)"};
    return names;
}
// Note MIDI en nom francais : 60 = Do 3.
inline juce::String noteName(int note) {
    const char* names[] = {"Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si"};
    note = juce::jlimit(0, 127, note);
    return juce::String(names[note % 12]) + " " + juce::String(note / 12 - 2);
}
// Formats d'affichage des lignes.
inline juce::String percentText(float v) {
    return juce::String(juce::roundToInt(v * 100)) + " %";
}
// 1.15.0 : destinations de la molette de modulation (reglage mod_wheel, voir anks::wheelFields).
inline juce::String wheelText(float v) {
    const int n = juce::roundToInt(v);
    if (n >= anks::wheelFirstMacro)
        return "Macro " + juce::String(n - anks::wheelFirstMacro + 1);
    const char* names[] = {"rien",     "Vie (quantite)", "Derive des oscillateurs",
                           "Niveau B", "Bruit",          "Glisse"};
    return names[juce::jlimit(0, 5, n)];
}
inline juce::String dbText(float v) {
    return v <= anks::offDb ? juce::String("coupe") : juce::String(v, 1) + " dB";
}
inline juce::String shapeText(float v) {
    const char* names[] = {"Sinus", "Triangle", "Scie", "Carre"};
    const float position = v * 3;
    const int frame = juce::jlimit(0, 2, int(position));
    return juce::String(names[frame]) + ">" + names[frame + 1] + " " +
           juce::String(juce::roundToInt((position - float(frame)) * 100)) + "%";
}
inline juce::String utf8(const char* text) {
    return juce::String(juce::CharPointer_UTF8(text));
}
struct Row {
    juce::String name;
    std::function<juce::String()> value;
    std::function<void(int)> step;
    std::function<void()> press;
    // 1.14.0 : reglage du plug-in tenu par la ligne (pour les modules Controle), interrupteur, choix d'une
    // ligne de liste (pre-ecoute de la bibliotheque).
    juce::String paramId;
    bool toggle = false;
    std::function<void()> select;
    // 1.16.0 : false = ligne que les modules Controle ne prennent pas (choix du type d'oscillateur).
    bool knob = true;
    bool clickToOpen = false;
};
// Une page. 1.14.0 : « lent » = lignes affichees sur l'autre ecran (la page s'etend sur deux ecrans) ;
// « list » = liste a parcourir (molette : ligne suivante, double-clic : ouvrir / charger).
struct Page {
    juce::String tab;
    std::vector<Row> rows;
    std::vector<Row> lent;
    juce::String lentTitle, title;
    bool list = false;
    std::function<juce::String()> caption;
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
    row.paramId = id;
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
    row.toggle = true;
    return row;
}
class ScreenDisplay final : public juce::Component, private juce::Timer {
public:
    ScreenDisplay() {
        setComponentID("screen_display");
        startTimerHz(8);
    }
    std::function<void()> onPageChange;
    void setPages(std::vector<Page> next) {
        pages = std::move(next);
        page = juce::jlimit(0, juce::jmax(0, int(pages.size()) - 1), page);
        row = first = 0;
        changed();
    }
    // Remplace les lignes d'une page (bibliotheque : contenu du dossier ouvert).
    int pageCount() const { return int(pages.size()); }
    int capacity() const { return visible; }
    void setMenuActive(bool active) { menuActive = active; repaint(); }
    void replacePage(int index, Page value) {
        pages.at(size_t(index)) = std::move(value);
        changed();
    }
    void setRows(int index, std::vector<Row> rows) {
        pages[size_t(index)].rows = std::move(rows);
        if (index == page && !borrowed) {
            row = first = 0;
            changed();
        }
    }
    int currentPage() const { return page; }
    int currentRow() const { return row; }
    const Page& current() const { return borrowed ? borrowedPage : pages[size_t(page)]; }
    const Page& ownPage() const { return pages[size_t(page)]; }
    const std::vector<Row>& visibleRows() const { return current().rows; }
    bool isBorrowed() const { return borrowed; }
    int revision() const { return changes; }
    void showPage(int index);
    // 1.14.0 : l'ecran est prete a la page d'un autre ecran (moitie de page), puis rendu.
    void borrow(std::vector<Row> rows, const juce::String& title, bool list = false);
    void release();
    void selectRow(int index);
    void step(int direction);
    void ok() {
        if (visibleRows().empty())
            return;
        if (auto press = visibleRows()[size_t(row)].press)
            press();
        repaint();
    }
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override {
        if (int row = rowAt(e.y); row >= 0 && !visibleRows()[size_t(row)].clickToOpen)
            ok();
    }
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override;
    void scrollBy(int direction);
    static constexpr int arrowStrip = 22;

private:
    std::vector<Page> pages;
    Page borrowedPage;
    bool borrowed = false, menuActive = true;
    int page = 0, row = 0, first = 0, dragAnchor = 0, changes = 0;
    float wheel = 0;
    // 1.15.2 : autant de lignes que la hauteur de l'ecran en permet (5 au minimum, 18 points par ligne).
    static constexpr int tabHeight = 18, lineHeight = 18;
    int visible = 5;
    void resized() override { visible = juce::jmax(5, (getHeight() - tabHeight - 10) / lineHeight); }
    void changed() {
        ++changes;
        repaint();
    }
    float rowHeight() const { return (float(getHeight()) - tabHeight - 10) / float(visible); }
    int rowAt(int y) const {
        if (y < tabHeight + 4)
            return -1;
        int r = first + int((float(y) - tabHeight - 6) / rowHeight());
        return r >= 0 && r < int(visibleRows().size()) ? r : -1;
    }
    std::vector<juce::Rectangle<int>> tabAreas() const;
    void paintRows(juce::Graphics& g);
    void timerCallback() override {
        if (isShowing())
            repaint();
    }
};
inline void ScreenDisplay::showPage(int index) {
    if (pages.empty())
        return;
    borrowed = false;
    page = (index + int(pages.size())) % int(pages.size());
    row = first = 0;
    changed();
    if (onPageChange)
        onPageChange();
}
inline void ScreenDisplay::borrow(std::vector<Row> rows, const juce::String& title, bool list) {
    borrowedPage = {};
    borrowedPage.tab = title;
    borrowedPage.rows = std::move(rows);
    borrowedPage.list = list;
    borrowed = true;
    row = first = 0;
    changed();
}
inline void ScreenDisplay::release() {
    if (!borrowed)
        return;
    borrowed = false;
    row = first = 0;
    changed();
}
inline void ScreenDisplay::selectRow(int index) {
    const int count = int(visibleRows().size());
    const int next = juce::jlimit(0, juce::jmax(0, count - 1), index);
    const bool moved = next != row;
    row = next;
    first = juce::jlimit(juce::jmax(0, row - visible + 1), row, first);
    repaint();
    if (moved && count > 0 && visibleRows()[size_t(row)].select)
        visibleRows()[size_t(row)].select();
}
inline void ScreenDisplay::step(int direction) {
    if (visibleRows().empty())
        return;
    if (auto stepper = visibleRows()[size_t(row)].step)
        stepper(direction);
    repaint();
}
inline void ScreenDisplay::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) {
    wheel += w.deltaY;
    if (std::abs(wheel) < .1f)
        return;
    const int direction = wheel > 0 ? 1 : -1;
    wheel = 0;
    // 1.15.1 : la molette sur la bande des fleches fait defiler les lignes.
    if (e.x >= getWidth() - arrowStrip) {
        scrollBy(-direction);
        return;
    }
    // Liste : la molette fait defiler la ligne choisie. Ailleurs : elle regle la ligne sous la souris.
    if (current().list) {
        selectRow(row - direction);
        return;
    }
    if (int r = rowAt(e.y); r >= 0)
        selectRow(r);
    step(direction);
}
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
        const bool active = menuActive && int(i) == page;
        if (active) {
            g.setColour(amber);
            g.fillRect(tabs[i]);
            g.setColour(screenBack);
        } else
            g.setColour(amber.withAlpha(.65f));
        g.drawText(pages[i].tab, tabs[i], juce::Justification::centred);
    }
    if (auto caption = current().caption) {
        g.setColour(amberLight);
        const int x = tabs.empty() ? 8 : tabs.back().getRight() + 10;
        g.drawText(caption(), x, 4, getWidth() - x - 8, tabHeight - 4, juce::Justification::centredRight);
    }
    g.setColour(screenEdge.brighter(.4f));
    g.drawHorizontalLine(tabHeight + 2, 8, float(getWidth() - 8));
    paintRows(g);
}
inline void ScreenDisplay::paintRows(juce::Graphics& g) {
    const auto& rows = visibleRows();
    g.setFont(monoFont(11.f));
    for (int i = first; i < int(rows.size()) && i < first + visible; ++i) {
        auto& line = rows[size_t(i)];
        auto area = juce::Rectangle<float>(10, tabHeight + 6 + float(i - first) * rowHeight(),
                                           float(getWidth() - 26), rowHeight())
                        .toNearestInt();
        g.setColour(i == row ? amberLight : amber);
        g.drawText((i == row ? "> " : "  ") + line.name, area, juce::Justification::centredLeft);
        g.drawText(line.value ? line.value() : juce::String{}, area, juce::Justification::centredRight);
    }
    // Petites fleches : il y a d'autres lignes au-dessus ou en dessous.
    // 1.15.1 : elles se cliquent (voir mouseDown) ; la molette sur elles fait aussi defiler.
    g.setColour(amber.withAlpha(.9f));
    g.setFont(monoFont(13.f));
    if (first > 0)
        g.drawText(juce::CharPointer_UTF8("\xe2\x96\xb2"), getWidth() - 19, tabHeight + 6, 16, 16,
                   juce::Justification::centred);
    if (first + visible < int(rows.size()))
        g.drawText(juce::CharPointer_UTF8("\xe2\x96\xbc"), getWidth() - 19, getHeight() - 20, 16, 16,
                   juce::Justification::centred);
}
inline void ScreenDisplay::mouseDown(const juce::MouseEvent& e) {
    auto tabs = tabAreas();
    for (size_t i = 0; i < tabs.size(); ++i)
        if (tabs[i].expanded(3).contains(e.getPosition())) {
            showPage(int(i));
            return;
        }
    // 1.15.1 : bande des fleches, a droite : moitie haute = monter, moitie basse = descendre.
    if (e.x >= getWidth() - arrowStrip && e.y > tabHeight + 2) {
        scrollBy(e.y < (tabHeight + getHeight()) / 2 ? -1 : 1);
        return;
    }
    if (int r = rowAt(e.y); r >= 0) {
        selectRow(r);
        if (visibleRows()[size_t(r)].clickToOpen)
            ok();
    }
    dragAnchor = e.y;
}
inline void ScreenDisplay::scrollBy(int direction) {
    const int count = int(visibleRows().size());
    first = juce::jlimit(0, juce::jmax(0, count - visible), first + direction);
    const int next = juce::jlimit(first, juce::jmax(first, juce::jmin(count, first + visible) - 1), row);
    if (next != row)
        selectRow(next);
    repaint();
}
inline void ScreenDisplay::mouseDrag(const juce::MouseEvent& e) {
    const int distance = dragAnchor - e.y;
    if (std::abs(distance) >= 6 && !current().list) {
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
// 1.14.0 : deux cases sont liees (partner) : une page qui s'etend prete l'ecran de l'autre case. L'ecran
// prete change de couleur, dit qui l'occupe et montre un bouton pour revenir (Bibliotheque ou Moteur).
class ScreenCase : public juce::Component {
public:
    ScreenCase(juce::String title, juce::String owner, juce::String backText, int column, bool sideBySide)
        : heading(std::move(title)), ownerName(std::move(owner)), columnWidth(column), across(sideBySide) {
        addAndMakeVisible(screen);
        for (auto* b : {&previous, &ok, &next})
            addAndMakeVisible(*b);
        addChildComponent(back);
        back.setButtonText(backText);
        back.setComponentID("screen_back");
        back.setTooltip("Rendre cet ecran a ses propres pages");
        back.onClick = [this] {
            screen.release();
            refreshLinks();
        };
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
        screen.onPageChange = [this] {
            menuSelected();
            lendToPartner();
        };
        previous.setTooltip("Page precedente");
        next.setTooltip("Page suivante");
        ok.setTooltip("Valider la ligne choisie (comme un double-clic)");
    }
    // Lie deux cases ; la page affichee de chacune peut alors s'etendre sur l'autre.
    static void link(ScreenCase& a, ScreenCase& b) {
        a.partner = &b;
        b.partner = &a;
        a.primary = b.primary = &a;
        a.activeOwner = &a;
        a.lendToPartner();
    }
    // L'autre case affiche-t-elle en ce moment la moitie d'une de mes pages ?
    bool lending() const { return partner && partner->screen.isBorrowed() && partner->borrower == this; }
    bool menuIsActive() const { return primary && primary->activeOwner == this; }
    void refreshShared() {
        if (primary && primary->activeOwner)
            primary->activeOwner->lendToPartner();
    }
    void lendToPartner() {
        if (!primary || !primary->partner)
            return;
        primary->activeOwner = this;
        auto page = screen.ownPage();
        auto* right = primary->partner;
        if (page.lent.empty() && !page.list && page.rows.size() > size_t(primary->screen.capacity())) {
            auto split = page.rows.begin() + primary->screen.capacity();
            page.lent.assign(split, page.rows.end());
            page.rows.erase(split, page.rows.end());
        }
        primary->screen.borrow(page.rows, page.title.isEmpty() ? page.tab : page.title, page.list);
        right->screen.borrow(page.lent, page.lentTitle, page.list);
        primary->screen.setMenuActive(this == primary);
        right->screen.setMenuActive(this == right);
        primary->borrower = right->borrower = this;
        refreshLinks();
    }
    void paint(juce::Graphics& g) override;
    void resized() override;
    ScreenDisplay screen;

protected:
    virtual void menuSelected() {}
    virtual void layoutExtra(juce::Rectangle<int>, juce::Rectangle<int>) {}
    juce::TextButton previous, ok, next, back;
    juce::String heading, ownerName;
    int columnWidth = 44, extraBelow = 0;
    // 1.16.2 : place gardee a droite du titre pour des boutons de la case (Play osc., Retour).
    int headerReserve = 0;
    bool across = false;
    ScreenCase *partner = nullptr, *borrower = nullptr, *primary = nullptr, *activeOwner = nullptr;
    void refreshLinks() {
        back.setVisible(false);
        repaint();
        if (partner) {
            partner->back.setVisible(false);
            partner->repaint();
        }
    }
};
inline void ScreenCase::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(.5f);
    g.setColour(panelBack);
    g.fillRoundedRectangle(r, 8);
    g.setColour(panelEdge);
    g.drawRoundedRectangle(r, 8, 1);
    juce::String title = heading.toUpperCase();
    if (screen.current().tab.isNotEmpty())
        title += " / " + screen.current().tab;
    g.setColour(red);
    g.setFont(juce::Font{juce::FontOptions{11.f, juce::Font::bold}});
    g.drawText(title, 12, 12, getWidth() - 24 - juce::jmax(headerReserve, back.isVisible() ? 120 : 100), 18,
               juce::Justification::centredLeft);
}
inline void ScreenCase::resized() {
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
    back.setBounds(getWidth() - 122, 6, 110, 20);
    layoutExtra(column, area);
}
} // namespace modular_screens
