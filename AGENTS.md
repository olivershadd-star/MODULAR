# Règles de travail pour MODULAR

Ce fichier s'adresse à tout assistant de code (Codex, Claude…) qui modifie ce dépôt.
Il est lu avant chaque tâche. Le propriétaire du projet n'est pas développeur :
il teste à l'oreille et à la main, dans Ableton et en Standalone.

## 1. Règles absolues

1. **Ne modifier que ce qui est demandé.** Pour corriger un bug ou faire une amélioration,
   ne changer que les lignes nécessaires. Ne jamais réécrire, déplacer ou reformater
   une fonction entière, ni un fichier entier, pour un détail.
2. **Rester dans le fichier du thème** (carte ci-dessous). Si un autre fichier doit vraiment
   être touché, le dire avant de le faire.
3. **Ne jamais toucher au son (DSP, `src/`), aux identifiants de paramètres ni au format des
   presets et sessions** si la demande ne les concerne pas. Un identifiant de paramètre
   renommé casse les sessions Ableton existantes.
4. **Les modules se désignent par leur nom, jamais par leur numéro** : `Module::Granular`,
   `Module::FxRack`… (définis dans `src/RackTypes.h`). Ne jamais écrire `t == 23` ou
   `type >= 14`. Un nouveau module s'ajoute **à la fin** de `ModuleType`, jamais au milieu :
   les numéros sont enregistrés dans les sessions.
5. **Une instruction par ligne**, lignes de 110 caractères au plus. Le style est fixé par
   `.clang-format`. Ne jamais remettre plusieurs instructions sur une même ligne.
6. **Pas de fonction géante.** Une nouvelle fonction de plus de 40 lignes doit être découpée.
   Dans l'interface, chaque module a ses propres fonctions (`rebuildFilterControls`,
   `rebuildGranularControls`…) : ajouter ou corriger dans la fonction du module concerné.
7. **Ne pas effacer une correction précédente.** Avant de modifier un bloc, vérifier qu'il ne
   contient pas une correction récente (voir `git log -p` sur le fichier).
8. **Temps réel** : dans le calcul du son, aucune allocation, aucun verrou, aucun accès fichier.

## 2. Méthode pour une liste de bugs

Le propriétaire envoie souvent plusieurs bugs d'un coup. Pour toute la liste :

1. **Diagnostiquer avant de corriger** : pour chaque bug, indiquer la cause et l'endroit du code.
2. **Regrouper** les bugs qui ont la même cause ou qui touchent le même bloc, et corriger
   chaque cause **une seule fois** en tenant compte de tous les bugs du groupe.
3. **Un test par bug** : écrire d'abord un test qui reproduit le bug et échoue, puis corriger
   jusqu'à ce qu'il passe. Tous les anciens tests doivent encore passer.
4. **Compte rendu en mots simples**, sans jargon : pour chaque numéro de bug, ce qui a changé
   et dans quels fichiers. Signaler tout fichier touché hors du thème demandé.

Ne livrer une version que lorsque tous les tests passent.

## 3. Carte du programme

### Son (`src/`) — validé à l'écoute, ne pas toucher sans demande explicite

| Fichier | Contenu |
|---|---|
| `RackTypes.h` | Liste des modules (`ModuleType`, `Module::…`), réglages d'un module, ordre du rack |
| `RackSchema.h`, `LightSchema.h`, `FxSchema.h` | Liste des réglages de chaque module (noms, plages) |
| `RackDsp.h` | Calcul du son des modules classiques (résonateur, filtre, saturation, delay, chorus…) |
| `GranularV2.h` | Granulaire |
| `FmSource.h`, `RackGenerators.h`, `MorphSource.h` | Sources FM, wavetable, morph |
| `CreativeDsp.h` | Frequency shifter, spectral freeze, semi-modulaire |
| `SurgeEffects.h` | Modules Surge (waveshaper, Treemonster, rotary, combulator) |
| `LightDsp.h` | Modules légers (LPG, slew, power memory, envelope follower) |
| `LifeSchema.h` | Réglages des modules de vie DÉRIVE et BANDE, puis du KICK (tableau séparé, numéros de macro après le FX Rack) |
| `DriftDsp.h` | Vie : mouvements lents calculés à partir du temps (DÉRIVE / vie du rack, vie de la source), appliqués par `Engine.h` à la note, aux oscillateurs et aux modules |
| `EngineLife.h` | 1.18.0 : Vie du moteur (un seul réglage, `life_engine`) : défauts fixes de chaque voix, chaleur et alimentation communes, friction du mélange et de l'ampli, souffle. Oscillateurs seulement, jamais les briques ; à 0, moteur d'avant au bit près |
| `TapeDsp.h` | BANDE : saturation douce, pertes d'aigus, wow et flutter, souffle, grave intact, usure |
| `KickDsp.h` | KICK : corps de kick à chaque note (chute de hauteur, longueur, clic), la source se pose dessus |
| `ChassisSchema.h` | Réglages du châssis (1.14.0) : oscillateur B, bruit, sous-oscillateur, wave, enveloppe, pré-écoute ; 1.15.0 : page Vie, transposition, plage du bend, molette de modulation |
| `ChassisSource.h` | Bruit (blanc → rose) et sous-oscillateur du châssis (1.16.0 : sinus, carré, impulsion) |
| `OscTypes.h`, `OscSchema.h` | 1.16.0 : types d'oscillateur (`OscType::…`, ajout **à la fin** seulement), leurs 16 réglages (noms, plages, unités) |
| `OscillatorSlot.h` | 1.16.0 : un emplacement d'oscillateur (A ou B) : fait sonner le type choisi, sync dosable corrigée ; Historique = `MorphSource` sans changement |
| `osc/` | 1.16.0 : un fichier par type (`OscAnalog.h`, `OscWavetable.h` + `OscTables.h`, `OscFm.h`, `OscFormant.h`, `OscNoise.h`, `OscDirty.h`, `OscExcite.h` ; 1.16.1 : `OscSuper.h`, `OscFolder.h`, `OscPhaseDist.h`, `OscAdditive.h`, `OscString.h`, `OscMetal.h`, `OscMachine.h`) et pièces communes (`OscCommon.h`, `OscEngine.h`) |
| `PitchDetect.h` | Détection de la note d'un WAV (racine), hors du calcul du son |
| `FxRackDsp.h`, `AirwindowsDsp.h` | Rack d'effets Airwindows (`AirwindowsDsp.h` est généré : ne pas modifier à la main) |
| `ModulationTargets.h` | Cibles de modulation de chaque module |
| `Engine.h`, `VoiceSource.h` | Voix, source sonore, enchaînement des modules |
| `PerformanceCore.h` | Macros de performance |
| `SimpleSequencer.h` | Séquenceur 16 pas |
| `LoopSync.h` | Boucles d'accompagnement synchronisées au tempo |
| `BounceCapture.h` | Enregistrement du bounce |
| `ControlMath.h`, `SampleIO.h` | Outils de calcul, lecture des WAV |

