# Modular 1.4.3 — première révision des modules

## Granulaire

La course physique des commandes taille, densité, recul et dispersion privilégie les petites valeurs. Au milieu du potard : environ 52 ms pour la taille (anciennement 130 ms), 16,75 grains/s pour la densité (32,5), 177 ms de recul (500), 25 % de dispersion (50 %). Sensibilité du glissement portée de 250 à 500 pixels. La taille et le recul ont des pas de 0,1 ms, la densité de 0,01 grain/s.

Les bornes restent 10–250 ms, 1–64 grains/s, 0–1 s, 0–100 %. Il n’y a pas de retrait des textures extrêmes. Cette courbe concerne les commandes internes : la normalisation de l’automation hôte reste identique, de même que les identifiants, indices et valeurs de presets. Un macro-potard Ableton conserve donc sa courbe précédente.

Les quatre cibles sont lissées avec une constante de 10 ms, actualisée tous les 16 échantillons indépendamment de la taille de bloc. Chaque grain conserve ses paramètres capturés ; les grains déjà actifs ne sautent pas vers un autre fragment. Les enveloppes ont des extrémités arrondies et une attaque pouvant atteindre 5 ms (au lieu de 1 ms). Cela modifie volontairement la texture et l’attaque des anciens presets granulaires. Le recouvrement reste normalisé et borné à seize grains ; pas de nouvelles allocations ni de voix supplémentaires. Ce travail porte sur la finesse et les transitions, pas sur une promesse de réduction du CPU granulaire.

## Double corps

L’accord utilisait 36 itérations avec des évaluations trigonométriques, répétées par voix lors des changements. Une résolution directe du même retard fractionnaire remplace cette recherche. Sur 12 500 combinaisons de fréquence, brillance, mode pair/impair et fréquence d’échantillonnage (22,05–192 kHz), l’écart maximal au retard précédent est de 6,94e-8 échantillon.

Microbanc de 100 000 accords, trois alternances avant/après : environ 1,16–1,31 microseconde par accord avant, 0,096–0,108 après sur la machine de test. Ce gain concerne l’accord, pas le rendu complet ni le pourcentage de Live. La résonance forte prolonge aussi les queues et peut accroître leur cumul. Son gain peut saturer l’étage suivant : une entrée sinus de 0,1 a dépassé 4 dans un essai isolé. Ce comportement sonore n’est pas automatiquement limité par une nouvelle compression.

## Semi-modulaire

Le sinus du LFO avance par rotation avec recalage périodique, plutôt qu’un appel sinus par échantillon. Comparaison avec le moteur précédent, vitesse et résonance balayées, sinus/triangle à 44,1/48/96 kHz : écart maximal observé 7,1e-16 en sortie. Les filtres, leur résonance et les possibilités de patch restent identiques. Cela ne supprime pas tous les calculs coûteux du filtre.

## Audit des treize modules

`bench_modules` mesure chaque type isolément, une puis neuf instances stéréo, 48 kHz, blocs 128, sur une demi-seconde de sinus, réglages fixes puis balayés. Il produit moyenne CPU du processus, temps écoulé moyen/p99/max et crête sonore. Les pointes de temps écoulé incluent l’ordonnancement système ; les mesures courtes sur VM sont bruitées. Ce n’est pas une mesure de Live ni une garantie de neuf notes sur toutes les chaînes. Les types non modifiés sont examinés par ce banc et les tests existants ; ils ne sont pas annoncés comme tous optimisés.

Le nouvel essai automatisé couvre aussi les extrêmes de réglages des trois modules révisés à trois fréquences d’échantillonnage et la borne d’amplitude du recouvrement granulaire. Les suites existantes vérifient l’ordre, les queues, le bypass, la stéréo et l’absence d’allocation. Les tests JUCE vérifient la courbe des potards et le maintien de la normalisation hôte.

La 1.4.3 est une première passe. L’origine des pointes observées sur le PC cible, notamment au déplacement des fenêtres, n’est pas démontrée par ces tests. Conserver le même projet, la même source, le même buffer et le même budget de voix pour comparer les versions.

Le compteur CPU du banc Windows utilise GetProcessTimes, et non std::clock (qui mesure du temps écoulé avec le runtime Microsoft). Les petites durées CPU peuvent être quantifiées par le système ; regarder la moyenne plutôt qu’un bloc isolé. La 1.4.3 corrige ce diagnostic de la compilation intermédiaire 1.4.2, sans autre changement audio.
