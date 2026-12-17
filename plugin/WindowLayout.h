#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_data_structures/juce_data_structures.h>
namespace modular_ui {
// Plan cote de la fenetre (1.15.2) : remplit un ecran 1920 x 1080 (barre des taches et titre deduits).
inline constexpr int designWidth = 1880, designHeight = 960;
// Display areas are JUCE logical coordinates, already adjusted for Windows DPI.
inline juce::Point<int> initialEditorSize(juce::Rectangle<int> work, int zoom = 100) {
    return {juce::jlimit(1, designWidth * zoom / 100, work.getWidth() - 24),
            juce::jlimit(1, designHeight * zoom / 100, work.getHeight() - 56)};
}
// Taille de l'interface (100, 125 ou 150 %), retenue d'une ouverture a l'autre (1.13.0).
inline juce::PropertiesFile::Options zoomSettings() {
    juce::PropertiesFile::Options o;
    o.applicationName = "MODULAR";
    o.folderName = "ANKS Labs";
    o.filenameSuffix = "settings";
    o.osxLibrarySubFolder = "Application Support";
    return o;
}
inline int savedZoom() {
    juce::PropertiesFile file(zoomSettings());
    const int zoom = file.getIntValue("interfaceZoom", 100);
    return zoom == 125 || zoom == 150 ? zoom : 100;
}
inline void saveZoom(int zoom) {
    juce::PropertiesFile file(zoomSettings());
    file.setValue("interfaceZoom", zoom);
    file.saveIfNeeded();
}
inline juce::Rectangle<int> fittedWindow(juce::Rectangle<int> bounds, juce::Rectangle<int> work) {
    auto safe = work.reduced(12);
    if (safe.isEmpty())
        safe = work;
    int width = juce::jlimit(1, safe.getWidth(), bounds.getWidth()),
        height = juce::jlimit(1, safe.getHeight(), bounds.getHeight());
    return {juce::jlimit(safe.getX(), safe.getRight() - width, bounds.getX()),
            juce::jlimit(safe.getY(), safe.getBottom() - height, bounds.getY()), width, height};
}
inline void enableWindowControls(juce::DocumentWindow& window) {
    window.setTitleBarButtonsRequired(juce::DocumentWindow::allButtons, false);
}
} // namespace modular_ui
