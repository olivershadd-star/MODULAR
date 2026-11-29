# Analyse des modules — base Modular 1.4.4

Analyse du code de la 1.4.3, poursuivie lors de l’épuration 1.4.4. Les propositions ci-dessous ne sont pas implémentées. Le retrait du séquenceur/clavier, lui, fait partie de la 1.4.4.

## Principe

Huit emplacements de commandes identiques au maximum par module, sans agrandir les cadres ou varier la taille des potards. L’interface réserve déjà leur largeur mais ne construit actuellement que sept potards par module : la huitième commande devra réellement être ajoutée. Les boutons ON, modes, capture et choix de corps restent dans l’en-tête.

Réserver Mix et Sortie à des positions constantes laisse six commandes de caractère. Éviter de remplir huit places avec des doublons. Un accord fin modifie la même fréquence qu’un accord grossier : pas besoin d’un second processeur. Un mélange parallèle avec le signal déjà disponible est peu coûteux ; dupliquer une chaîne de six modules ne l’est pas. Pour le shifter et le freeze, conserver la compensation de retard du signal sec.

Les coûts indiqués sont des estimations de conception à mesurer, pas des gains démontrés sur le PC cible. Chaque traitement audio ajouté peut être multiplié par six emplacements, les voix actives (queues incluses) et deux canaux. Plus de commandes ne signifie pas nécessairement plus de calculs audio ; leur implantation détermine ce coût.

## Les treize modules

| Module ; commandes visibles actuelles | Proposition de commandes principales | Intérêt et coût supplémentaire probable |
|---|---|---|
| Double corps ; 7 | Résonance, brillance, position, accord, niveau du corps, balance, Mix, Sortie | Ajouter la sortie commune ; proposer une compensation de niveau optionnelle. Garder les modes pair/impair et le choix du corps. Coût faible, mais compensation à vérifier selon la fréquence et la matière. |
| Filtre / EQ ; 5 par mode | Filtre : fréquence, Q, vitesse LFO, profondeur, morphologie LP/BP/HP, suivi d’enveloppe, Mix, Sortie | Les sorties LP/BP/HP du même filtre sont déjà disponibles. Leur mélange coûte peu. Le suiveur ajoute un état léger. Pour l’EQ : quatre gains, déplacement global des fréquences, largeur globale, Mix, Sortie ; les réglages indépendants restent dans les détails. |
| Saturation ; 4 | Drive, biais, asymétrie, coupe-bas avant saturation, tonalité, Mix, Sortie ; huitième place facultative | Biais/asymétrie changent les harmoniques ; une correction du continu est nécessaire. Préfiltrage pour éviter que les basses écrasent tout. Coût faible à modéré ; éviter une deuxième distorsion ou un suréchantillonnage permanent. |
| Granulaire ; 6 | Taille, densité, recul, dispersion, hauteur, douceur d’enveloppe, Mix, Sortie | Modifier la fenêtre au démarrage d’un grain plutôt que multiplier les grains. Coût faible si réutilisation du calcul existant. Garder la limite de seize grains et la normalisation. Pas de couches transposées supplémentaires. |
| Delay ; 5 | Temps, feedback, couleur, coupe-bas de boucle, saturation de boucle, écart temporel L/R, Mix, Sortie | Réutiliser les deux mémoires et la saturation déjà présentes. Un filtre simple dans le feedback coûte un peu. Un décalage L/R ne doit pas être annoncé comme un vrai ping-pong entre canaux. |
| Chorus ; 4 | Vitesse, profondeur, délai moyen, largeur stéréo, répartition des trois voix, feedback, Mix, Sortie | Réutiliser les trois lectures existantes, sans ajouter de voix. Largeur et poids coûtent peu ; le feedback ajoute du calcul et doit rester maîtrisé. |
| Décalage de fréquence ; 3 | Décalage, réglage fin, vitesse de modulation, profondeur, couleur, feedback, Mix, Sortie | Un seul moteur Hilbert. Accord fin et modulation partagent sa fréquence. Filtrage/feedback : coût faible à modéré, stabilité à vérifier. Pas de deuxième shifter. |
| Freeze spectral ; 2 et bouton Maintenir | Fondu de capture, fondu de relâchement, coupe-bas, coupe-haut, Mix, Sortie | Six commandes utiles suffisent au premier passage. Ajouter des enveloppes et une couleur sans seconde FFT. Les filtres de sortie colorent le résultat, pas le contenu mémorisé. Éviter d’emblée le pitch spectral, plusieurs captures et un flou spectral coûteux. |
| Semi-modulaire ; 7 | Fréquence VCF, résonance, drive, attaque, relâchement, dosage de modulation, Mix, Sortie | Promouvoir des réglages déjà présents dans les détails. Les sources/destinations des patches, vitesse LFO, déclin et sustain restent accessibles. Coût presque nul pour l’exposition ; lisser la modulation sans recalculer inutilement. Ne pas ajouter automatiquement un oscillateur à l’entrée. |
| Ring mod ; 3 | Porteuse, accord fin, forme, décalage d’amplitude, vitesse LFO, profondeur LFO, Mix, Sortie | Du tremolo à la modulation métallique et à l’AM. Réutiliser un oscillateur avec des formes simples ; contrôler l’aliasing des formes dures. Coût faible, modulation à mesurer. |
| Bitcrusher ; 4 | Bits, réduction, instabilité d’horloge, dither, drive d’entrée, tonalité, Mix, Sortie | Hasard principalement lors de la prise d’échantillon ; tonalité simple en sortie. Le dither est un bruit volontaire, réglable et nul par défaut. Le filtre ne remplace pas un véritable antialiasing. Coût faible à modéré. |
| Phaser ; 5 | Centre, vitesse, profondeur, feedback, étalement des étages, déphasage L/R, Mix, Sortie | Conserver six étages, rendre leurs fréquences moins uniformes. Réutiliser le LFO. L’étalement requiert plusieurs coefficients : coût de réglage modéré, à ne pas recalculer intégralement à chaque échantillon. |
| Peigne / Comb ; 4 | Accord, accord fin, feedback signé, amortissement, vitesse de mouvement, profondeur de mouvement, Mix, Sortie | Une seule ligne à retard par canal ; une couleur dans la boucle et une modulation bornée. Suivi de note MIDI optionnel en mode. Un feedback négatif existe déjà : le rendre lisible, pas le présenter comme une invention. Coût faible à modéré. |