### Plug-in et interface (`plugin/`)

| Fichier | Contenu |
|---|---|
| `PluginProcessor.h`, `PluginProcessor.cpp` | Paramètres du plug-in, lecture du rack, presets, sauvegarde, traitement audio |
| `RackEditor.h` | Fenêtre (plan coté 1880 × 960 depuis 1.15.2) : potards, emplacements de modules (`RackSlot`, une fonction `rebuild…Controls` par module), détails d'un module, barre Chaîne, rack de 10 emplacements qui défile |
| `PerformancePanels.h` | Panneaux Macros (et fenêtre de dessin, 1.15.2) et Boucles (16 pistes) |
| `PerformanceIO.h`, `BounceIO.h` | Macros, boucles et bounce côté plug-in (fichiers, synchronisation) |
| `SimpleSequenceStrip.h` | Bandeau du séquenceur 16 pas |
| `ToneSource.h` | Source TONE (RMC7) |
| `WindowLayout.h` | Taille de la fenêtre, taille de l'interface (100 / 125 / 150 %) retenue |
| `MainScreens.h` | Écrans du bandeau (onglets, lignes qui défilent, pages qui s'étendent sur l'autre écran, ◀ OK ▶), petits boutons directs, noms des modules |
| `TopCases.h` | Les 4 cases du bandeau : logo et processeur, écran 1 (wave), écran 2 (moteur : Oscill, Base, Mélange, Envel., Niveaux, Hauteur, Vie, Figer), Voix & Master |
| `LibraryBrowser.h` | Bibliothèque de l'écran 1 : dossiers de l'utilisateur, arborescence, liste retenue |
| `FreezeIO.h` | 1.16.0 : Figer (source seule en WAV avec sa note), Ma table, presets d'oscillateur (.anksosc) et de source (.ankssrc), dossier Documents / ANKS Labs / MODULAR |

### Tests

Tous les tests sont dans `tests/` et tournent avec `ctest` (et `Construire_Windows.ps1` sous
Windows). `tests/test_plugin.cpp` vérifie le plug-in lui-même : paramètres, presets,
sauvegarde et rechargement, MIDI. Pour une correction de l'interface ou des presets, ajouter
le test dans `tests/test_plugin.cpp` ; pour le son, dans le test du module concerné.

## 4. Versions et publication

- Numérotation : 1.x = version stable déclarée par le propriétaire. Le troisième chiffre
  (1.11.4 → 1.11.5) pour une correction ou un ajout ; le chiffre du milieu seulement pour un
  changement du moteur. Ne jamais changer de version majeure de soi-même.
- Pour publier : mettre à jour la version dans `CMakeLists.txt`, `version` dans `plugin/MainScreens.h`
  (affichée sous le logo), le titre de `README.md`,
  `docs/MODE_EMPLOI.md` et `tools/build_manual.py`, et la ligne « Nouveau » dans
  `.github/workflows/build-vst3.yml` (et sa copie `build-vst3.yml` à la racine).
  Un envoi sur `main` avec un nouveau numéro publie la version automatiquement.
- Les téléchargements se font par les Releases GitHub (zip numérotés), pas par les artefacts
  Actions.
