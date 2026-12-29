# MODULAR — Pistes, racks de contrôle, sampler et arrangement

**ANKS Lab · Note de conception pour le fil de développement · 29 décembre 2026**
**Base examinée** — MODULAR 1.16.11, format de projet `.anksres`, schéma 15.
**Statut** — Proposition à discuter et à prototyper. Les fonctions décrites comme cibles restent à développer.

## 1. Demande à l’équipe de développement

Reprendre le principe de Lab One dans MODULAR. Chaque piste accueille une source interchangeable, des traitements, des contrôles et une séquence. Le musicien peut fabriquer un instrument polyphonique, figer le résultat, jouer cet audio dans Kinetakt, lui ajouter des traitements puis revenir à la construction originale.

Le même morceau doit pouvoir se travailler à trois échelles. On sculpte le timbre dans le rack, on écrit le groove dans Kinetakt et on organise sa transformation sur plusieurs minutes dans l’Arranger.

**Premier travail demandé dans le fil** — Faire l’inventaire des dépendances sur la branche en cours, relever les écarts avec la 1.16.11 et proposer un premier prototype limité. Conserver un projet témoin et une mesure de référence avant de modifier le moteur. Traiter séparément l’interface de contrôle, la continuité audio et l’évolution du format.

### Décisions de conception à conserver

- Préserver la polyphonie, les queues de notes et les recouvrements de grains. L’utilisateur choisit quand figer une piste.
- Garder huit potards directement manipulables par panneau. Rendre les autres paramètres accessibles au moyen de modules de contrôle complémentaires.
- Donner à Kinetakt la maîtrise du déclenchement. Confier au sampler la lecture, les régions, les raccords et l’adaptation au tempo.
- Permettre le traitement d’une WAV importée aussi librement que celui d’un bounce.
- Autoriser les variations locales d’un pattern sans modifier involontairement les autres occurrences.
- Conserver les anciens projets, les kits, les affectations MIDI et le comportement du mode Song pendant la transition.

## 2. Point de départ vérifié

| Existant en 1.16.11 | Conséquence pour le chantier |
|---|---|
| Le rack dispose de dix emplacements A à J, dont six visibles à la fois. | Séparer la place occupée à l’écran de la capacité de traitement DSP. |
| Contrôle 1 et Contrôle 2 suivent les écrans correspondants. Plusieurs exemplaires du même type avancent par groupes de huit réglages dans l’ordre de chaîne. | Réutiliser la pagination et étendre la résolution des cibles. |
| Le séquenceur distingue 15 pistes audio et une piste synthé à l’index interne 15. | La piste universelle demande de lever des hypothèses dans le lecteur, le routage, les rappels et le codec. |
| Kinetakt gère 16 patterns et jusqu’à 32 entrées Song dans le format examiné. | Prévoir une conversion explicite vers la timeline. Ne pas tronquer un arrangement plus long. |
| Auto, Continue, Redéclenchement et Tenue sont disponibles. La forme d’onde permet de définir les régions et de poser des réglages sur les pas. | Conserver ces modes et leurs différences. Vérifier la continuité lors des transitions. |
| Depuis la 1.16.10, les nouveaux bounces peuvent embarquer source, rack, macros et séquence de synthé. | Prolonger Reprendre, Audio et Rebouncer. Les anciens fichiers sans construction restent utilisables en audio. |
| La console offre gain d’entrée, EQ trois bandes, fader et mesure stéréo. | Garder ces réglages au niveau de la piste, indépendamment du rappel d’un instrument. |

### Repères dans le dépôt

| Zone | Fichiers et points d’entrée à examiner |
|---|---|
| Contrôles | `plugin/RackEditor.h` — `controlRank()`, `controlScreen()`, `rebuildControlControls()`, `setupControlButtons()` |
| Modules | `src/RackTypes.h`, `src/RackSchema.h`, `src/OscSchema.h` — types, paramètres, ordre et identités |
| Lecture | `src/LoopSync.h` — `SyncLoop::next()`, `sequence()`, `trigger()`, `release()`, `sequenceSample()` |
| Séquençage | `plugin/KinetaktIO.h`, `src/KinetaktSequence.h`, `src/KinetaktCodec.h`, `third_party/kinetakt/engine.hpp` |
| Source et modulation | `plugin/PluginProcessor.cpp`, `plugin/PerformanceIO.h`, `src/PerformanceCore.h` |
| Rappel et mixage | `plugin/BounceStateIO.h`, `plugin/MixerIO.h`, `src/MixerTone.h` |

