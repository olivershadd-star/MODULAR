<div align="center">

# ANKS LABS / MODULAR
### HYBRID SYNTHESIS · RESONANCE · DSP LAB

**1.11.0 — ligne de 16 pas directement sous le rack — version expérimentale**

**BUILD. BREAK. REWIRE. LISTEN.**

[Sources](https://github.com/olivershadd-star/MODULAR) · [Toutes les versions](https://github.com/olivershadd-star/MODULAR/releases) · [Rapports de compilation](https://github.com/olivershadd-star/MODULAR/actions)

</div>

## Source TONE expérimentale — 1.10

Menu **Source → TONE / RMC7 (essai)**, puis choisir l’un des six sons :
Sub Bass, Square Lead, Warm Pad, Pluck, Bell ou Dark Drone. Ce moteur C++
provient de notre projet RMC7 ; il ne s’agit pas du moteur propriétaire Roland.
Il remplace le WAV à l’entrée du rack et laisse les huit emplacements libres.
Les presets gardent leurs enveloppes ; Attaque, Relâchement et Racine du WAV
sont désactivés dans ce mode. Importer un WAV repasse à la source WAV.

La limite de polyphonie reste commune (huit voix par défaut). Les sons à plusieurs
partials coûtent davantage qu’un WAV : commencer par quatre ou huit voix et un
rack léger. Essai volontairement limité à six sons, sans unison ni effets de piste.
La ligne simple de 16 pas est visible sous le rack, sans page supplémentaire.
Voir [la notice TONE](docs/TONE_1_10.md) et les mesures dans Diagnostics.

## ⬇ TÉLÉCHARGER ET INSTALLER — DOWNLOAD

[![TÉLÉCHARGER LA DERNIÈRE VERSION](https://img.shields.io/github/v/release/olivershadd-star/MODULAR?include_prereleases&sort=date&display_name=tag&style=for-the-badge&logo=github&logoColor=F7FAFF&label=T%C3%89L%C3%89CHARGER&labelColor=10151E&color=EF343E)](../../releases) [![TOUTES LES VERSIONS](https://img.shields.io/badge/TOUTES_LES-VERSIONS-F5C343?style=for-the-badge&labelColor=10151E)](../../releases)

1. Clique sur **TÉLÉCHARGER**, puis, dans la rubrique *Assets*, télécharge `MODULAR-Windows-x64-X.Y.Z.zip` (X.Y.Z = numéro de version : prends toujours le plus grand).
2. Clic droit sur le ZIP → **Extraire tout**.
3. **Plugin pour Ableton** : copie le dossier `Modular.vst3` dans `C:\Program Files\Common Files\VST3`.
4. Dans Live : **Préférences → Plug-ins → Dossier système VST3 = On**, puis **Relancer l'analyse**.
5. **Sans Ableton** : lance `Standalone\Modular.exe`. Aucune installation. Détails dans `INSTALLATION.txt` (aussi dans le ZIP).

*Windows peut afficher « Windows a protégé votre ordinateur » : clique sur **Informations complémentaires → Exécuter quand même** (programme gratuit non signé, c'est normal).*

**EN —** Click **DOWNLOAD**, get `MODULAR-Windows-x64-X.Y.Z.zip` from *Assets*, extract it and copy `Modular.vst3` to `C:\Program Files\Common Files\VST3`, or run `Standalone\Modular.exe`.

---

**Modular est un instrument de sound design très expérimental.** La source et l’ordre des traitements font partie de la création : certaines combinaisons donnent des textures riches, d’autres un résultat brouillé, excessif ou saturé. Il ne garantit pas un résultat musical avec chaque source et chaque chaîne. Les fichiers personnels importés permettent d’explorer d’autres matières que la banque intégrée.

Modular est un instrument C++20 / JUCE 8.0.6, VST3 et application autonome Windows x64. Une source unique alimente une chaîne de huit emplacements : WAV personnel, banque de 36 excitations, onde interne ou FM à deux opérateurs. Les modules traitent le signal reçu et n’ajoutent pas automatiquement une seconde source.

## Révision actuelle : 1.11.0

La ligne de 16 pas sous le rack permet de travailler sans clavier MIDI et sans Ableton : PLAY/STOP, tempo, activation des pas, hauteur en demi-tons et vélocité. Aucun générateur de notes ni fonction de trig. [Mode d’emploi](docs/SEQUENCE_SIMPLE_1_11.md).

### Moteur audio hérité de 1.8.1

Granulaire **Classique / Live / Nuage / Sync**, largeur stéréo, gel, reverse, fenêtres et parcours. La FM en traitement reçoit des commandes d’entrée utiles et évite un opérateur inutilisé. Les WAV gardent leur stéréo dans le rack ; les anciens presets retrouvent leur rendu historique. Le Freeze spectral et le décalage de fréquence proposent des chemins sec/mix/OFF alignés avec latence déclarée à l’hôte.

[Détail, commandes et compatibilité](docs/MODULES_1_8_0.md) · [Mesures du granulaire](docs/PERFORMANCES_GRANULAIRE_V2.md) · [Audit comparatif des 19 modules](docs/AUDIT_MODULAR_2026_12_03.md). La bibliothèque garde **19 types**, disponibles dans chacun des huit emplacements.

## Interface

Noir graphite, rouge profond, accents jaune mat et blanc cassé. Logo géométrique ANKS, circuits gravés discrets et potards à traits fins.

La page Rack affiche les huit modules, les réglages de source et une barre de polyphonie. Les huit cadres sont identiques, en grille fixe de deux colonnes et quatre rangées. Tous les potards utilisent la même cellule de 70×88 dans le dessin de référence, quelle que soit la quantité de commandes du module. Les cases non utilisées restent libres. La page entière est mise à l’échelle uniformément pour entrer dans la fenêtre ; elle ne défile pas et les modules ne sont pas redimensionnés séparément.

La fenêtre s’ouvre au maximum à 960×640, ou plus petite selon l’écran. La barre de l’application autonome conserve **réduire, agrandir/restaurer et fermer**. Le clavier à l’écran reste retiré. Le séquenceur est accessible sur sa propre page. La page compacte reste cadrée dans la fenêtre. Les panneaux secondaires FM et de détails gardent les mêmes potards et la même échelle que la page. Sur une petite fenêtre, tous les contrôles de la page diminuent ensemble.

Le compteur Audio indique le temps de calcul par rapport au budget du bloc. Pic et retards repartent de zéro à la préparation audio ; ce compteur ne mesure pas les pertes du pilote. Les modules OFF suspendent leur DSP après le fondu. ON repart avec une mémoire propre. Le mode Granulaire Classique conserve le rendu précédent ; V2 utilise un lecteur distinct.

## Charge et polyphonie

Le menu **Polyphonie** du panneau inférieur limite le nombre de voix complètes calculées, de 1 à 16. Le compteur inclut les notes et leurs queues. Commencer par **8**, ou **4** avec une chaîne lourde sur un PC modeste, puis comparer avec les mêmes réglages audio. Les nouveaux instruments démarrent à **8 voix**. Un projet qui enregistre 4, 8 ou 16 conserve son choix. Les très anciens projets sans ce réglage retrouvent 16 pour préserver leur capacité initiale.

Les nouveaux déclenchements remplacent en priorité une voix relâchée, puis la plus ancienne. Une transition de 3 ms relie sa dernière contribution à la nouvelle voix. Réduire la limite peut donc raccourcir des queues, y compris un freeze audible. Il n’y a pas de seconde chaîne complète ajoutée pendant le fondu.

Le freeze en direct utilise une reconstruction équivalente sans FFT/IFFT. Quand il est maintenu, les traitements spectraux sont répartis entre les voix et les emplacements. Le coût moyen d’un maintien n’est pas supprimé. Le décalage de la grille d’analyse peut changer l’instant de capture de moins de 256 échantillons (5,33 ms à 48 kHz) ; le retard du chemin live reste de 1024 échantillons après démarrage. Voir [la validation et les limites](docs/PERFORMANCES_1_4_1.md).

## Bibliothèque

| Traitement | Usage |
| --- | --- |
| Double corps | Deux corps résonants indépendants ou liés, balance, accord, brillance et position |
| Filtre / EQ | Filtre multimode modulé ou EQ quatre bandes |
| Saturation | Douce, dure ou wavefolding |
| Granulaire | Fragments capturés dans le signal entrant, hauteur, dispersion et densité |
| Delay | Échos avec feedback et couleur |
| Chorus | Trois voix modulées par canal |
| Décalage de fréquence | Déplacement signé en Hz, textures inharmoniques |
| Freeze spectral | Capture et maintien du spectre |
| Semi-modulaire | VCF, VCA, ADSR, LFO et deux routages de modulation, sans oscillateur ajouté |
| **Ring mod** | Métaux et battements par multiplication avec une sinusoïde ; ne produit aucun son sans entrée |
| **Bitcrusher** | Résolution 2–16 bits et maintien d’échantillons 1–64 ; aliasing et marches font partie de cet effet |
| **Phaser** | Six étages all-pass, LFO, profondeur, centre et feedback bipolaire |
| **Peigne / Comb** | Ligne accordée en Hz et feedback bipolaire, pour tubes et résonances |

Les quatre nouveaux effets sont des implémentations propres à Modular, sans code de firmware M-VAVE incorporé. Voir [l’étude FM‑1](docs/RECHERCHE_FM1.md) pour les moteurs candidats et leurs contraintes.

## Source et jeu

Importer un WAV ou choisir une excitation intégrée sélectionne la source WAV. FM sélectionne la source FM en amont de toute la chaîne. Les sources ne sont pas additionnées. La FM propose rapport, intensité, feedback, sensibilité à la vélocité et enveloppes de modulation/volume. Son suréchantillonnage 2× réduit l’aliasing sans l’éliminer aux réglages extrêmes.

Les notes viennent du MIDI externe : clips Ableton, générateur MIDI ou contrôleur connecté. En autonome, sélectionner une entrée MIDI dans les réglages audio/MIDI. Le tempo de l’hôte reste utilisé par les effets synchronisés ; sans hôte, le tempo de référence est 120 BPM. Le menu de presets propose création complète, chaîne ou module A–F. Les créations complètes embarquent leur WAV ; les chaînes conservent la source actuelle. Les anciens paramètres de séquence restent des emplacements inertes pour préserver les indices d’automation, et ne commandent pas le nouveau lecteur monopiste.

## Compatibilité

Le nom du VST3 et de l’exécutable est **Modular**. Les codes VST3 `Anks` / `Arlc` sont conservés ; retirer l’ancien bundle du dossier scanné pour éviter deux produits avec la même identité. Les extensions de presets existantes sont conservées pour charger les fichiers précédents.

Les indices et identifiants des anciens paramètres restent en place, les nouveaux sont ajoutés à la fin. Les 24 anciens ordres bruts gardent leur sens, avec E/F vides à la restauration d’un ancien état. Les chaînes de schémas 1–3 remettent E/F à vide. Les listes de types et d’ordre sont étendues : **vérifier les automations enregistrées en valeurs normalisées**, dont l’interprétation peut changer dans l’hôte. Sauvegarder une copie des projets avant remplacement.

## Compilation et vérification

Lancer `Construire_Windows.ps1` avec CMake et Visual Studio C++/SDK Windows, ou le workflow **VST3 Windows**. JUCE 8.0.6 est épinglé à son commit. L’artifact **Modular-Windows-1.4.1** contient `Modular.vst3`, `Standalone/Modular.exe` et les diagnostics. Les rapports de tests, mesures et deux aperçus de l’interface sont publiés séparément.

Les tests couvrent le moteur, le MIDI externe, les effets, la FM, le vrai bypass des treize traitements, les 720 ordres, la conservation des 24 anciens ordres, les mémoires stéréo, l’absence d’allocation pendant le rendu et les presets du plugin. Le banc inclut FM + six traitements mixtes et six résonateurs. Six emplacements ne garantissent pas six traitements lourds sans dépassement sur tout PC : le buffer, la polyphonie, les queues et les réglages comptent. Voir [les changements](docs/PERFORMANCES_1_4_1.md) et les protocoles dans `docs/PERFORMANCES.md`.

## Révision 1.4.3 des modules

Le granulaire donne davantage de course aux petites valeurs de taille, densité, recul et dispersion. Les potards concernés demandent un geste plus long ; leurs plages complètes restent accessibles. Les pas de taille/recul passent à 0,1 ms et la densité à 0,01 grain/s. La courbe des paramètres envoyés par Ableton et les valeurs enregistrées restent inchangées : cette nouvelle répartition est celle des potards de Modular.

Les transitions granulaires sont lissées sur 10 ms et les attaques de grains adoucies (jusqu’à 5 ms) ; le résultat granulaire peut donc différer des anciennes versions. Le double corps utilise un calcul d’accord direct, vérifié contre la recherche précédente. Le LFO du semi-modulaire évite un calcul trigonométrique par échantillon. Aucune réduction du nombre de modes, des six emplacements ou de la polyphonie maximale.

Le dossier Diagnostics contient aussi `bench_modules.exe`, un banc isolant les treize types de modules avec une et neuf voix stéréo, réglages fixes puis balayés. Ce banc ne reproduit pas toute la charge d’Ableton. Voir [le détail et les limites de la révision](docs/MODULES_1_4_2.md).

## Base épurée 1.4.4

Suppression du moteur de séquence, de son interface et du clavier logiciel. Le rendu ne parcourt plus les pas à chaque échantillon et ne fusionne plus de file MIDI de clavier. Les six cadres et la taille logique des potards restent identiques ; le dessin complet passe de 1200×866 avec clavier séparé à 1200×732 sans clavier. Le rafraîchissement des mesures ne demande plus de repeindre toute la fenêtre. Cela simplifie le produit sans garantir un fort gain sur le calcul des modules.

L’[analyse initiale des treize modules](docs/ANALYSE_MODULES.md) a servi de base à la révision 1.5.0. Le [détail des réglages livrés et des mesures](docs/MODULES_1_5_0.md) distingue les ajouts réalisés des pistes encore ouvertes.

## Modules enrichis 1.5.0

Huit cellules identiques par module, avec **Mix** et **Sortie dB** toujours aux deux dernières positions. Les six premiers emplacements accueillent les réglages propres au traitement ; les cellules inutilisées restent vides. Les cadres, potards et six emplacements du rack gardent leurs dimensions. Pas de retour du séquenceur ou du clavier à l’écran.

Peigne : accord fin, amortissement et mouvement ; ring mod : formes sinus/triangle/carré, passage Ring/AM et mouvement ; bitcrusher : instabilité d’horloge, dither dosable, drive d’entrée et couleur. Le granulaire ajoute la douceur de fenêtre ; le delay la couleur de boucle et l’écart temporel stéréo ; le chorus le délai moyen, la largeur, la répartition des trois voix et le feedback. Le phaser conserve six étages avec étalement et déphasage stéréo. Filtre/EQ, saturation, shifter et freeze ont également de nouveaux réglages ; le semi-modulaire expose davantage de ses fonctions existantes. Voir le [guide complet](docs/MODULES_1_5_0.md).

Les nouveaux contrôles démarrent au neutre pour les anciens projets. Les IDs et indices des paramètres existants restent conservés ; les nouveaux paramètres sont ajoutés à la fin. Les créations et recettes anciennes restent chargeables. Les recettes 1.5 utilisent le schéma 5, que les versions antérieures ne savent pas nécessairement lire.

Pour découvrir le peigne : essayer un Mix proche de 50 %, puis monter progressivement le feedback et jouer sur l’amortissement. À 100 % traité et feedback nul, il reste un retard pur. Le dither produit volontairement du bruit quand on le monte ; il est nul au départ. Les réglages extrêmes restent expérimentaux et peuvent saturer les traitements suivants.

## Optimisation 1.5.1

Le budget initial passe à huit voix pour les nouveaux instruments ; les queues comptent toujours. Les réglages sauvegardés ne sont pas remplacés. Les préparations inutiles des emplacements vides/OFF et des fonctions non utilisées sont évitées, et la fréquence de note n’est plus recalculée pour chaque étage de la même voix. Le filtre et le semi-modulaire ont des chemins de calcul plus rapides, vérifiés numériquement contre les précédents. Aucun réglage du rack n’est retiré. Voir [les mesures et précisions](docs/PERFORMANCES_1_5_1.md).

## Rack 1.6.0

Huit emplacements libres A–H, 40 320 ordres. Les nouveaux modules FM et Wavetable deviennent sources si aucune source n’est routée en amont, et traitements sinon. Le menu d’entrée distingue explicitement « Aucune : source dans le rack », WAV et onde simple. Une entrée silencieuse ne change jamais de rôle. La wavetable native contient quatre formes interpolées ; l’import de tables externes n’est pas encore disponible. Voir [le guide 1.6.0](docs/MODULES_1_6_0.md).

## Effets Surge 1.7.0

Quatre nouveaux choix : Surge Waveshaper, Surge Treemonster, Surge Rotary et Surge Combulator adapté. Chaque module conserve huit commandes, Mix et Sortie en positions 7/8. Les délais de traitement de Treemonster/Rotary (16 échantillons chacun) sont déclarés à l’hôte. Les sources 1.6 et les projets antérieurs restent compatibles. Voir [le guide](docs/MODULES_1_7_0.md).

La distribution intégrant Surge est sous **AGPLv3 ou ultérieure** ; les versions des sources tierces et leurs licences sont incluses. Voir [les crédits](THIRD_PARTY_NOTICES.md).

## Attribution / Paternité

Contributions originales : **Aniki Shad / ANKS Labs**. La réutilisation est encouragée dans le respect de la licence et des [mentions d'attribution](ATTRIBUTION.md), sans effacer les crédits des tiers.

Original contributions: **Aniki Shad / ANKS Labs**. Reuse is welcome under the applicable licence; see [attribution terms](ATTRIBUTION.md) and preserve third-party credits.


