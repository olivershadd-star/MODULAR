# Lot 3 — deux racks Live polyphoniques

## Périmètre

Deux constructions A et B, chacune avec source WAV / oscillateurs / ZCR,
dix emplacements, ordre, polyphonie et huit macros propres. Une seule sortie,
un seul master, une seule console et les quinze pistes audio existantes.
B est désactivé par défaut. Ses buffers de voix ne sont préparés qu'au premier
accès à B ou à son activation, hors du calcul audio. Désactiver ou figer B
arrête son calcul de voix ; ses buffers restent en mémoire pour la reprise.

Le transport et le tempo sont communs. La ligne 16 pas de B est indépendante
et rejoint la grille courante lorsqu'on l'active. Kinétakt reste attaché à A
et aux pistes audio. L'extension de Kinétakt à plusieurs racks est une étape
ultérieure, pas une deuxième instance de séquenceur/audio ajoutée ici.

B actif : MIDI canal 2 vers B, les autres canaux vers A. B inactif : routage
MIDI historique de A conservé. Les CC suivent cette séparation. Les contrôles
historiques de A gardent leur identifiant et leur ordre dans le VST ; les
contrôles B sont ajoutés à la fin, avec le préfixe `live_b_`.

## Bounce et rappel

Le bouton Figer le rack capture la construction sélectionnée avant la console
et le master. Le rack capturé se coupe seulement après une capture réussie.
L'autre moteur conserve ses voix. Une annulation ne gèle aucun moteur.
La construction garde un attribut `liveRack` : Reprendre et Rebouncer retournent
au bon moteur. Les anciens bounces sans attribut reprennent sur A.

Le rack aval de la piste audio 1 garde le routage du lot 2. La reprise d'un bounce
B sur cette piste remplace son fichier par B avant cet insert, sans masquer A.
Une seule reprise de construction est ouverte à la fois ; changer de piste
rétablit l'audio de la précédente et coupe sa préécoute. La fermeture de cette
reprise coupe B seulement. Les effets aval ne sont pas
imprimés une deuxième fois dans le bounce.

## Sauvegardes et limites

Le projet complet contient une extension XML optionnelle `LIVE_RACK_B`, version 1,
avec sa source embarquée, ses modules, son ordre, ses courbes et sa ligne 16 pas.
Un preset instrument concerne le rack depuis lequel on le charge/enregistre.
Le rappel d'un preset A préserve B. Un fichier enfant ne peut pas contenir un
autre moteur enfant. Le décodage est préparé avant la publication audio.

Deux chemins parallèles utilisent un délai borné pour aligner le moteur le plus
court sur la latence annoncée maximale. Le changement de latence fait un fondu
entre deux prises de lecture. Changer une latence en cours de jeu reste une
modification de timing ; il faut aussi laisser l'hôte actualiser sa compensation.
Le bounce garde le même point de capture avant console/master.

Le chargement d'un projet complet et la reconfiguration du pilote restent des
opérations sur toute la machine. Ce lot ne promet pas une reconfiguration
complète sans interruption audio. Il ne généralise pas les identités du lot 4,
les banques de macros ni l'arrangeur des lots suivants.

## Vérifications

- Natif : deux moteurs, voix A identiques échantillon par échantillon à une
  référence lorsque B est joué, arrêté et réinitialisé ; alignement des chemins.
- Ligne de B : entrée en cours de mesure sur le bon pas et la bonne frontière.
- Plug-in : MIDI séparé, import WAV B sans couper A, paramètres B distincts,
  projet avec deux sources, ordre/module/pattern, rappel de presets séparé.
- Vrai bounce B : construction, gel sélectif, voix A conservée, reprise B puis
  retour audio sans couper A. Interface : sélection A/B et indices hôte.
- Les tests des raccords, du rack aval et des identifiants historiques restent actifs.

Le programme de test accepte `--bench-live`. Le CSV `performance-live-pair.csv`
est inclus dans le ZIP et l'artefact des mesures. À 48 kHz / buffer 128, il compare
A seul, A+B et B coupé après son fondu, avec trois notes tenues par rack actif,
polyphonie autorisée 8 et Granulaire + Résonateur. Il donne P50/P95/P99/max,
dépassements et mémoire résidente du processus. Le pourcentage compare le temps
du calcul audio au délai disponible pour un buffer ; il ne représente pas le
pourcentage global affiché par le Gestionnaire des tâches. P50 est la médiane,
P95 et P99 indiquent les valeurs sous lesquelles se trouvent 95 % et 99 % des blocs. La mémoire est une mesure du
processus complet, pas une estimation par module. Les résultats de CI décrivent
la machine de compilation, pas le PC du studio. Aucun budget CPU universel
ni validation d'écoute n'est déduit de ces mesures.