Ces repères concernent la révision examinée. Les noms de données suggérés ci-dessous décrivent des responsabilités et peuvent être adaptés au code existant.

## 3. Étendre les modules Contrôle en panneaux complémentaires

### 3.1. Comportement attendu

Le musicien place un Contrôle à côté d’un module complexe ou après lui dans la chaîne. Le panneau affiche automatiquement la suite des réglages du module. Les potards agissent sur les paramètres d’origine. Un panneau de contrôle ne doit créer ni deuxième processeur audio ni deuxième copie des valeurs.

| Mode choisi | Cible | Contenu du panneau |
|---|---|---|
| Écran 1 ou 2 | Écran correspondant, comme aujourd’hui | Première page disponible, navigation et préécoute conservées |
| Suite | Module compatible précédent dans l’ordre du rack | Paramètres utiles encore invisibles sur la face principale |
| Cible fixe | Instance choisie dans la piste | Page nommée ou groupe de commandes choisi |
| A / B | Deux parties d’un module ou deux instances compatibles | Deux groupes indépendants présentés ensemble |

**Exemple 1 — Oscillateur à 20 réglages.** Trois Contrôles sous l’écran donnent accès à 1–8, 9–16 et 17–20. Si la page ne contient que 18 réglages, le troisième panneau en montre deux. Le mode historique continue à ignorer les lignes de navigation et les boutons qui ne sont pas des potards.

**Exemple 2 — Effet à 12 réglages.** La face principale montre les huit commandes choisies par le concepteur. Le premier panneau Suite affiche les quatre complémentaires. Les quatre emplacements restants restent visuellement libres. Si la face principale montre les paramètres 1, 2, 4, 5, 6, 8, 10 et 12, la suite doit afficher 3, 7, 9 et 11. Un simple décalage de huit dans la liste brute donnerait un résultat faux.

**Exemple 3 — Double granulaire et double résonateur.** Prévoir trois présentations, sous réserve que la cible expose les paramètres correspondants.

| Présentation | Face principale | Contrôle complémentaire |
|---|---|---|
| Deux moteurs complets | Granulaire A, huit paramètres | Granulaire B, huit paramètres |
| Travail simultané | Réglages globaux du double granulaire | Quatre réglages A et quatre réglages B, visibles ensemble |
| Deux résonateurs | Page principale du module complexe | Par exemple accord, décroissance, brillance, position pour chacun des deux corps |

Si les résonateurs appartiennent à un module distinct, permettre de le sélectionner explicitement. Si les deux corps ne sont pas implémentés, les identifier comme évolution DSP séparée. Le panneau ne peut exposer que ce que le moteur sait réellement calculer.

**Voir A et B ensemble** donne huit commandes indépendantes. **Lier A et B** est une action volontaire supplémentaire. Par défaut, garder les valeurs séparées. Une liaison relative conserve l’écart initial, par exemple deux fréquences distantes d’une quinte. Pour les fréquences, calculer le déplacement en demi-tons. Pour les niveaux, travailler en dB. Définir le comportement en butée et permettre de délier sans saut.

### 3.2. Résolution de la cible

1. Chaque instance déclare son identité stable, ses pages, les identifiants de paramètres visibles, leur ordre, leur unité, leur plage, leur courbe, leur type et leur disponibilité dans le mode courant.
2. À l’insertion en mode Suite, remonter la chaîne logique en ignorant les cases vides et les autres Contrôles. Proposer le premier module compatible. Afficher son nom, sa piste et sa page avant de valider.
3. Calculer les commandes complémentaires à partir des identifiants déjà présentés. Priorité aux pages nommées prévues par le concepteur, puis aux commandes restantes. Prévoir des boutons adaptés pour les choix discrets.
4. Mémoriser l’identité de la cible. Un déplacement visuel, un défilement ou un changement de fenêtre ne doit pas réaffecter un potentiomètre en silence. Proposer une commande explicite « Suivre le voisin » pour retrouver un comportement dynamique.
5. Pour plusieurs panneaux visant la même cible, attribuer les pages suivantes sans doublons. Afficher « Toutes les commandes sont visibles » lorsque la cible est épuisée.
6. Si la cible est supprimée, désactiver le panneau et proposer « Relier ». Si un changement d’algorithme masque une commande, conserver sa liaison en sommeil. Restaurer sa valeur au retour du mode compatible.
7. Si la piste ou le bloc est dupliqué, remapper les cibles vers les instances de la copie. Si le module seul est dupliqué, ne pas détourner ses anciens contrôles.
8. Sauvegarder la cible, la page, le mode de liaison et le choix A/B dans le projet, le kit et l’état de bounce. Une automation vise le paramètre de l’instrument, jamais le numéro du potard affiché.

