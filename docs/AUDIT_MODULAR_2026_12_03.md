# Modular — audit sonore, technique et comparatif du 3 décembre 2026

**Conclusion : le granulaire a surtout besoin d’un meilleur modèle de lecture, de spatialisation et de commandes indépendantes. Augmenter simplement la densité ou le nombre de grains ne résoudrait pas ses limites.** Plusieurs autres modules peuvent également devenir plus expressifs en exploitant mieux leurs traitements existants.

Périmètre : version livrée **1.7.0**, révision [`977f95c`](https://github.com/olivershadd-star/MODULAR/tree/977f95cee8a35ecb1385bad06e997913f80d027e). Les 93 fichiers source examinés correspondent à cette révision ; seul un cache Python local est exclu. Cet audit ajoute documentation et diagnostics, sans modification du programme, de ses paramètres ou de ses sauvegardes. Les propositions ne sont pas encore des fonctionnalités livrées.

## 1. Ce qui limite actuellement le granulaire

Trois observations sont particulièrement importantes :

1. **Les attaques peuvent prendre une texture de microboucle.** Le premier grain demandé pour 80 ms démarre après seulement 5 ms de capture. À 48 kHz, son fragment disponible dure 4,979 ms, et la période de boucle avec couture 3,734 ms : environ 21 périodes pendant ce grain. C’est une conséquence numérique vérifiée ; l’effet musical gênant ou intéressant doit être jugé à l’écoute. Chaque nouvelle note recommence sa capture.
2. **Dispersion n’est pas spatialisation.** Ce réglage change le recul temporel. Les deux canaux utilisent le même ordonnanceur et la même graine aléatoire : une entrée mono reste exactement identique à gauche et à droite, même à dispersion maximale. Une entrée déjà stéréo est en revanche conservée par les deux chemins ; ce n’est pas un mélange mono interne du granulaire.
3. **Plus de densité ne produit pas toujours plus de variété.** À hauteur neutre et dispersion nulle, hors coutures et démarrage, les grains lisent presque tous `présent − recul − durée`. La moyenne normalisée reconstitue alors surtout un son retardé. Sur un sinus de contrôle, les densités 20 à 64 donnent pratiquement le même RMS. Ce n’est pas une erreur arithmétique, mais ce n’est pas un nuage de lectures réellement indépendantes.

La taille modifie donc aussi le recul effectif. La dispersion maximale peut déplacer la lecture de ±250 ms, quelle que soit la durée des grains ; les positions impossibles sont rabattues vers la mémoire disponible. Plusieurs changements sonores deviennent ainsi liés entre eux et concentrés dans une petite zone de réglage.

Les courbes de souris ont déjà été affinées en 1.5 : refaire seulement le skew ne suffit pas. En outre, l’échelle de l’hôte reste différente de celle de la souris pour conserver les anciennes automations. Le futur pilotage MPK doit utiliser une correspondance commune explicite, sans réinterpréter silencieusement les anciens enregistrements.

Preuves, formules, tests et limites : [audit granulaire détaillé](audit_2026_12_03/GRANULAIRE.md), [résultats numériques](audit_2026_12_03/granular_diagnostics.csv), [code de diagnostic](audit_2026_12_03/granular_probe.cpp).

## 2. Comparaison avec les systèmes proches

| Référence vérifiée | Ce qui apporte de la richesse | Application pertinente à Modular |
|---|---|---|
| [Mutable Instruments Clouds](https://pichenettes.github.io/mutable-instruments-documentation/modules/clouds/manual/) | Gel de la mémoire, distribution des événements, fenêtre, placement spatial et diffusion. | Distinguer capture, lecture, enveloppe et espace ; le gel de buffer est différent du Freeze spectral. |
| [Clouds Parasites](https://mqtthiqs.github.io/parasites/clouds.html#granular-mode) | Lecture inverse, fenêtres asymétriques et réglage plus accessible des faibles densités. La documentation indique une réduction de polyphonie de grains pour financer certains ajouts. | Enrichir les comportements sous un budget fixé, plutôt que multiplier les grains. Garder les arêtes glitch comme choix explicite. |
| [Argotlunar](https://mourednik.github.io/argotlunar/) | Variations par grain et corrélations entre durée, position, hauteur, panorama et autres dimensions. | Organiser le hasard : par exemple grains longs plus larges, grains courts centrés, écarts de hauteur maîtrisés. Référence de conception, aucune reprise de son code ici. |
| [Surge Nimbus](https://surge-synthesizer.github.io/manual-xt/#nimbus) | Reprise de Clouds avec plusieurs modes et commandes contextuelles. | Un même module peut proposer plusieurs comportements cohérents ; toutes les fonctions ne doivent pas tourner en parallèle. Nimbus n’est pas une troisième preuve indépendante de légèreté. |
| [Surge FX pour VCV](https://surge-synth-team.org/surge-xt/manual-rack/effects/#polyphony) | Choix entre sommer les entrées avant un seul effet ou traiter chaque canal séparément. Le mode poly coûte davantage. | Rendre explicite la frontière entre traitement par note et effet partagé ; ne pas déplacer automatiquement les modules. |
| [VCV Rack](https://vcvrack.com/manual/Polyphony) | Polyphonie explicite, sommation et traitement SIMD de plusieurs canaux. | Grouper les calculs compatibles et partager les contrôles, tout en conservant les états audio des voix. Aucun facteur de gain universel garanti. |
| [Bitwig Grid](https://www.bitwig.com/userguide/latest/on_grid_signals/) | Signaux stéréo, contrôles de phase et modes de voix explicites ; architecture décrite séparément pour [FX Grid et Poly Grid](https://www.bitwig.com/userguide/latest/the_grid_devices/). | Clarifier source, modulation et voix ; proposer une spatialisation intentionnelle. C’est une comparaison d’architecture, pas une source de code libre. |

**La comparaison de CPU doit rester équitable.** Clouds travaille dans son environnement embarqué à 32 kHz, ou 16 kHz dans certains modes de qualité, avec un budget de grains pour un processeur complet. Cela ne prédit pas son coût à 48/96 kHz multiplié par huit notes. [Sources du processeur Clouds](https://github.com/pichenettes/eurorack/blob/master/clouds/dsp/granular_processor.cc), [fréquence interne](https://github.com/pichenettes/eurorack/blob/master/clouds/dsp/granular_processor.h). De même, un effet partagé après sommation n’est pas équivalent à huit effets indépendants avant sommation.

## 3. Granulaire V2 recommandé

Conserver le comportement actuel comme **Classique** pour relire les anciens projets. La nouvelle version doit devenir plus expressive sans changer le nombre de cases ni les dimensions de l’interface.

| Potard | Commande proposée |
|---|---|
| 1 | Taille du grain |
| 2 | Densité, avec recouvrement/occupation compréhensibles |
| 3 | Position dans la mémoire |
| 4 | Dispersion temporelle |
| 5 | Hauteur |
| 6 | Largeur / distribution spatiale |
| 7 | Mix |
| 8 | Sortie |

Les boutons/menus proposent **Live / Nuage / Synchronisé**, **Gel de la mémoire** et **Avant / Inverse**. Le contour des fenêtres, la vitesse de balayage, l’aléa de hauteur, la symétrie et les corrélations restent dans le panneau de détails existant. L’ancien réglage Douceur demeure sauvegardé et disponible ; on ne supprime pas sa fonction pour ajouter Largeur.

Le noyau doit évoluer sur cinq points :

- **Lecture causale sans microboucle obligatoire.** Lire le matériau qui continue d’arriver quand c’est possible ; raccourcir et fondre les premiers grains quand nécessaire. Une lecture accélérée exige davantage de recul ou une autre stratégie déclarée. Attendre arbitrairement 80 ms pénaliserait les percussions : ce n’est pas la solution générale.
- **Curseur de lecture indépendant de l’écriture**, pour explorer, ralentir ou immobiliser une région, au lieu de recalculer tous les départs depuis le même retard.
- **Un ordonnanceur de grains stéréo partagé**, avec métadonnées et fenêtres communes, tout en conservant deux flux audio et une image stéréo propre.
- **Variations calculées à la naissance du grain** : direction, pan, hauteur et position. Une graine déterministe par voix permet de reproduire un preset sans cloner exactement le même nuage partout.
- **Budget borné** : commencer avec au maximum 16 grains stéréo par voix et emplacement, sans allocation pendant le rendu. Mettre en cache les rapports de hauteur et inverses de fenêtres ; utiliser des tables de fenêtres préparées hors audio. Le coût exact de la V2 reste à mesurer.

Un petit diffuseur ou une boucle de feedback filtrée peuvent venir ensuite, à la sortie du nuage. Éviter d’ajouter dès le départ un filtre complet et plusieurs LFO à chaque grain : cela financerait la richesse par une multiplication du calcul.

## 4. Réexaminer les 18 autres types

La [matrice détaillée des 18 modules](audit_2026_12_03/MODULES.md) donne pour chacun les limites, les fonctions pertinentes, leur coût probable et les lignes de code. Les directions recommandées sont :

| Famille / modules | Travail utile avant d’ajouter de gros moteurs |
|---|---|
| Double corps | Couplage des deux corps, dispersion/inharmonicité et accord fin. Stabiliser les pertes et recalibrer l’accord ; deux résonateurs supplémentaires ne sont pas nécessaires pour commencer. |
| Filtre/EQ et semi-modulaire | Courbes de résonance plus fines, tracking clavier et accès clair aux mouvements/raccords déjà présents. Améliorer l’usage d’un traitement existant coûte souvent moins que créer un nouvel étage. |
| Saturation et Surge Waveshaper | Courbes de faible dose, compensation de niveau facultative, bande protégée et routage série/parallèle. Le natif a une sixième case propre libre. Deux branches additionnent tout de même leurs coûts. |
| Delay et Chorus | Synchro/ping-pong et formes de mouvement ; clarifier le zéro de profondeur du chorus, qui garde actuellement 1 ms de modulation même à zéro. Ne pas multiplier les taps par défaut. |
| Ring mod et Bitcrusher | Rapports accordés à la note, horloge de réduction fractionnaire, modes d’arrondi et dégradation fine ; éviter de gaspiller la course sur des changements trop brutaux. |
| Phaser et Peigne | Distribution des pôles, polarité, accord et pertes. Clarifier que le Phaser humide contient déjà du signal original avant le Mix externe. Le Peigne simple doit garder son identité plus légère. |
| Shifter et Freeze | Corriger d’abord délais/bypass et démarrage. Le Freeze a deux cases propres libres : inclinaison spectrale et flou peuvent exploiter les transformations existantes, sans nouvelle FFT pour chaque fonction. |
| FM | En traitement, Rapport et Feedback donnent exactement le même rendu quand on les change : deux commandes muettes, avec un opérateur interne pourtant encore calculé. Donner six commandes utiles adaptées au rôle et supprimer le calcul mort. |
| Wavetable | Enrichir réellement les banques partagées et le passage entre tables/mips avant d’ajouter de l’unison. Davantage de tables en mémoire ne signifie pas davantage d’oscillateurs calculés. |
| Treemonster / Rotary / Combulator adapté | Suivi mieux contrôlé, rotation lente/rapide avec inertie et pertes/équilibre des trois peignes. Conserver leurs différences, sans transformer tous les effets en variantes du même gros moteur. |

Certains enrichissements sont presque gratuits s’ils ne font qu’exposer un raccord existant ; d’autres ajoutent des opérations ou des états. « Coût faible probable » reste une hypothèse à vérifier, pas une promesse de qualité ni de CPU.

## 5. Les corrections transversales prioritaires

### Niveau sonore et CPU doivent être distingués

Le moteur somme les voix puis écrête durement à ±0,98. Le diagnostic de contrôle, sans effet actif, superpose des sinus identiques de crête 0,25 : quatre voix atteignent 1 avant limite ; huit atteignent 2, puis restent limitées à 0,98. Ce cas volontairement corrélé n’est pas un preset musical, mais prouve qu’une déformation peut survenir sans surcharge de calcul.

Ajouter des repères de marge et des compteurs de saturation par étage, distincts des retards de callback. Comparer les sons à volume égal. Une réduction automatique et cachée du gain ou de la qualité changerait les anciens projets : elle n’est pas recommandée. [Diagnostic](audit_2026_12_03/gain.csv), [code de sortie audité](https://github.com/olivershadd-star/MODULAR/blob/977f95cee8a35ecb1385bad06e997913f80d027e/src/Engine.h#L167).

### Latence, démarrage et bypass

Le plugin déclare les 16 échantillons de chaque Treemonster/Rotary. Il ne compte pas les 63 du shifter ni les 1024 du Freeze établi, soit respectivement 1,31 et 21,33 ms à 48 kHz. Leur passage OFF redevient direct : le délai change donc aussi en bypass. Il faut une politique commune de retard algorithmique, de Mix aligné et de latence déclarée. Ne pas inclure dans la compensation le temps d’écho ou le recul granulaire voulus comme effets musicaux.

À froid, une impulsion exactement au premier échantillon est perdue par le chemin humide du Freeze ; après préchauffage, elle est bien restituée après 1024 échantillons. Ce défaut de démarrage doit être corrigé avant d’enrichir le spectre.

Le traitement FM a un cas différent : son chemin PM filtré est retardé, mais son suiveur d’amplitude et son dry restent immédiats. Lui attribuer sans autre analyse une simple latence fixe de 15–16 échantillons serait incorrect. Voir les [probes de latence](audit_2026_12_03/latency.csv) et l’[annexe FM](audit_2026_12_03/fm_latency_probe.txt).

### La source WAV doit préserver la stéréo

L’import accepte les fichiers stéréo mais les réduit à `(L+R)/2`. Il faut conserver les deux canaux, y compris les cas d’opposition de phase, avant de juger les possibilités spatiales du granulaire. Cette correction demande aussi d’adapter le lecteur et ses états, pas seulement la boîte d’import.

### Réserver la mémoire selon le traitement, sans allouer dans l’audio

La bibliothèque n’exécute pas tous ses effets, mais les états réservés de chaque case contiennent déjà plusieurs moteurs. Sur ce Linux x64, un moteur vide préparé à 48 kHz occupe environ **235 Mio RSS**, dont environ 98,45 Mio d’historiques, avec un objet Engine de 132,4 Mio. Ce n’est pas une mesure Windows ni un coût CPU équivalent. Le réglage huit voix ne réduit pas la réserve prévue pour seize.

Un pool d’états préparés selon les types choisis, construit hors audio et échangé au point de fondu, pourrait réduire cette mémoire. Il ne faut pas remplacer la réserve actuelle par des allocations au déclenchement des notes.

### Conserver le sens de l’ordre des modules

Aujourd’hui chaque voix traverse son propre rack, puis les voix sont sommées. Faire tourner un effet une seule fois après sommation peut économiser beaucoup, mais change les interactions des notes, surtout avec saturation et feedback. Une éventuelle frontière « Par voix / Bus partagé » doit être visible, choisie et sauvegardée. On ne peut pas promettre ce gain comme une optimisation transparente universelle.

## 6. Mesures CPU : où concentrer le travail

![Coût relatif mesuré](audit_2026_12_03/cpu.svg)

Protocole : source 1.7.0, g++ C++20/O2, FTZ/DAZ, 48 kHz, blocs de 128, huit états stéréo indépendants, sinus d’entrée, trois exécutions. Valeurs = médianes des temps de processus moyens, en microsecondes/bloc ; réglages fixes puis balayage des commandes du banc. Les 19 types sont mesurés. FM/wavetable sont ici en **traitement**, Freeze en **maintien**. Les CSV bruts et [médianes](audit_2026_12_03/cpu_medians.csv) sont fournis.

| Cas | Fixe (µs) | Balayage (µs) |
|---|---:|---:|
| Granulaire | 57,49 | 81,47 |
| Semi-modulaire | 132,35 | 134,06 |
| Shifter | 172,84 | 170,34 |
| FM traitement | 296,65 | 312,35 |
| Freeze maintenu | 324,82 | 282,95 |

Le granulaire n’est donc pas le premier gouffre dans ces cas. Le caractère sonore et la charge sont deux problèmes à traiter séparément.

Limites : ce n’est ni le PC i5, ni Ableton, ni une chaîne complète. Les états du microbanc ne reproduisent pas l’étalement des FFT réalisé par Engine ; ses pics ne doivent pas être présentés comme ceux du produit. Le balayage peut être moins coûteux qu’un réglage fixe selon les paramètres atteints et la mesure : il ne constitue pas un surcoût systématique. Pas d’écoute comparative avec les autres produits ni de benchmark croisé de leurs binaires ; la comparaison externe porte sur leur conception documentée.

## 7. Ordre de réalisation proposé

1. **Socle de cohérence** : commandes FM réellement actives selon le rôle, niveaux et indicateurs distincts, latences/bypass, premier transitoire du Freeze et chemin WAV stéréo.
2. **Granulaire V2 prioritaire** : lecture, espace et fenêtres ; mode Classique conservé. Pas d’augmentation préalable du plafond de grains.
3. **Enrichissements ciblés** : double corps, accès aux raccords du semi-modulaire, deux commandes utiles pour Freeze et la sixième de Saturation ; meilleure banque wavetable.
4. **Réduction de travail dupliqué** : coefficients communs L/R ou entre voix quand le contrôle est identique ; calculs vectorisés à mesurer ; stockage par type préparé hors audio.
5. **Architecture partagée optionnelle**, après validation sonore ; LFO/automation et MPK suivent la table canonique des commandes. Le séquenceur dédié reste en dernier, conformément au choix précédent.

Chaque étape doit garder les identifiants, indices et plages historiques des paramètres. Les nouvelles commandes sont ajoutées, et les anciens états choisissent leur moteur Classique. Une amélioration d’algorithme ou de courbe ne doit pas transformer une automation existante à la réouverture.

## 8. Critères d’acceptation

- Corpus : impulsion, bruit, sinus, percussion sèche, cymbale, voix et nappe ; mono, vraie stéréo et antiphase ; une/huit voix et plusieurs ordres de rack.
- Pour le granulaire : attaque sans microboucle imposée en mode doux, largeur mesurable depuis une entrée mono, conservation de la stéréo, reverse/gel sans clic de transition, lecture bornée et budget de grains explicite.
- Chaque commande doit avoir un effet mesurable dans son contexte annoncé, avec points neutres définis et comportement souris/MPK/automation cohérent.
- Mesurer moyenne CPU, pics, déclenchements de notes, mémoire et absence d’allocation ; distinguer échéance audio, écrêtage et ordonnancement système. Puis vérifier dans Ableton sur le vrai i5, à buffer et pilote identiques.
- Comparer à niveau égal ; garder les accidents sonores qui plaisent à l’utilisateur. Un test numérique réussi ne prouve pas qu’un timbre est meilleur.

Les [scripts et diagnostics](audit_2026_12_03/run_audit.py) permettent de reproduire les constats sur les sources auditées. Le moteur livré reste celui de 1.7.0 ; cet audit ne constitue pas une nouvelle compilation.
