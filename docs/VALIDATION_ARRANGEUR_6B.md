# Arrangeur 6B — Écoute préparée

## Portée

Cette étape ajoute l'écoute du montage enregistré en 6A. Elle réutilise le moteur
Modular dans des instances isolées pendant un calcul préalable. Le traitement
audio de l'appareil lit ensuite deux tableaux immuables et applique le master.
Le rack ouvert, les variantes, les séquences et leurs paramètres restent en place.
Les moteurs DSP, les identifiants de paramètres et le format des projets sont conservés.

Ce lecteur est une première écoute figée du mix complet. Il ne remplace pas encore
une timeline multipiste avec mixage des pistes en direct. Les réglages du master
restent actifs. Les modifications du son ou du tempo demandent une nouvelle préparation.
Le cache audio est dérivé, non sauvegardé ; le document ARRANGER existant suffit.

## Protections

- Calcul, chargement, allocation et destruction des moteurs hors du traitement audio.
- Publication du rendu depuis l'interface, sous le verrou existant du processeur.
  Le traitement audio conserve son essai de verrou non bloquant et ne prend aucun
  nouveau verrou pour lire le rendu. Aucune destruction de cache dans ce traitement.
- Annulation et destruction attendent proprement la fin du calcul ; aucune instance
  de calcul ne référence le processeur de l'appareil.
- Un rendu dont le montage ou la fréquence audio a changé n'est pas publié.
- Les rendus non finis sont refusés ; un échec conserve le précédent rendu compatible.
- Limites : dix minutes, 256 Mio d'audio stéréo et 128 Mio d'instantanés de sources.
- Song et Pattern historiques restent séparés. Le transport externe garde priorité.

## Tests ajoutés

Dans la cible native `variants` : frontières absolues, cinq mesures, répétitions,
continuité des occurrences identiques, changement de variante, rejets de tempo et
de durée, arrêt exact, enveloppe bornée et boucle limitée au bloc.

Dans la cible `plugin` : préparation et lecture d'une source oscillateur, conservation
du projet, durée exacte, boucle de bloc et arrêt, master réglable après préparation,
source figée, distinction entre renommage et modification musicale, annulation,
refus pendant le séquenceur, invalidation de fréquence, deux variantes et réouverture
sans sérialiser le cache.

## Essais à l'oreille

Comparer un projet témoin avant et après préparation, puis écouter le raccord entre
deux variantes avec granulaire, delay et résonateur. Les longues queues de variantes
différentes sont limitées par le fondu de cinq millisecondes ; leur conservation
complète et les choix de transition restent un chantier ultérieur. Vérifier aussi
le master et les départs depuis un bloc sur le PC du studio.

Les tests logiciels ne constituent pas une validation du pilote audio, du PC du
studio ou de la Maschine+. Les trois éditions Linux Maschine+ sont préservées.