### 3.3. Ergonomie et coût

- Afficher par exemple « Suite · Granulaire B · 9–12 » et un repère de couleur commun avec la cible. Un clic sur le nom localise l’original.
- Garder la prise en main MIDI douce lors d’un changement de page. Prévoir rattrapage de valeur pour les potards absolus et mode relatif pour les encodeurs.
- Conserver un seul geste d’annulation et une seule notification d’automation hôte par manipulation. Éviter les boucles de mise à jour entre panneau principal et complément.
- Pour le prototype, autoriser le panneau dans un emplacement existant. À terme, proposer une rangée de contrôle dépliable qui ne consomme aucun des dix emplacements DSP. Si les dix sont occupés, le musicien doit pouvoir accéder aux réglages cachés.
- Construire les pages sur le thread d’interface. Les liaisons résolues pointent vers les paramètres existants. La présence de trois panneaux ne doit pas tripler la synthèse.

## 4. Une piste universelle, plusieurs sources

Chaque piste possède une entrée, une chaîne de traitements, une séquence, des macros et une tranche de console. La sélection de la piste détermine ce que montre l’éditeur. Elle ne modifie pas les autres pistes en lecture.

**Chemin audio cible**

`Source → rack de construction → point de gel → rack après gel → console de piste → master`

**Chemin de commande**

`Transport → Arranger → Kinetakt → événements horodatés → source, paramètres du rack et console`

| Source | Ouverture de la piste | Travail possible |
|---|---|---|
| Oscillateurs, FM, wavetable, ZCR | Éditeur de l’instrument | Synthèse en direct, polyphonie, macros |
| Double corps ou granulaire générateur | Page du moteur si celui-ci produit du son de manière autonome | Excitation, accord, matière et mouvement |
| WAV importée | Forme d’onde et paramètres sampler dans Kinetakt | Régions, trigs, pitch et rack libre |
| Bounce réversible | Sampler et accès à la construction sauvegardée | Traitements supplémentaires ou reprise de la synthèse |
| Entrée ADC | Sélection d’entrée, niveau et écoute | Effets en direct et capture alimentée par une prise réelle |

**Source visible, sampler compact.** Le premier élément logique est la source. Pour une WAV ou un bounce, un bandeau rappelle le nom, les mesures, le tempo source, le mode, la synchronisation et l’accès à Kinetakt. Le sampler n’occupe pas une case d’effet. Ouvrir la piste donne immédiatement accès aux traitements après le sampler, même si la source est une WAV externe.

**États de travail.** Live calcule la construction. Frozen lit son rendu et conserve la recette. Audio lit une ressource importée. Ce sont des états de la même piste. Une piste Frozen peut encore consommer beaucoup si son rack après gel contient deux granulaires.

**Migration progressive.** Conserver d’abord les 15 lecteurs et la piste synthé actuelle. Introduire une abstraction commune, puis tester deux instances de synthèse indépendantes. Généraliser ensuite aux pistes disponibles selon les mesures CPU. Ne pas promettre seize racks polyphoniques simultanés avant les essais.

## 5. Kinetakt et sampler — une seule horloge musicale

| Responsable | Travail |
|---|---|
| Transport | Sélectionner une horloge maître, interne, hôte ou MIDI. Publier tempo, position, lecture, arrêt et repositionnement. |
| Arranger | Résoudre le bloc actif, les clips, les transitions et les courbes globales. |
| Kinetakt | Émettre les trigs, fins de note, micro-décalages, retriggers, conditions, vélocités et verrous de paramètres au bon décalage d’échantillon. |
| Sampler | Lire les données, appliquer les régions, les enveloppes et la hauteur, recaler la durée, préserver les transitoires et assurer les fondus. |
| Rack et console | Traiter le signal reçu, appliquer les modulations et mesurer le résultat. |

La perception d’un meilleur calage quand Kinetakt prend la main est encourageante. Elle ne suffit pas à garantir l’absence de clics. Un événement peut tomber exactement sur la grille et interrompre une onde à forte amplitude.

### 5.1. Modes de lecture

- **Auto** conserve le comportement des anciens projets. Vérifier la détection des pas vides et des pas contenant seulement des verrous.
- **Continue** suit le transport sans redéclenchement commandé par les notes. Conserver la phase lorsque deux blocs se suivent.
- **Redéclenchement** relance la région lors d’un trig et laisse sa lecture se poursuivre selon les réglages du lecteur. Tester une nouvelle frappe avant la fin.
- **Tenue** ouvre à la note et relâche à la fin de note. Une piste explicitement séquencée et sans trig reste silencieuse.

