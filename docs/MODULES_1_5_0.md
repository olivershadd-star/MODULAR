# Modular 1.5.0 — enrichissement et optimisation

## Interface et chaîne

Six modules, huit cellules de potards de 70×88 dans chaque cadre de 588×160. Mix et Sortie dB occupent toujours les cellules 7 et 8. Les cellules libres restent vides : sept commandes visibles pour la saturation, six pour le freeze, huit pour les autres modes. Les commutateurs ON, modes, Maintenir et corps restent dans l’en-tête. L’interface entière se met à l’échelle ensemble ; aucun agrandissement individuel des contrôles.

Une source unique traverse toujours la chaîne dans l’ordre choisi. Les modulations et feedbacks restent internes au module. Le séquenceur et le clavier à l’écran ne reviennent pas ; notes et contrôleurs viennent du MIDI externe. Les contrôles masqués ne mettent plus leur valeur à jour périodiquement.

## Commandes principales livrées

Les deux dernières commandes sont toujours Mix et Sortie ; les colonnes suivantes décrivent les six places de caractère.

| Module | Commandes de caractère |
|---|---|
| Double corps | Résonance, brillance, position, accord, niveau du corps sélectionné, balance 1/2. La nouvelle sortie commune permet de régler le niveau envoyé au module suivant. |
| Filtre | Fréquence, Q, vitesse LFO, profondeur, morphologie entre réponses, suivi de l’enveloppe d’entrée. Le choix de réponse de base reste dans l’en-tête. |
| EQ | Quatre gains, déplacement global des fréquences en demi-tons, largeur globale. Les fréquences et Q indépendants restent dans les détails. |
| Saturation | Drive, biais, asymétrie, coupe-bas avant saturation, tonalité ; une cellule libre. Les trois modes restent disponibles. Une correction du continu à 10 Hz agit quand biais/asymétrie sont utilisés. |
| Granulaire | Taille, densité, recul, dispersion, hauteur, douceur de l’enveloppe. La douceur agit sur la forme de fenêtre et l’attaque des nouveaux grains. Toujours seize grains au maximum, aucun ajout de couches. |
| Delay | Temps, feedback, couleur, coupe-bas de boucle, dosage de saturation de boucle, écart temporel stéréo. Les délais de chaque canal restent bornés à deux secondes ; près de cette limite, l’écart n’est plus symétrique. Ce n’est pas un ping-pong entre canaux. |
| Chorus | Vitesse, profondeur, délai moyen, largeur stéréo, répartition des trois voix, feedback. Toujours trois lectures par canal. La profondeur est limitée si nécessaire pour que le retard reste positif. |
| Shifter | Décalage, accord fin, vitesse de mouvement, profondeur, couleur, feedback. Un seul moteur de décalage. Le signal sec reste pris sur l’entrée extérieure retardée, même avec feedback. |
| Freeze | Fondu de capture, fondu de relâchement, coupe-bas, coupe-haut ; deux cellules libres. Maintenir reste un bouton. La couleur filtre la sortie traitée, pas le spectre mémorisé. Pas de FFT supplémentaire ni de pitch spectral. |
| Semi-modulaire | VCF, résonance, drive, attaque, relâchement, dosage du patch 1. Le LFO, déclin, sustain et deuxième patch restent dans les détails. Ces fonctions existaient dans le moteur ; pas de deuxième source ajoutée. |
| Ring mod | Porteuse, accord fin, forme sinus/triangle/carré, passage Ring/AM, vitesse de mouvement, profondeur. Les formes et le dosage sont lissés ; les formes dures peuvent générer de l’aliasing. |
| Bitcrusher | Bits, réduction d’échantillonnage, instabilité d’horloge, dither, entrée dB, couleur. Le dither est un bruit volontaire, nul par défaut. La couleur est un filtre simple, pas un véritable antialiasing. |
| Phaser | Centre, vitesse, profondeur, feedback, étalement des six étages, déphasage stéréo. Aucun ajout d’étages. |
| Peigne | Accord, accord fin, feedback signé, amortissement, vitesse de mouvement, profondeur. Toujours une ligne de retard par canal. |

## Peigne et courbes

Le potard interne d’accord du peigne couvre réellement 20–4000 Hz, avec la même courbe musicale sur toute sa course. L’ancien paramètre hôte garde sa plage et sa normalisation pour préserver l’automation : un macro-potard Ableton déjà configuré sur l’ancienne plage peut encore nécessiter de borner sa plage utile à 20–4000 Hz. L’accord fin est un nouveau paramètre indépendant.

Le feedback négatif existait déjà ; il reste disponible. L’amortissement agit dans sa boucle. Le mouvement module légèrement le temps de retard puis le lisse ; les glissements de hauteur font partie de l’effet. Pour commencer : Mix autour de 50 %, feedback modéré, puis couleur et mouvement. À Mix 100 % et feedback nul, un peigne alimenté uniquement par son retard donne un retard pur.

