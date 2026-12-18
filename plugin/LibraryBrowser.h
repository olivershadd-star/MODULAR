#pragma once
// MODULAR 1.14.0 : bibliotheque de l'ecran 1. Les bibliotheques sont des dossiers de l'ordinateur,
// choisis par l'utilisateur (plusieurs possibles) ; on navigue dans leur arborescence reelle.
// Molette : ligne suivante (pre-ecoute des WAV). Double-clic ou OK : entrer dans un dossier ou charger.
namespace modular_screens {
class LibraryBrowser {
public:
    LibraryBrowser() {
        juce::PropertiesFile file(modular_ui::zoomSettings());
        libraries = juce::StringArray::fromTokens(file.getValue("libraries"), "|", "");
        libraries.removeEmptyStrings();
        // 1.16.0 : le dossier ANKS Labs / MODULAR (sources figees, oscillateurs, sources, Ma table) est
        // toujours une bibliotheque.
        const auto own = ModularProcessor::ankSFolder().getFullPathName();
        if (!libraries.contains(own))
            libraries.insert(0, own);
        juce::File last(file.getValue("libraryFolder"));
        if (last.isDirectory() && rootOf(last) >= 0)
            folder = last;
    }
    juce::StringArray libraries;
    juce::File folder; // dossier ouvert ; vide = liste des bibliotheques
    void save() const {
        juce::PropertiesFile file(modular_ui::zoomSettings());
        file.setValue("libraries", libraries.joinIntoString("|"));
        file.setValue("libraryFolder", folder.getFullPathName());
        file.saveIfNeeded();
    }
    int rootOf(const juce::File& f) const {
        for (int i = 0; i < libraries.size(); ++i) {
            juce::File root(libraries[i]);
            if (f == root || f.isAChildOf(root))
                return i;
        }
        return -1;
    }
    bool atRoot() const {
        return folder != juce::File{} && rootOf(folder) >= 0 &&
               folder == juce::File(libraries[rootOf(folder)]);
    }
    // Chemin affiche en haut de l'ecran : « Bibliotheque / sous-dossier / ... ».
    juce::String path() const {
        if (folder == juce::File{})
            return "Bibliotheques";
        const juce::File root(libraries[juce::jmax(0, rootOf(folder))]);
        auto relative = folder.getRelativePathFrom(root.getParentDirectory());
        return relative.replaceCharacter('\\', '/').replace("/", " / ");
    }
    void enter(const juce::File& f) {
        folder = f;
        save();
    }
    void up() {
        folder = atRoot() || folder == juce::File() ? juce::File() : folder.getParentDirectory();
        save();
    }
    void add(const juce::File& f) {
        if (f.isDirectory() && !libraries.contains(f.getFullPathName()))
            libraries.add(f.getFullPathName());
        save();
    }
    void removeCurrent() {
        if (int i = rootOf(folder); i >= 0)
            libraries.remove(i);
        folder = juce::File();
        save();
    }
    // Sous-dossiers d'abord, puis WAV, AIFF et presets MODULAR, par ordre alphabetique.
    std::vector<juce::File> entries() const {
        std::vector<juce::File> folders, files;
        for (const auto& e :
             juce::RangedDirectoryIterator(folder, false, "*", juce::File::findFilesAndDirectories)) {
            auto f = e.getFile();
            if (f.isHidden())
                continue;
            if (f.isDirectory())
                folders.push_back(f);
            else if (isSound(f) || isPreset(f))
                files.push_back(f);
        }
        auto byName = [](const juce::File& a, const juce::File& b) {
            return a.getFileName().compareNatural(b.getFileName()) < 0;
        };
        std::sort(folders.begin(), folders.end(), byName);
        std::sort(files.begin(), files.end(), byName);
        folders.insert(folders.end(), files.begin(), files.end());
        return folders;
    }
    static bool isSound(const juce::File& f) { return f.hasFileExtension("wav;aif;aiff"); }
    static bool isPreset(const juce::File& f) {
        return f.hasFileExtension("anksres;ankschain;anksmod;anksosc;ankssrc");
    }
};
} // namespace modular_screens