Pour les nouveaux clips pilotés, proposer Tenue par défaut et laisser le choix à l’utilisateur. Ne pas convertir automatiquement les anciens projets. Distinguer « durée de lecture » et « longueur de région ». Une région de deux temps doit pouvoir garder sa vitesse naturelle dans une boucle de huit mesures.

### 5.2. Préparation et raccords

1. Conserver l’original, sa fréquence, le nombre de temps, le premier temps utile, les bornes, le tempo et la provenance de l’estimation. Permettre une correction manuelle, notamment demi-tempo et double tempo.
2. Calculer les frontières depuis la position absolue du transport. À tempo constant, utiliser `arrondi(temps cumulés × 60 × fréquence / BPM)`. Soustraire deux frontières pour obtenir la durée locale. Éviter l’accumulation d’arrondis.
3. Séparer conversion de fréquence d’échantillonnage, étirement temporel à hauteur préservée et repitch volontaire. Quand la durée est déjà juste et le pitch neutre, utiliser la lecture native.
4. Détecter les sauts d’amplitude, de pente et de phase au raccord. Choisir un fondu stéréo cohérent, préserver le premier impact et la durée exacte. Ne pas créer un creux de volume à chaque tour en mettant systématiquement les deux extrémités à zéro.
5. Pour les percussions, tester un découpage par transitoires. Pour la basse, rechercher des segments de phase compatible. Pour les nappes, évaluer des recouvrements plus longs. Comparer à l’écoute avec le WSOLA actuel.
6. Préparer les buffers hors du thread audio. Clé de cache proposée — source et version, région, nombre de temps, tempo, fréquence cible, mode de traitement, hauteur et version d’algorithme. Annuler les calculs périmés et ne publier que le résultat encore attendu.
7. Si le tempo varie en direct, conserver un lecteur fonctionnel pendant le calcul, puis basculer au même temps musical avec raccord. Ne jamais bloquer le transport pour reconstruire une piste.

### 5.3. Défaut historique à conserver dans les tests

Dans une simulation antérieure du fichier `6.anksres` à 125 BPM et 48 kHz, la transition H vers I à **61,44 s** a montré un passage du kick gauche d’environ −0,219 à zéro et de la basse d’environ −0,059 à zéro. Le saut maximal du mix simulé à cette frontière atteignait environ 0,278. La basse originale avait aussi un écart fin-début d’environ 0,098.

Ces observations concernent un ancien banc d’essai. Le recalage hors ligne et le traitement des raccords ont été appliqués ensemble. Ils n’isolent pas une cause unique. La 1.16.11 prévoit déjà un traitement de certains redéclenchements. Refaire le test sur la compilation courante avant de conclure.

**Point de vigilance** — Si le lecteur sortant disparaît avant la fin du fondu, lisser son gain ne suffit plus. Mesurer séparément libre vers séquencé, séquencé vers libre, silence, relâchement, changement de région et redéclenchement. Garder la voix sortante disponible le temps nécessaire. Vérifier que les queues de delay et de réverbération peuvent continuer après l’arrêt de la source.

## 6. Bounce réversible et traitement des WAV

| Commande | Effet attendu |
|---|---|
| Ouvrir le rack | Afficher les effets appliqués au signal du sampler. Accessible aussi pour une WAV importée. |
| Reprendre la source | Restaurer la chaîne avant gel et son contexte musical sur cette seule piste. Éviter que l’original et le rendu jouent simultanément. |
| Audio | Revenir au dernier rendu valide sans détruire la construction. |
| Rebouncer la source | Recalculer uniquement ce qui se situe avant le point de gel et conserver le rack aval. |
| Consolider les traitements | Inclure volontairement les traitements choisis dans une nouvelle génération audio. Désactiver les traitements déjà imprimés dans cette génération. |
| Exporter | Écrire un fichier externe sans changer la piste par défaut. Proposer séparément « Exporter et utiliser comme source ». |

**Exemple pratique.** Une nappe issue du double corps et d’un granulaire est gelée. Le sampler lit son rendu. On ajoute un filtre, une saturation et un delay. Si on reprend le double corps, les trois effets restent en aval. Après rebounce, ils continuent à agir une seule fois. Si on consolide aussi le delay, conserver la possibilité de remonter à la génération précédente.