Les nouvelles couleurs à 18000 Hz et coupe-bas à 20 Hz sont neutres. À leur activation, filtres et dosage se raccordent progressivement. La tonalité de saturation/delay est également lissée. Les feedbacks élevés ou les cascades de résonances peuvent toujours créer des niveaux excessifs et de longues queues : la sortie de chaque module est disponible pour les maîtriser. Pas de compression automatique qui modifierait silencieusement tous les presets.

## Calculs

- Le mode EQ ne calcule plus un filtre SVF et sa modulation pour jeter ensuite leur sortie. Un fondu court accompagne les changements de mode ; sortir de l’EQ ne réutilise pas un ancien état résonant figé.
- Un corps résonant OFF cesse de calculer une fois son fondu terminé. Il repart d’un état propre lorsqu’il est réactivé.
- Le chorus remplace trois évaluations sinus par échantillon par une rotation et des déphasages précalculés. Les trois lectures sont conservées.
- Le wavefold utilise une fonction triangulaire équivalente au calcul asin(sin()).
- Le granulaire parcourt seulement ses grains actifs, sans allocation et sans augmenter leur nombre.
- Les lissages génériques inutilisés ne tournent plus dans chaque type de module. Le retard nominal du peigne est préparé au changement de réglage.
- Ring, crusher, saturation et nouveaux filtres utilisent des chemins rapides au neutre. Les filtres, feedbacks et mouvements supplémentaires coûtent davantage lorsqu’ils sont activés. L’étalement du phaser recalcule ses coefficients à fréquence réduite, sans multiplier les étages.

## Compatibilité et vérifications

29 nouveaux paramètres par emplacement, ajoutés après tous les anciens paramètres, y compris Polyphonie. Aucun ancien ID/indice ou courbe de normalisation hôte n’est remplacé. Les recettes utilisent le schéma 5 ; les schémas 1–4 sont complétés avec les valeurs neutres, y compris E/F. Le chargement d’une ancienne recette ne récupère pas les nouveaux réglages laissés par la précédente. Les états complets conservent également les nouveaux réglages.

Comparaison à réglages neutres avec le rack 1.4.4 : treize modules, à 44,1/48/96 kHz, sinus composé et paramètres existants en mouvement ; erreur maximale observée 8,1e-14 sur ces essais. Ce n’est pas une garantie d’identité pour tous les gestes : reprise d’un corps OFF et changement de mode EQ ont volontairement un nouveau raccord.

Les tests couvrent l’effet réel des nouvelles commandes, la vitesse des mouvements, 39 combinaisons module/fréquence avec réglages extrêmes, le silence au neutre, le signal sec du shifter pendant les changements de feedback, un delay stéréo long, la libération d’une capture et le changement EQ/filtre. Les suites existantes vérifient ordre, stéréo, bypass, voix, queues et absence d’allocation. Les tests JUCE vérifient les deux groupes de types, les huit cellules, Mix/Sortie, la course du peigne et les anciennes recettes. Sanitizers ASan/UBSan sur le nouvel essai DSP.

## Mesures locales et limites

Banc comparatif séparé : neuf instances stéréo indépendantes d’un même module, 48 kHz, blocs 128, une seconde de rendu par essai, trois répétitions, versions alternées à chaque bloc. Temps CPU du processus, médiane des trois moyennes. Ce ne sont ni neuf notes FM avec six traitements en chaîne, ni le PC de l’utilisateur, ni le pourcentage CPU de Live.

| Cas, contrôles neutres | Avant µs/bloc | Après µs/bloc |
|---|---:|---:|
| Chorus | 373,0 | 156,4 |
| Filtre sans modulation | 184,5 | 105,9 |
| EQ quatre bandes | 222,3 | 61,5 |
| Double corps avec un corps OFF | 135,8 | 100,7 |
| Wavefold | 68,3 | 54,6 |
| Saturation douce | 80,3 | 82,5 |
| Shifter | 187,5 | 197,1 |

La VM est variable ; les valeurs absolues changent d’un passage à l’autre. Certains petits traitements prennent un peu plus de temps malgré les chemins rapides. Ces résultats n’annoncent ni une économie uniforme de tous les modules ni la disparition des pointes système. Activer toutes les nouvelles fonctions augmente le travail. Comparer dans Ableton avec le même projet, source, buffer, fréquence et budget de voix.

Les doublages de chaîne, la réverbération complexe, le pitch spectral, le suivi automatique de note du peigne, la compensation automatique du gain résonant et l’optimisation des coefficients du semi-modulaire restent hors de cette livraison.

Les [relevés bruts](MESURES_MODULES_1_5_0.csv) et le banc optionnel `bench_modules_compare` sont fournis. Pour le reconstruire, configurer `ANKS_REFERENCE_SOURCE` vers un checkout 1.4.4, puis compiler cette cible. Sous Windows, les petites durées CPU de processus peuvent être quantifiées par le système. Les cas 14/15/16 du CSV sont EQ, un corps OFF et wavefold.
