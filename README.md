<div align="center">

# ANKS LABS / MODULAR

**1.11.1 — deux sources · huit emplacements · 23 modules**

[![TELECHARGER WINDOWS](https://img.shields.io/badge/T%C3%89L%C3%89CHARGER-DERNI%C3%88RE_VERSION_WINDOWS-E33D49?style=for-the-badge&labelColor=111114)](https://github.com/olivershadd-star/MODULAR/releases/latest/download/MODULAR-Windows-x64.zip)

[Dernière version et fichiers](https://github.com/olivershadd-star/MODULAR/releases/latest) · [Mode d’emploi](docs/MODE_EMPLOI.md) · [Sources](https://github.com/olivershadd-star/MODULAR) · [Compilations et tests](https://github.com/olivershadd-star/MODULAR/actions)

</div>

Modular est un instrument gratuit de sound design expérimental. Un WAV ou un
oscillateur traverse une chaîne de modules dont tu choisis les types et l’ordre.
L’idée est de transformer une matière sonore, puis de déplacer les traitements
pour découvrir d’autres résultats : nappes, textures, sons électroniques ou
industriels. Les combinaisons peuvent aussi produire des sons brouillés ou saturés.

## Télécharger et jouer sans installation

1. Cliquer sur **TÉLÉCHARGER** : le lien donne directement le ZIP Windows de la dernière version publiée.
2. Clic droit sur le ZIP → **Extraire tout**.
3. Ouvrir le dossier extrait, puis lancer **`Standalone/Modular.exe`**.
4. Choisir la sortie audio dans les réglages de l’application si nécessaire.
5. Importer un WAV ou sélectionner **Oscillateur à morphing**, puis cliquer **PLAY** dans la ligne de 16 pas.

Aucun installateur, Ableton, connexion Internet ou clavier MIDI n’est nécessaire
pour utiliser l’application autonome. Pour utiliser le VST3 dans un hôte, copier
le dossier `Modular.vst3` dans `C:\Program Files\Common Files\VST3`, puis relancer
l’analyse des plug-ins. Windows x64 ; compilation VST3 et application autonome.

**Le ZIP contient `Mode_emploi.html`**, lisible hors ligne dans un navigateur,
avec un graphique des ressources réellement mesurées pendant cette compilation.
Le dossier `Diagnostics` fournit les CSV et les outils pour mesurer sur son PC.

## Les nouveautés de 1.11.1

- **Deux entrées clairement séparées** : WAV importé ou oscillateur à morphing continu entre sinus, triangle, dent de scie et carré. La source choisie alimente le rack sans prendre un emplacement.
- **La banque d’excitations intégrées est retirée.** Les créations anciennes qui embarquent déjà leur audio restent lisibles.
- **Quatre modules supplémentaires** : LPG / low-pass gate, texture slew, saturation à mémoire et suiveur d’enveloppe assignable.
- **Huit commandes principales de même taille par module**, avec l’ensemble des réglages dans le panneau **« … »**. Le suiveur propose jusqu’à quatre cibles dans le module suivant.
- **Mode d’emploi inclus et classement des ressources mesuré** à une et huit voix, avec réglages normaux et paramètres mobiles.

La ligne simple de **16 pas** reste sous le rack : activation, hauteur par demi-ton
et vélocité du pas sélectionné. Un clic sur le pas le sélectionne ; son petit
carré active/coupe la frappe. La molette de VALUE ou du pas change la hauteur d’un
demi-ton. À zéro, le WAV joue à sa hauteur d’origine. MLG et l’ancienne page de
séquenceur ont été retirés depuis 1.11.0.

## Les 23 types de modules

| Famille | Modules disponibles |
|---|---|
| Corps et synthèse / transformation | Double corps, Granulaire, Semi-modulaire, FM, Wavetable |
| Filtres et mouvement | Filtre / EQ, Chorus, Phaser, Peigne / Comb |
| Traitements et espace | Saturation, Delay, Décalage de fréquence, Freeze spectral, Ring mod, Bitcrusher |
| Adaptations Surge | Waveshaper, Treemonster, Rotary, Combulator |
| Nouveaux traitements légers | **LPG, Texture slew, Saturation à mémoire, Suiveur assignable** |

Chaque emplacement accepte tous les types et peut rester vide. Un type peut être
utilisé plusieurs fois. Les modules FM et Wavetable gardent leur fonctionnement
générateur lorsqu’aucune entrée amont n’est connectée et traitement lorsqu’un
signal leur arrive. Le rôle apparaît dans leur panneau.

Le LPG associe volume et brillance pour des attaques organiques. Le slew travaille
les contours de l’onde. La saturation à mémoire réagit à l’énergie passée du son.
Le suiveur laisse passer l’audio et utilise son enveloppe pour faire évoluer des
réglages du module immédiatement suivant, sans changer leurs valeurs sauvegardées.

## Ressources : choisir sa chaîne

Le coût dépend des modules actifs, des réglages, des voix et de la configuration
audio. La bibliothèque complète ne signifie pas que tous les traitements tournent.
Commencer avec un ou deux moteurs conséquents, puis des traitements plus légers.
Huit voix sont proposées par défaut ; quatre peuvent aider sur un PC limité.

Le graphique dans `Mode_emploi.html` classe les modules par coût mesuré. Il donne
la moyenne, le P99 et le maximum observés à **48 kHz / tampon de 128 échantillons**,
avec la configuration de référence indiquée. Ces pourcentages expriment le temps
utilisé dans un bloc audio. Le compteur **Audio / Pic / Retards** de l’application
permet de vérifier la charge réelle de sa chaîne sur sa propre machine.

Les chiffres de la machine de compilation ne garantissent pas la même marge sur
un ancien ordinateur. Les queues de notes comptent dans la polyphonie. Une limite
atteinte remplace une ancienne voix avec un fondu court. Garder une marge pour
les pics lors du jeu et des changements de paramètres.

## Presets et compatibilité

Sauvegarder une **création complète** conserve le WAV embarqué, la source, les
modules et la ligne de séquence. Les fichiers de **chaîne** ou de **module**
permettent de réutiliser les traitements en conservant la source actuelle.
Les anciens identifiants de paramètres sont préservés pour les mappings de l’hôte.
Les anciennes sources FM/TONE/impact restent lisibles en compatibilité dans leurs
presets ; elles ne sont pas ajoutées aux deux entrées proposées pour les nouvelles
créations. Choisir WAV ou Oscillateur quitte ce mode historique.

La numérotation évolue dans la série **1.11.x** : 1.11.1, 1.11.2, etc.

## Construire et vérifier

Avec Visual Studio C++, CMake et Python 3 disponibles, `Construire_Windows.ps1` télécharge la révision précise de JUCE 8.0.6, construit
les tests et les deux produits, exécute les vérifications et génère les mesures.
Le workflow GitHub publie le ZIP seulement après réussite de cette chaîne.
Les sources correspondant au binaire sont disponibles dans le tag de la version.

## Crédits et licence

Contributions originales : **Aniki Shad / ANKS Labs**. Distribution sous
**GNU AGPL version 3 ou ultérieure**, avec les licences propres aux composants
réutilisés. Voir [LICENSE](LICENSE), [ATTRIBUTION.md](ATTRIBUTION.md) et
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Les nouveaux traitements natifs s’inspirent de principes documentés notamment par
Mutable Instruments, Airwindows et Bogaudio. Leur comportement et leurs paramètres
sont adaptés à Modular ; leurs noms ne désignent pas des reproductions exactes.

**BUILD. BREAK. REWIRE. LISTEN.**
