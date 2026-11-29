# Modular 1.5.1 — huit voix et préparation allégée

## Budget de voix

Un nouvel instrument démarre à huit voix, réglables de 1 à 16. Ce plafond comprend les notes et leurs queues : neuf événements rapprochés peuvent remplacer une ancienne voix, sans faire tourner neuf chaînes simultanées lorsque la limite vaut huit. Les fondus de remplacement existants restent en place.

La valeur explicitement enregistrée dans un projet est conservée (4, 8, 16, etc.). Un ancien état sans paramètre Polyphonie retrouve 16, sa capacité historique. Les recettes de modules/chaînes continuent de conserver le budget courant. Le moteur de test indépendant garde son défaut historique ; le changement à huit concerne l’application et le plugin, via leur paramètre existant.

## Préparation et calculs

Les emplacements vides et ceux déjà suspendus ne préparent plus des coefficients inutilisés. Les initialisations de mouvement, couleur, drive, chorus, phaser, résolution du bitcrusher et freeze sont limitées aux types concernés. Les cas neutres de gain et certains coefficients sont préparés une seule fois. Les coefficients EQ sont examinés seulement dans le mode EQ. La fréquence d’une note est réutilisée pour les étages de sa voix au déclenchement, au changement de bloc et au pitch bend.

Les fonctions actives gardent leurs transitions et leurs mémoires. Le passage OFF termine son fondu, puis une réactivation repart avec un état propre, comme dans la 1.5.0. Les nouveaux réglages des treize modules et les huit cellules restent présents ; pas de retrait d’effet ni de réduction des plages sonores.

Le filtre utilise une table partagée avec interpolation cubique pour la tangente de ses coefficients. La table de 4096 intervalles couvre la plage existante jusqu’à 0,45 fois la fréquence d’échantillonnage. Elle est construite pendant la préparation audio, avant le rendu, puis réutilisée sans allocation. Le semi-modulaire conserve sa tangente classique : la variante avec table n’avait pas démontré un gain suffisant dans ce module.

Pour les petites entrées du semi-modulaire, la saturation utilise une approximation rationnelle très précise de la même courbe. Au-delà de ±1 à l’entrée du saturateur, la fonction précédente est conservée. L’exponentielle de modulation n’est plus évaluée lorsque la modulation de fréquence vaut exactement zéro. Le drive et les possibilités de modulation restent disponibles.

## Vérifications

Un million de points sur chaque courbe : erreur maximale mesurée 9,23e-12 pour la tangente et 1,65e-12 pour la saturation entre -1 et +1. La table reste monotone et bornée. Comparaison de sortie du semi-modulaire avec l’ancienne implémentation : 54 combinaisons de fréquence d’échantillonnage, drive, résonance et passe-bas/passe-haut, avec balayages ; erreur maximale 9,38e-12 dans cet essai. Ces approximations ne constituent pas une identité bit à bit.

Les suites existantes passent : moteur, effets, FM, ordres, stéréo, bypass, queues, limites de voix, référence des treize modules et absence d’allocation dans le rendu. Le nouvel essai mathématique passe également ASan/UBSan. Les tests JUCE vérifient le défaut huit, la conservation explicite de seize et le défaut historique seize lorsqu’un ancien état ne possède pas ce paramètre.

## Mesures locales

Comparaison à la 1.5.0, neuf instances stéréo d’un module isolé, 48 kHz, blocs de 128, trois répétitions, versions alternées à chaque bloc. Temps CPU du processus ; médiane des trois moyennes. Les [relevés](MESURES_MODULES_1_5_1.csv) et la cible optionnelle `bench_modules_compare` sont fournis.

| Cas | Avant µs/bloc | Après µs/bloc |
|---|---:|---:|
| Filtre sans modulation | 87,08 | 62,57 |
| Semi-modulaire | 162,09 | 152,70 |
| EQ, code de rendu inchangé | 36,31 | 40,34 |

Autre essai : neuf événements de notes, budget huit, FM et chaîne shifter/double corps/granulaire/semi-modulaire/chorus/freeze. Cent salves par répétition ; panic, note-on et beginBlock sont mesurés, la préparation initiale du moteur est exclue et aucun rendu audio n’entre dans cette mesure. Médiane des trois moyennes : 81,60 à 64,37 µs par salve. Les [relevés](MESURES_NOTES_1_5_1.csv) et `bench_note_setup_compare` sont fournis ; cette cible accepte le nombre de salves et en utilise 10000 par défaut pour mieux moyenner les compteurs Windows.

Ces valeurs proviennent de la machine de test, pas du PC cible ni du compteur de Live. La VM varie ; certains cas ne gagnent pas et le petit cas EQ illustre cette variation. Pas de promesse d’une économie uniforme ni de disparition des pointes système. Le gain du plafond à huit dépend du nombre de voix auparavant actives : il n’est pas inclus dans la comparaison de salves, où les deux versions sont déjà limitées à huit.

Pour comparer dans Live : même source, chaîne, notes, fréquence, buffer et limite de voix. Si un ancien projet restaure seize voix, sélectionner huit et sauvegarder le projet pour conserver ce choix.
