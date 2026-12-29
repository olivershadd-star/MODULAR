# MODULAR 1.16.14 — lot 2, premier rack aval

## Portée de ce prototype

Référence : 1.16.13, commit `898abcca2c7bf51029e7efc84dace3107b262414`.
Une seule piste test, **la piste audio 1**, reçoit un insert indépendant. Les quinze
lecteurs, le rack du synthé et la polyphonie restent en place. Ce n'est pas encore
le modèle universel multipiste des lots suivants.

Deux blocs composent cet insert : un module Vide / Filtre / Saturation, utilisant
les moteurs natifs existants, et le FX Rack A/B existant. Les blocs peuvent être
inversés, de même que les effets A/B du FX Rack. Chaque face conserve huit cellules
de potards ; les paramètres supplémentaires des effets sont accessibles par `...`.
Les effets et leurs licences existantes restent inchangés.

## Routage et point de gel

```text
Lecture normale :
  WAV importée ou bounce -> rack aval -> console de piste 1 -> master

Reprendre une construction de la piste 1 :
  source + rack du synthé -> point de capture -> rack aval -> console de piste 1 -> master
                            |
                            +--> nouveau bounce de la source, sans les effets aval
```

Pendant la reprise, le lecteur du fichier de cette piste est remplacé par l'entrée
vivante. Le même insert reçoit exactement un flux par échantillon. Cette entrée
n'est pas aussi mélangée sur la tranche synthé ; les résidus éventuels de son EQ
ne doivent pas fuiter par une deuxième voie. Le niveau d'écoute est celui de la
piste 1 et du niveau général des boucles.

Le gate historique du sampler est conservé séparément du gain de sortie de l'insert :
un insert transparent conserve l'attaque et la fermeture du lecteur. Un delay aval
continue à recevoir du silence et à rendre sa queue après la fin de la note.
Un bypass général éteint évite le traitement DSP supplémentaire. L'allocation des
buffers de ce seul rack est faite à la préparation audio, pas dans le callback.

## Sauvegarde et reprise

Les **37 paramètres** préfixés `loop1_post_` sont ajoutés après tous les paramètres
VST historiques, sans changement de leur nom, plage ou indice. Le contrat de
paramètres du test du plug-in est étendu par une liste explicite de ces nouveaux IDs.
Ils sont sauvegardés dans le projet complet ; les anciens projets les récupèrent
avec `enabled = 0`.

Les paramètres aval ne font pas partie de la construction avant gel. Reprendre
une source ou charger un preset instrument les conserve comme les autres paramètres
d'accompagnement. Rebouncer ne remplace que l'audio et la construction de la piste,
sans réimprimer l'insert. En cas d'annulation, l'ancienne génération reste intacte.
Le retour Audio et la fin d'un rebounce coupent la source vivante sous le verrou
de modification du graphe, afin de ne pas la superposer au fichier réactivé.
L'entrée en reprise publie également sa cible avec l'état restauré.

## Vérifications

`test_post_rack` couvre :

- bypass exact, traitement par le filtre et les effets, ordre non interchangeable
  de deux traitements, séparation des canaux dans la limite du bruit anti-dénormal
  déjà présent dans certains moteurs Airwindows ;
- insertion appelée une fois par échantillon, remplacement du fichier par l'entrée
  vivante sans addition de l'ancien son ;
- delay après silence de la source, conservation des queues après un gate ;
- enveloppe identique avec un insert transparent : ce test échouait lorsque le
  gain de la piste servait à la fois de gate et de sortie de l'insert ;
- absence d'allocation dans les configurations et le traitement audio testés.

Les tests du plug-in vérifient la piste 1 et une piste témoin non traitée, le
bypass, la reprise d'un vrai bounce, la conservation de l'insert, le retour Audio,
l'annulation et le rebounce, l'absence de fuite par la tranche synthé avec son EQ
actif, les sauvegardes complètes, les presets instrument, les anciens projets et
les commandes de l'interface. Une capture dédiée est produite sous le nom
`Modular-preview-post-rack.png`.

Les tests existants du lecteur, du sampler, du temps réel et des bounces restent
actifs. La vérification locale ASAN/UBSAN porte sur le nouveau test natif ; la
détection LSAN est désactivée car l'environnement sous ptrace ne la supporte pas.
Les comparaisons locales des deux scénarios Auto historiques restent identiques
avant/après. Aucune mesure de ce conteneur ne prouve la charge du PC du studio.

## Suite du plan

Pas encore de consolidation/export avec impression des effets aval, d'historique
multigénération, de macros dédiées aux pistes audio, de nouvelle source WAV
multisample ni de deuxième moteur de synthèse. Le lot 3 isolera deux racks Live
polyphoniques avant une extension mesurée. Les projets 6.anksres/V08 et leurs médias
restent nécessaires aux tests audio réels du lot 1B.