- Sauvegarder source, ordre, paramètres, macros, liens de contrôle, polyphonie, séquence de construction, tempo, durée et politique de queues. Conserver les graines aléatoires quand le moteur le permet.
- Distinguer la séquence de notes qui a créé le bounce de celle qui rejoue ensuite le sample. Un changement de trigs du sampler ne doit pas écraser la séquence originale.
- Pour une boucle avec mémoire, prévoir prélecture et plusieurs tours de stabilisation. Pour une fin de phrase, offrir une queue séparée. Définir où commence une modulation longue par rapport à la boucle.
- Si une automation vise la source gelée, signaler « rendu à actualiser ». Proposer préécoute Live ou rendu de la portion concernée. Une modulation de 32 mesures ne tient pas intégralement dans un bounce répété de quatre mesures.
- Pour l’ADC, capter d’abord l’entrée si une reconstruction reproductible est nécessaire. En l’absence de prise, signaler que le signal physique ne peut être recréé.
- Publier un nouveau rendu seulement après validation. En cas d’annulation, d’échec ou de mémoire insuffisante, garder le précédent. Si la source WAV n’a aucun historique de synthèse, conserver l’original et griser uniquement la reprise d’une construction inexistante.

## 7. Quatre banques de macros par rack

Huit potards physiques, quatre banques, 32 macros logiques par rack. Les banques restent actives ensemble. Changer d’onglet ne doit modifier aucune valeur sonore.

| Banque | Fonction | Exemple |
|---|---|---|
| A — LIFE | Microvie | Dérive très faible de position, densité ou résonance |
| B — MOTION | Mouvement rythmique et timbral | Cycle de quatre ou huit mesures, réponse aux trigs |
| C — LIVE | Performance et MIDI | Ouverture manuelle, tension, espace |
| D — ARRANGE | Courbes longues inscrites sur la timeline | Apparition d’une couleur sur 16 à 64 mesures |

Ces rôles sont des points de départ librement renommables. Le périmètre de chaque macro doit être visible, notamment source avant gel ou traitements après gel.

### Routage et combinaison

- Une macro peut viser plusieurs paramètres. Pour chaque destination, conserver instance, paramètre, unité, minimum, maximum, polarité, courbe, profondeur et lissage.
- Exemple « Érosion » — du minimum au maximum, saturation de 0 à 9 %, filtre de 3,2 à 2,1 kHz, densité granulaire de +0 à +6 %, feedback de 14 à 20 %, compensation de 0 à −0,8 dB. Valeurs illustratives à régler à l’oreille.
- Définir une base manuelle. Une courbe absolue d’arrangement prend la main sur cette base. Un verrou absolu Kinetakt est prioritaire pendant sa portée définie. Les modulations relatives s’ajoutent ensuite en unités adaptées. Borner et lisser une seule fois à la sortie.
- Ne pas autoriser deux écritures absolues concurrentes sans priorité affichée. Afficher valeur de base, valeur effective et sources de modulation. Empêcher les boucles entre macros.
- Le retour d’un geste Live vers sa courbe doit être progressif. Les modes Lecture, Touch et Écriture doivent être distincts. Aucune écriture d’automation à l’ouverture d’un projet.
- Préserver les huit macros historiques, leurs index et leurs cibles. Les nouvelles banques doivent démarrer neutres. Évaluer uniquement les routages actifs.

**Effets ponctuels.** Autoriser un mix initial nul. Ouvrir progressivement le wet sur une phrase, laisser vivre la queue, puis revenir à zéro. Si un effet est mis en veille pour économiser le CPU, anticiper sa remise en route et conserver les états nécessaires. Un mix à zéro ne garantit pas une charge DSP nulle.

## 8. Blocs de patterns et page Arranger

### 8.1. Construire, copier, varier

Un bloc représente une phrase musicale complète de 8, 10, 15 ou 16 pistes selon le projet. Il peut référencer les séquences locales, ressources audio, versions de racks, états de jeu et courbes propres à la phrase. La tranche générale du mixer reste partagée sauf choix explicite.

1. Construire A, régler le groove et figer les instruments coûteux.
2. Dupliquer A vers B. Les deux blocs partagent au départ les mêmes données immuables.
3. Dans B, changer les trigs de percussion, reprendre la nappe, déplacer une macro puis rebouncer. Seuls la nouvelle séquence, les réglages modifiés et le rendu concerné deviennent privés à B.
4. Construire C à partir de B en retirant le kick et en prolongeant les effets.
5. Créer D avec la rythmique de A et les textures de C. Autoriser la copie d’une piste entre blocs.
6. Revenir dans A et vérifier que son audio, ses paramètres et ses courbes sont intacts.