## Pourquoi le peigne peut décevoir

Sa fréquence partagée avec d’autres effets s’affiche de 0,1 à 4000 Hz, mais le traitement la borne à 20–4000 Hz. Avec la courbe actuelle, environ le premier cinquième de la course n’ajuste donc pas le retard. Il faut une plage adaptée au peigne, en préservant correctement l’automation des anciens projets.

Le résultat traité est uniquement la sortie retardée. À Mix 100 % et feedback nul, c’est un retard pur : sur un son stable, changer l’accord ne produit pas le peigne attendu. Les creux proviennent du mélange sec/retardé ; le feedback ajoute les résonances. Les courbes de mélange et le gain doivent rendre cette différence compréhensible. Plus de feedback ne doit pas être l’unique façon d’obtenir un caractère audible.

Priorité : supprimer la course morte, expliciter la plage musicale et le feedback signé, ajouter amortissement et réglage fin, puis le mouvement. Comparer sur impulsion, bruit, cymbale et son tonal. Le changement d’accord en direct peut produire un glissement de hauteur : un lissage ne le rend pas neutre.

## Courbes, niveau et parallèle

- Fréquences : courbe musicale, zone fine sur les basses, saisie numérique et réglage fin centré quand utile.
- Feedback : zéro repérable au centre pour le signé ; mouvement progressif près de la limite. Conserver une marge de stabilité.
- Distorsion : davantage de course pour les petites doses, accès volontaire aux extrêmes, sortie pour comparer à niveau similaire. Distinguer surcharge CPU et saturation sonore.
- Granulaire : ne pas remplacer la finesse par une limite drastique de taille ou de hauteur. La densité, la taille et le nombre de grains réellement actifs doivent être mesurés ensemble.
- Parallèle : réutiliser le sec et le traité existants. Le Mix linéaire est parfois essentiel aux annulations du peigne/phaser. Une loi à puissance constante peut augmenter le niveau des signaux corrélés : pas de remplacement global aveugle.
- Compatibilité : conserver IDs/indices et valeurs des presets ; tout changement de normalisation hôte demande une migration ou un paramètre distinct. Une courbe de potard interne ne modifie pas automatiquement la courbe du macro-potard Ableton.

