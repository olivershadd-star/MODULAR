# Mesure isolée du Granulaire V2 — 1.8.0

Le banc [`bench_granular_v2.cpp`](../tests/bench_granular_v2.cpp) compare les quatre modes dans le même `StereoRackModule` : Classique (0), Live (1), Nuage (2), Sync (3). Il mesure huit états stéréo indépendants, soit un granulaire par voix. Il ne mesure pas une chaîne de huit granulaires, ni une session Ableton complète.

## Protocole reproductible

- Linux x64, g++ 14.2.0 C++20/O3, FTZ/DAZ activés, 48 kHz, blocs de 128 échantillons.
- Entrée stéréo continue pré-calculée, deux fréquences différentes par canal ; pas de calcul de source dans la zone chronométrée.
- Préparation et allocations hors mesure ; deux secondes de chauffe (750 blocs), puis 1000 blocs mesurés (2,667 secondes de signal).
- Configuration des huit états à chaque bloc, traitement et collecte des statistiques de sortie inclus.
- Trois exécutions. Temps CPU moyen par bloc = temps de processus écoulé pendant les 1000 blocs, divisé par 1000. Les temps muraux sont mesurés bloc par bloc ; leurs pointes incluent l'ordonnancement de la machine partagée.
- Mix à 100 %, niveau de sortie à 0 dB. Pas de freeze ni de reverse. Pas de notes répétées, de vol de voix ni de remise à zéro pendant la mesure.

Compilation locale depuis la racine :

```sh
g++ -O3 -std=c++20 -Isrc -Ithird_party/surge/include tests/bench_granular_v2.cpp -o /tmp/bench_granular_v2
/tmp/bench_granular_v2 > granular-v2.csv
```

Le CSV sépare le temps CPU moyen et les temps muraux moyen/p99/max. Ce sont des microsecondes par bloc de huit états, **pas des pourcentages CPU d'Ableton ni une mesure du vieux i5 de test**. Le résultat varie avec le processeur, le compilateur, les réglages, la durée de note et les autres traitements du rack.

## Réglages

| Scénario fixe | Taille | Densité | Recul | Dispersion | Hauteur | Largeur V2 | Scan V2 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Neutre | 80 ms | 20/s | 300 ms | 10 % | 0 demi-ton | 60 % | 1 |
| Dense | 250 ms | 64/s | 100 ms | 80 % | +12 demi-tons | 100 % | 0,5 |

Le balayage neutre fait varier la taille de 20 à 120 ms, la densité de 4 à 32/s, le recul de 20 à 420 ms, la dispersion de 5 à 35 % et la hauteur de −7 à +7 demi-tons. Le balayage dense couvre 120–250 ms, 32–64/s, 5–255 ms, 50–100 % et −12 à +12 demi-tons. Dans les deux balayages V2, largeur 0–100 % et scan −1 à +2. Les deux secondes de chauffe utilisent le début du balayage.

Classique ignore les nouveaux paramètres de largeur et de scan ; comparer les coûts ne signifie donc pas comparer des signaux équivalents. Le signal est volontairement stéréo en entrée : le différentiel L/R du CSV ne prouve pas à lui seul la création d'une largeur à partir d'une source mono, couverte par le test du Granulaire V2.

## Budget de grains et mémoire

Le V2 plafonne à **16 grains stéréo simultanés par voix**. Taille et densité restent deux commandes distinctes ; la cadence minimale est bornée à la durée d'un grain divisée par 16. Sync choisit une subdivision musicale compatible. Une demande encore incompatible avec le pool peut être ignorée. Cela borne la quantité de calcul et évite les naissances en paquets, mais peut changer la texture aux réglages denses. Le mode Nuage disperse aussi les instants de lancement ; Sync les place sur une subdivision musicale du tempo.

À 48 kHz, l'anneau V2 réserve `(ceil(48000 × 2,1) + 8) × 8` octets, environ **0,769 Mio par case et par voix**. S'il est préparé pour les 16 voix et huit cases, il ajoute environ **98,45 Mio**, même si la plupart des cases n'utilisent pas le granulaire. Ce nombre ne comprend ni les autres moteurs, ni les objets, ni le WAV chargé. La limitation à huit voix réduit le traitement simultané ; elle ne réduit pas la réserve prévue pour seize voix.

## Résultats

Mesures du 4 décembre 2026 après intégration du routage V2, Linux x64 (noyau 6.18.64, glibc 2.41). Les valeurs du tableau sont les médianes de trois temps CPU moyens, en **µs par bloc de huit états stéréo**.

| Mode | Neutre fixe | Neutre balayé | Dense fixe | Dense balayé |
| --- | ---: | ---: | ---: | ---: |
| Classique | 35,59 | 35,64 | 188,46 | 118,65 |
| Live | 24,21 | 25,56 | 120,70 | 74,95 |
| Nuage | 24,14 | 24,96 | 104,41 | 74,07 |
| Sync | 26,02 | 26,57 | 116,70 | 76,21 |

Dans ces scénarios, le V2 demande **environ 25 à 45 % de temps CPU en moins** que le mode Classique. Ce résultat porte sur le lecteur granulaire et sa configuration ; il ne signifie pas une baisse égale pour l'instrument complet. Le V2 conserve le signal stéréo, emploie une autre fenêtre/normalisation et borne les trajectoires différemment : ce n'est pas une optimisation à signal identique.

Les médianes des p99 muraux vont de 41,63 à 321,25 µs. Le plus grand temps mural observé parmi les trois exécutions atteint environ 4,14 ms ; la machine cloud est partagée et l'ordonnancement affecte ces pointes. Ce banc ne permet pas de garantir l'absence de craquements en temps réel.

Données : [médianes](benchmark/granular_v2_medians.csv), [exécution 1](benchmark/granular_v2_run_1.csv), [exécution 2](benchmark/granular_v2_run_2.csv), [exécution 3](benchmark/granular_v2_run_3.csv). Les colonnes d'énergie servent à vérifier que les traitements rendent du son et à documenter leurs différences ; elles ne sont pas un score de qualité sonore.

Pour le test sur le PC cible, garder le même projet Ableton, la même source, les mêmes notes, la même polyphonie et le même buffer. Comparer d'abord un granulaire Classique et Live isolés, puis la chaîne complète. Les sons enregistrés avant la 1.8 restent en Classique afin de ne pas imposer cette transformation à leur rappel.