**Deux gestes distincts.** « Réutiliser » crée une occurrence liée. « Créer une variation » crée une copie indépendante à la première modification. Afficher les liens et proposer de détacher une occurrence. La suppression d’un bloc ne doit jamais effacer une ressource encore référencée par un autre bloc ou l’historique d’annulation.

### 8.2. Deux niveaux d’affichage

- **Vue blocs** — construire une succession de patterns, répéter, déplacer, raccourcir, nommer, colorer et poser des repères de section.
- **Vue pistes** — déplier le bloc sur les seize lignes, afficher formes d’onde ou trigs, étendre une boucle, scinder, déplacer, décaler le départ, créer une coupure et modifier une seule occurrence.
- **Double-clic** — ouvrir le pattern correspondant dans Kinetakt avec retour à la même position. Un autre bouton ouvre le rack de la piste.
- **Courbes** — afficher les lignes d’automation sous la piste. Distinguer les courbes locales répétées avec le clip des courbes globales traversant les blocs.
- **Édition** — grille de la mesure au pas, ajustement fin, zoom horizontal et vertical, sélection multiple, annulation, boucle de travail et lecture depuis le curseur.
- **Transitions** — choix entre poursuivre la phase, relancer et couper avec fondu. Un bloc identique répété ne doit pas réinitialiser automatiquement un LFO global, un delay ou une note tenue.

Une seule autorité pilote la lecture à un instant donné. Définir explicitement les modes Pattern, Song historique et Arranger. Convertir Song vers des occurrences liées dans une copie. Conserver l’original. Si une édition dépasse ce que Song peut représenter, prévenir avant toute conversion inverse.

### 8.3. Exemple d’arrangement à tester sur Le jour en retard

À 125 BPM en 4/4, 125 mesures donnent 500 temps, soit exactement 240 secondes. Le dernier bloc dure cinq mesures. Ne pas imposer une longueur multiple de huit.

| Mesures incluses | Intention | Travail proposé |
|---|---|---|
| 1–8 | Installer la matière | Texture, mouvement lent, première réponse du synthé |
| 9–24 | Faire entrer le corps | Kick puis basse, clap et hat réguliers |
| 25–40 | Installer le roulement | Relances courtes sur 13, réponses espacées sur 14 |
| 41–56 | Augmenter la pression | Ouvrir progressivement le grain, resserrer les accents |
| 57–72 | Pivot | Alléger le grave, dégager la nappe, laisser les queues traverser la frontière |
| 73–96 | Deuxième bloc | Retour décalé des éléments, nouvelle relation entre les percussions |
| 97–112 | Point de tension | Hausse modérée du delay, variations de vélocité et de durée |
| 113–125 | Retrait | Retirer les couches par étapes, conserver une fin naturelle |

Exercice de référence — garder le clap et le hat stables. Concentrer les variations sur 13 et 14. Dessiner une ouverture sur 32 mesures, conserver un cycle de huit mesures à l’intérieur et ajouter une dérive beaucoup plus fine. Vérifier la continuité de ces trois mouvements lors des changements de blocs.

## 9. Données, sauvegarde et compatibilité

Proposition de séparation des données à adapter au format natif.

| Objet | Contenu persistant |
|---|---|
| Projet | Version, transport, références aux ressources, pistes, patterns, arrangement, console |
| Piste | Identité stable, source, mode de lecture, point de gel, rack aval, routage et tranche |
| Instance | Type, version, paramètres réels, pages, identifiant indépendant de la position visuelle |
| Contrôle | Mode de suivi, cible ou paire de cibles, pages, liaison relative et affectations MIDI |
| Construction | Rack avant gel, macros, séquence originale, contexte de rendu et génération précédente |
| Ressource audio | Original, données nécessaires à la portabilité, tempo, bornes, canaux et identifiant de contenu |
| Pattern | Séquences par piste, variantes de construction, verrous, réglages locaux et courbes |
| Occurrence | Référence au pattern, début, durée, décalage, répétition, transition et modifications locales |
| Automation | Cible stable, portée, courbe, points, interpolation, unité et comportement au bouclage |

### Règles de persistance

