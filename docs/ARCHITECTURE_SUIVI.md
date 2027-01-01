# MODULAR — suivi du plan par lots

## Référence et périmètre

Plan fourni par le propriétaire : [architecture et arrangement](MODULAR_Plan_architecture_et_arrangement.md).
Le travail conserve la polyphonie de Modular. La contrainte monophonique de PROTEON
ne s'applique pas ici. Aucun pourcentage CPU estimé n'est présenté comme une mesure.

Référence gelée avant travaux : **1.16.11**, GitHub
`9f58d4bb0609c1b7ca8484becb5f92ef5edf906b`, dernier changement limité au contrat
de paramètres des tests. La livraison Windows correspondante avait passé les
40 tests de la suite. Les anciens formats et l'ordre des paramètres VST servent
de références de compatibilité. Le code DSP n'est pas modifié dans le lot 1A.

## Lot 0 — carte et décisions de migration

| Élément actuel | Responsabilité | Conséquence pour la suite |
|---|---|---|
| `Engine.h`, `VoiceSource.h` | Voix polyphoniques et rack par voix | Isoler les futurs racks sans forcer le mono |
| `PluginProcessor` | Paramètres, état, ordre des dix instances fixes | Conserver les ID VST et séparer identité / position |
| `RackEditor` | Six panneaux visibles, détails et contrôles écran | Ajouter une vue complémentaire sans second DSP |
| `PerformanceIO`, `PerformanceCore` | Huit macros et leurs cibles | Ajouter les banques après stabilisation des identités |
| `KinetaktIO`, codec KIN1 | Déclenchements et transport | Ne pas insérer des champs dans le binaire historique |
| `LoopSync` | Lecteurs et régions des quinze pistes audio | Vérifier les frontières sur la version courante |
| `BounceStateIO`, `BounceIO` | Construction embarquée et remplacement de piste | Conserver la recette avant d'ajouter un rack aval |
| `MixerIO`, `ConsoleToneIO` | Console, EQ et master | Ne pas confondre rendu source et traitement final |

### Identités : première étape, pas encore le modèle universel

Les paramètres `m1_`…`m10_` désignent déjà des instances fixes qui survivent à
un changement d'ordre. L'extension XML optionnelle **CONTROL_SUITES version 1**
ajoute un UUID et un type par instance, puis une cible UUID et une page par
Contrôle Suite. Elle ne contient aucune valeur de potard. Les attachements
continuent à utiliser les paramètres d'origine.

Le remplacement explicite d'un module renouvelle son identité, même si on remet
ensuite le même type. La Suite conserve l'ancienne cible, devient vide et demande
une nouvelle liaison. Le mode ne suit pas silencieusement le voisin après un déplacement.
Le prototype détecte aussi un type courant différent lors du rafraîchissement.
Il ne prétend pas suivre un aller-retour de types entièrement automatisé entre
deux rafraîchissements : le registre universel d'événements appartient au lot 4.

L'absence de l'extension conserve Contrôle écran 1 / 2. Le décodage valide les
emplacements, doublons, types, version et pages avant la restauration. Les recettes
gardent leur enveloppe historique, avec ce bloc optionnel versionné à côté des
PARAM. Un import de module crée une nouvelle identité ; un import de chaîne
restaure les identités internes ensemble. Les bounces incluent aussi cette extension.

### État des mesures

Le banc Windows existant produit déjà des CSV de performances et un profil machine.
Les données de CI ne décrivent pas le PC du studio. Le protocole du plan reste à
exécuter sur ce PC : modèle CPU exact, pilote, buffer, fréquence, voix autorisées
et actives, P50/P95/P99/max et dépassements. Aucune amélioration DSP n'est revendiquée
pour le prototype de contrôle.

## Ordre et conditions de passage

| Lot | Livraison / condition |
|---|---|
| 0 | Référence, dépendances et migration documentées ici ; mesures studio à compléter |
| 1A | Prototype Suite du Granulaire : mêmes paramètres, complément réel, déplacement et rappel |
| 1B | Reproduire les raccords sur la version courante et les projets audio réels |
| 2 | WAV et bounce avec le même rack aval ; rappel sans imprimer deux fois les effets |
| 3 | Deux racks Live indépendants et polyphoniques, puis mesures avant extension |
| 4 | Identités généralisées, A/B et quatre banques de huit macros |
| 5 | Variantes indépendantes et ressources partagées immuables |
| 6 | Arrangeur de blocs et import par copie de Song |
| 7 | Pistes dépliées et automations longues sans remise à zéro parasite |
| 8 | Rendus différés, mesures et validation d'écoute studio |

