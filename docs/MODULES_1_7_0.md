# Modular 1.7.0 — quatre traitements issus de Surge

Cette étape ajoute quatre effets au rack de huit emplacements. Les fonctions MPK, les modulations LFO/automation et le séquenceur dédié ne sont pas encore inclus. Les quatre effets restent des traitements d’entrée : ils n’ajoutent pas automatiquement une source autonome.

| Module | Potards 1 à 6 | 7 | 8 |
|---|---|---|---|
| Surge Waveshaper | Forme, Drive fin, Biais, Asymétrie, Coupe-bas, Coupe-haut | Mix | Sortie |
| Surge Treemonster | Seuil, Vitesse suivi, Accord, Sinus/Ring, Coupe-bas détection, Coupe-haut détection | Mix | Sortie |
| Surge Rotary | Rotation, Rapport rotor, Doppler, Tremolo, Drive fin, Largeur | Mix | Sortie |
| Surge Combulator adapté | Fondamentale, Accord 2, Accord 3, Résonance, Bruit suivi, Stéréo | Mix | Sortie |

## Caractères sonores

**Waveshaper** : huit algorithmes SST — saturation douce, écrêtage dur, asymétrique, sinus, repliement doux, redressement, fuzz doux et harmonique 3. Les filtres encadrent la transformation ; biais et asymétrie affinent le caractère. Le drive part de 0 dB avec une courbe étalée sur les faibles valeurs. Le changement de modèle est fondu sur 3 ms. Les traitements non linéaires peuvent ajouter de l’aliasing, notamment dans l’aigu et à forte intensité : aucun suréchantillonnage supplémentaire du Waveshaper n’est activé dans cette version.

**Treemonster** : l’algorithme de Surge suit approximativement la hauteur de l’entrée et pilote une porteuse sinusoïdale, mélangée à la modulation en anneau. Un seuil bas facilite la détection ; les signaux granulaires ou bruités peuvent donner une hauteur instable, ce qui fait aussi partie du caractère expérimental. Sinus/Ring dose deux résultats tous deux pilotés par l’entrée, sans ajouter une source indépendante. Les filtres servent à la détection.

**Rotary** : l’algorithme SST combine séparation des bandes, délai Doppler, tremolo et coloration. Il peut produire une sortie stéréo à partir d’une entrée mono. La largeur est linéaire de 0 à 2 ; le modèle de drive interne reste doux. La table d’interpolation est partagée hors audio et les mémoires utiles ont été limitées, sans réduire la polyphonie.

**Combulator adapté** : trois peignes accordés en parallèle, résonance positive ou négative, bruit dosé par le suiveur d’entrée et répartition stéréo. La fondamentale est en Hz et les deux accords en demi-tons. C’est une adaptation réduite du routage de Surge, PAS une reproduction exacte de son peigne SIMD suréchantillonné : les lectures sont ici linéaires. Les mémoires sont préallouées et invalidées sans grand effacement à chaque note ; les gains stéréo sont calculés hors de la boucle échantillon. Les délais extrêmes sont bornés à la capacité des historiques. Le moteur Peigne/Comb précédent reste disponible séparément.

## Charge, latence et bypass

Le coût varie avec le type, les réglages, la polyphonie et les autres traitements de la chaîne. Huit voix restent la valeur initiale ; huit emplacements ne garantissent pas huit effets lourds simultanés sur toute machine. `Diagnostics/bench_modules.exe` couvre maintenant les types 1–19 ; les types 16/17/18/19 correspondent à ces quatre ajouts. `bench_audio.exe` ajoute les scénarios `surge_four` et `surge_eight_mixed`. Les temps de processus et les temps muraux doivent être distingués ; les pics du système de test ne prédisent pas ceux du PC utilisateur.

Treemonster et Rotary fonctionnent en blocs internes de 16 échantillons. Chaque instance ajoute 16 échantillons au trajet après sa source. Cette latence est déclarée à l’hôte, y compris pour le bypass du module, qui conserve le même retard. Mix = 0 restitue le signal original aligné. Le passage OFF suspend le traitement après fondu ; le retour ON repart d’un état propre avec fondu. Changer un type ou la source peut modifier la latence déclarée ; le comportement de compensation dynamique doit aussi être testé dans Ableton sur le PC réel.

## Compatibilité et distribution

Les plages et indices des paramètres de 1.6.1 sont conservés. Un nouveau paramètre `mN_surge_kind` et les commandes `mN_sg_*` sont ajoutés après les précédents. Les anciens ordres, FM, wavetable et huit emplacements sont conservés. Les recettes passent au schéma 7 ; les schémas 1–6 restent lisibles, avec des valeurs neutres pour les nouveaux champs.

L’intégration de Surge est distribuée sous GPLv3 ou ultérieure, avec les sources correspondantes disponibles dans les tags du dépôt. Voir LICENSE, THIRD_PARTY_NOTICES.md et third_party/surge/README.md pour les révisions exactes, licences et modifications. Le projet n’est pas affilié à Surge Synth Team.

## Vérifications

Le banc teste les quatre modules à 44,1/48/96 kHz, l’entrée stéréo, le redémarrage des notes, Mix/bypass alignés, les paramètres extrêmes, les changements de type sur huit modules et l’absence d’allocation audio. Treemonster et Rotary sont comparés à un rendu indépendant des blocs SST. Les tests JUCE couvrent les huit commandes, la disposition, les sauvegardes, la lecture des recettes 1.6 et la déclaration de latence.