- Versionner les extensions. Maintenir le lecteur des projets historiques. Ne pas ajouter directement des champs au milieu du flux binaire Kinetakt existant sans nouveau décodeur versionné.
- Conserver les identifiants de paramètres VST existants et l’ordre attendu par les anciennes sessions. Pour les instances dynamiques, étudier une surface d’automation hôte stable et des liaisons internes persistantes.
- Séparer la position graphique, l’identité de l’instance, la destination d’une automation et l’index de piste. Déplacer un module ne doit pas changer le son ciblé.
- Garder le projet portable. Dédupliquer les ressources identiques. Les buffers de préparation dérivés doivent pouvoir être régénérés. Prévoir un outil d’estimation de taille et une purge explicite des générations inutilisées.
- Restaurer dans un état temporaire, vérifier toutes les références et basculer seulement après succès. Si un module manque, garder ses données et signaler la piste concernée. Ne jamais substituer silencieusement une autre cible.
- Tester la sauvegarde, fermeture et réouverture dans MODULAR, puis dans une session hôte. Comparer les paramètres effectifs et les sons, pas uniquement la validité du fichier.

## 10. Mesurer la capacité réelle de la machine

**Question à résoudre** — Combien de pistes Live peut-on garder simultanément sur le PC i5 / 32 Go du studio, pour quel rack et quelle latence, avant de devoir figer une construction ?

### Protocole reproductible

1. Relever le modèle exact du processeur, le pilote, la carte son, la fréquence, le buffer, la version de MODULAR, le mode d’alimentation et les conditions de l’hôte. Utiliser une compilation optimisée.
2. Mesurer le silence du moteur, puis les mêmes pistes en lecture audio seule. Tester séparément les lectures natives et les sources de tempos différents.
3. Augmenter les pistes Live par paliers 1, 2, 4, 8, 12, 16 lorsque l’architecture le permet. Affiner près du seuil. Essayer 1, 2, 4, 8 et 16 voix lorsque le moteur les supporte. Distinguer voix autorisées et voix réellement actives.
4. Tester à 44,1 et 48 kHz avec buffers 64, 128, 256, 512 et 1 024. Commencer à 48 kHz / 256, puis élargir autour des configurations utiles. Comparer standalone et VST3.
5. Pour chaque famille, jouer une séquence identique, avec accords tenus, relâchements superposés, rafales et changements de patterns. Tester aussi le navigateur ouvert et les manipulations MIDI.
6. Refaire le test après gel d’une piste, puis avec deux traitements aval. Vérifier la libération réelle du calcul, la mémoire conservée, le temps de préparation et le coût de la reprise.
7. Terminer par une lecture continue de 30 minutes et des changements de tempo, déplacement du curseur, annulation et rebounce pendant la lecture.

| Scénario | Construction |
|---|---|
| A | Deux oscillateurs et un filtre |
| B | Double corps et quatre traitements |
| C | ZCR et six traitements |
| D | FM, distorsion, EQ, delay |
| E | Granulaire polyphonique avec longues queues |
| F | Deux granulaires, résonateurs et modulations |
| G | Rack complet de dix modules avec quatre banques actives |
| H | Mix hybride avec samplers, instruments gelés et plusieurs racks Live |

**Mesures** — Temps du traitement audio par bloc, médiane, 95e et 99e centiles, maximum, dépassements, pertes de buffers signalées par le pilote, charge par piste, mémoire et coût des transitions. À 48 kHz / 256, le délai disponible est d’environ 5,33 ms. Une moyenne faible peut cacher une pointe qui fait décrocher le son.

**Cible de départ à valider** — Aucun décrochage observé pendant le test, une marge de calcul en régime stable et un 99e centile sous 70 % du temps disponible. Documenter les pires pointes. Ce seuil est une proposition de travail, pas une capacité déjà démontrée.

**Console** — Afficher le coût estimé par piste dans un mode diagnostic léger. Proposer le gel des pistes les plus coûteuses. Laisser le musicien décider. Aucun passage automatique en monophonie.

### Contraintes du moteur

Préparer les graphes, les allocations, les fichiers et les rendus hors du thread audio. Préallouer les ressources nécessaires aux transitions. Publier les changements à une frontière sûre, sans verrou bloquant ni destruction lourde dans le traitement audio. Mesurer le surcoût des doubles lecteurs pendant un fondu et de la compensation de latence lors du passage Live vers Frozen.

## 11. Ordre de réalisation et critères de passage