Pour 1A : test natif des pages de complément (12, 18 et 20 paramètres, huit visibles
non consécutifs), identité, remplacement, copie. Tests du plug-in : vrais potards,
réglages dormants par algorithme, déplacement, suppression, ancien projet,
rejet d'état malformé, sauvegarde projet/instrument/chaîne/module et rappel de bounce.
Les tests vérifient aussi le mélange Suite / contrôles écran, le recyclage des pages
après suppression et un audio identique échantillon par échantillon. Les anciens
tests des contrôles écran et du contrat de paramètres restent actifs.

Le prototype concerne un module pour valider la mécanique. A/B, MIDI pickup,
contrôles hors des dix slots, banques de macros et rack aval ne sont pas annoncés
comme terminés. La vérification visuelle produit `Modular-preview-suite.png`.

## Données indispensables au lot 1B

Le **lot 2 — prototype piste 1**, livré en 1.16.14, ajoute le rack aval commun
aux WAV et aux bounces, le passage de la construction vivante par ce même insert,
et le rebounce de la source avant cet insert. Portée et critères :
[validation du rack aval](VALIDATION_RACK_AVAL_2.md). L'extension aux autres pistes
et les deux racks Live du lot 3 restent des étapes séparées.

La version **1.16.13** réalise une première correction ciblée du lot 1B : fondu
entre deux lectures vivantes, avec état sortant capturé avant les verrous de pas.
Le travail reste borné à deux lecteurs et les préparations WSOLA hors de leur
durée utile sont supprimées. Les tests synthétiques et la vérification mémoire
sont détaillés dans [la validation du sampler](VALIDATION_SAMPLER_1B.md).
Le lot 1B n'est pas déclaré entièrement validé sans les projets audio réels.

Les projets **6.anksres**, **V08** et leurs WAV ne sont pas présents dans les fichiers
fournis avec ce plan. Les anciens chiffres de raccord figurant dans le plan sont
des observations historiques, pas des mesures reproduites sur cette version.
Il faudra ces projets avec leurs médias pour valider les mêmes frontières à
48 kHz / 125 BPM et vérifier les quatre modes de lecture. Les tests synthétiques
existants restent utiles, mais ne remplacent pas cette reproduction.


## Lot 3 — prototype à deux racks (1.17.0)

A et B indépendants, sources et voix séparées, un seul châssis. Gel et reprise
sélectifs, ligne 16 pas B synchronisée, paramètres hôte ajoutés après l'historique.
Le protocole de vérification et les limites sont décrits dans
[VALIDATION_LIVE_3.md](VALIDATION_LIVE_3.md). Le banc CPU/mémoire est fourni dans
le téléchargement ; les mesures sur la machine du studio restent à faire avant
une extension du nombre de moteurs. Les lots 4 à 8 restent à réaliser.


## Lot 4 — contrôles des modules (1.17.1)

Généralisation des Suites par catalogue partagé avec les détails et déclaration des
huit commandes réellement affichées. Identités protégées par un compteur d'événements
sur les sélecteurs de type, y compris les changements rapides aller-retour.
Quatre banques actives de huit macros par rack Live, mémoires A/B par instance et
extensions XML optionnelles. Détails : [validation du lot 4](VALIDATION_CONTROLES_4.md).
Les identifiants des anciens paramètres restent figés ; les 24 valeurs supplémentaires
par rack sont ajoutées après eux. Les banques sont destinées à la construction avant gel.
Le routage multicible/relatif et la généralisation aux traitements aval restent à étudier.
Les lots 5 à 8 et les mesures sur le PC du studio restent à réaliser.

## Lot 5A — variantes de construction a l'arret (1.17.2)

Premiere livraison ciblee du lot 5 : seize instantanes independants, copie/renommage,
rappel par le chemin de projet existant, console commune et ressources audio
partagees entre variantes. Aucun changement de DSP ou d'identifiant VST.
Voir [le contrat et les limites](VALIDATION_VARIANTES_5A.md). Les occurrences liees,
la copie de piste et les transitions musicales restent pour la suite du lot 5/6.

## Lot 5B — copie d'une piste entre variantes (1.17.3)

Copie du meme numero de piste audio avec construction, sample et ligne du pattern
selectionne. Installation ciblee avec console et racks Live conserves ; le format
5A reste inchange. Contrat, tests et limites :
[validation de la copie](VALIDATION_COPIE_PISTE_5B.md). Les occurrences liees et
l'enchainement musical restent des etapes distinctes avant l'arrangeur complet.

## Lot 6A — montage des blocs (1.17.5)

Première page d'arrangement : occurrences liées, détachement en variante,
longueurs au pas, répétitions, nom/couleur, déplacement, annulation/refaire et
import Song par copie. Stockage global ARRANGER v1, hors des variantes et des bounces.
Ce volet ne pilote pas encore la lecture entre variantes ; les transitions doivent
être préparées hors du thread audio dans le volet suivant.
[Contrat, vérifications et limites](VALIDATION_ARRANGEUR_6A.md).