## Réduction de calcul à examiner avant les nouveaux effets

1. En mode EQ, le moteur calcule encore le LFO et le filtre SVF dont la sortie est ensuite jetée avant les quatre EQ. Sortir directement par la branche EQ.
2. Les deux corps résonants sont calculés même lorsqu’un corps est désactivé. Éviter ce rendu après son fondu, en définissant une reprise sans anciennes mémoires indésirables.
3. Les coefficients du filtre et du semi-modulaire contiennent encore des opérations coûteuses par échantillon. Distinguer réglage fixe, modulation lente et modulation rapide. Tout calcul moins fréquent/interpolé doit être testé pour le son et la stabilité aux fortes résonances.
4. Le chorus évalue trois sinus par échantillon et canal. Étudier une rotation commune et des déphasages précalculés, sans rajouter de voix.
5. La distorsion wavefold utilise asin(sin()). Une forme triangulaire équivalente peut éviter ces appels ; vérifier les extrémités et les grandes entrées.
6. La boucle granulaire parcourt les seize emplacements même s’ils sont peu actifs. Étudier une liste compacte sans allocation ; vérifier l’ordre de sommation, la stéréo et les raccords.
7. Le shifter et le freeze restent les budgets les plus sensibles dans le petit banc local. Les renforcer d’abord par des réglages agissant sur le même moteur. La capture freeze coûte ponctuellement plus que son fonctionnement libre.
8. Les lissages génériques tournent aussi pour des champs non utilisés par certains types. Spécialiser sans perdre les transitions ON/OFF et changements de type.

Ces points sont des constats de code ou pistes à valider, pas des optimisations toutes déjà réalisées.

## Base sans séquenceur

La 1.4.4 supprime le générateur de pas, le tick par échantillon, le panneau de séquence et le clavier logiciel. Le MIDI d’Ableton ou du contrôleur continue d’arriver avec ses offsets d’échantillons. Le tempo/transport reste lu pour les effets synchronisés. Les anciens paramètres de séquence restent des emplacements de compatibilité inertes ; ils ne déclenchent plus de notes, même dans un ancien preset qui les active.

Le compteur des voix et le menu Polyphonie restent visibles. La mise à jour des mesures ne demande plus un redessin complet à 15 Hz. Le retrait de l’interface ne doit pas être confondu avec une forte diminution garantie du coût des six modules.

## Validation proposée pour l’enrichissement

Pour chaque module, comparer à niveau de sortie équivalent : réglages fixes, balayages lents et gestes rapides ; une, quatre et neuf notes ; entrée sinus, bruit, impulsion et cymbale. Mesurer temps moyen et p99, nombre de voix et crêtes sonores ; distinguer CPU, temps écoulé et clipping. Tester ensuite les chaînes et changements d’ordre à buffer identique dans Ableton. La demi-seconde du banc existant ne suffit pas à certifier les longues queues de delay ou de freeze : prolonger les essais pour ces cas.

Ordre conseillé : base épurée ; calculs inutiles et gestion des niveaux ; peigne, ring et crusher ; coloration du delay/chorus/phaser ; consolidation des trois modules de synthèse et du freeze. Pas de pourcentage d’économie promis avant mesure.