| Lot | Travail isolé | Démonstration attendue |
|---|---|---|
| 0 | Capturer la référence actuelle, les fichiers témoins et les mesures | Rejouer les mêmes séquences avant et après chaque lot |
| 1A | Prototyper Contrôle Suite sur un seul module complexe | Accéder aux 12 paramètres avec 8 + 4, déplacer puis recharger sans perte |
| 1B | Rejouer les défauts de calage sur le lecteur actuel | Identifier séparément la source, le changement de mode et la charge CPU |
| 2 | Exposer une WAV et un bounce au même rack aval | Ajouter un filtre et un delay, puis reprendre la source sans doubler les effets |
| 3 | Isoler deux racks Live et instrumenter le coût | Deux instruments polyphoniques indépendants, gel de l’un sans interruption de l’autre |
| 4 | Généraliser identités, quatre banques et liaisons A/B | Automatiser un paramètre caché sans dépendre de la page affichée |
| 5 | Créer les variations de patterns et le partage des ressources | Rebouncer B, retrouver A intact, sauvegarder et rouvrir |
| 6 | Construire la vue blocs et l’import Song | Convertir un projet de quatre minutes et retrouver ses entrées et sorties |
| 7 | Déplier les pistes et éditer les courbes globales | Une automation de 32 mesures traverse quatre blocs sans redémarrage |
| 8 | Étendre les rendus différés et valider sur le PC du studio | Contrôle d’écoute, performances, compatibilité Windows et rapport de limites |

Les lots 1A et 1B peuvent être étudiés indépendamment. Définir les identités et la stratégie de migration dès le lot 0, avant de figer les nouveaux formats.

## 12. Recette de non-régression

| Cas | Manipulation | Résultat à vérifier |
|---|---|---|
| C01 | Trois Contrôles sur une page de 18 puis 20 potards | 8 + 8 + 2 puis 8 + 8 + 4, sans doublons |
| C02 | Module de 12 paramètres dont 8 visibles dans un ordre personnalisé | Les quatre paramètres absents apparaissent sur Suite |
| C03 | Deux résonateurs puis déplacement, duplication et suppression | A/B indépendants, liaison volontaire, cible manquante signalée |
| C04 | Ajouter et retirer un panneau sans tourner de potard | Même rendu pour une source déterministe, aucune seconde voix DSP |
| C05 | Changer de banque et de page pendant une modulation MIDI | Aucun saut de valeur, aucune réaffectation involontaire |
| S01 | Rejouer le fichier original 6 puis sa version recalée | Mesurer H vers I, raccords de basse, enveloppes, attaques, décalage et charge |
| S02 | Alterner les quatre modes, relâcher et redéclencher | Respect de la grille, des silences intentionnels et des fins de note |
| S03 | Tester 100, 120, 125, 130, 140 et 160 BPM avec sources mixtes | Pas de dérive cumulée, comparaison du timbre et des transitoires |
| B01 | Geler une nappe polyphonique, ajouter deux effets, reprendre et rebouncer | Texture conservée selon le mode de rendu, effets appliqués une seule fois |
| B02 | Annuler le rendu, simuler un fichier absent ou une allocation impossible | Dernier état valide récupérable et message précis |
| P01 | Dupliquer un bloc puis éditer sa séquence, ses macros et sa source | L’original reste intact, seules les ressources modifiées sont dupliquées |
| A01 | Lire les 125 mesures à 125 BPM depuis le début et depuis un repère | 500 temps, 240 s hors queues, bonne phase des courbes et des lectures |
| A02 | Réouvrir la V08 puis enregistrer sous un nouveau nom | Clap et hat réguliers, variations 13/14, sept constructions récupérables, mix préservé |
| A03 | Revenir en arrière dans un morceau avec delays et granulaires | Politique de prélecture documentée, pas de notes bloquées ni de reprise aléatoire |
| CPU01 | Passer progressivement de Live à Frozen avec la même polyphonie | Coût mesuré en baisse, aucun changement de qualité imposé |

À chaque campagne, conserver les références, les paramètres du banc, une comparaison à niveau équivalent et une validation à l’oreille. Un écart faible sur un échantillon précis ne prouve pas l’absence d’artefacts autour de cet instant. Contrôler aussi les fenêtres voisines et la stabilité du groove sur la durée.

## 13. Premier prototype conseillé

Choisir un module qui expose réellement plus de huit paramètres. Conserver ses huit commandes historiques, ajouter un panneau Suite, le déplacer et automatiser l’une de ses commandes cachées. Sauvegarder, fermer, rouvrir, puis supprimer le panneau. Le réglage et l’automation doivent rester sur le module.

En parallèle, choisir une seule piste audio avec une WAV, lui ajouter un filtre et un delay après le sampler, puis reproduire l’essai sur une nappe gelée. Faire évoluer le mix du delay de zéro à une valeur légère sur huit mesures et revenir à zéro. Vérifier que la queue reste naturelle et que le rack source demeure récupérable.

**Résultat attendu du premier échange de développement** — Une carte des dépendances réelles, un choix d’identité persistante, une proposition de migration, les mesures initiales et la liste des fichiers touchés par le premier prototype. Le chantier complet pourra ensuite avancer par lots testables sans compromettre les morceaux existants.
