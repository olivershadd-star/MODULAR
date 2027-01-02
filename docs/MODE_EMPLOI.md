# Modular 1.18.0 — Mode d'emploi

## La Vie du moteur (1.18.0)

Le bouton **Vie**, sous le logo, dose une seule chose : les imperfections du moteur. Ce n'est pas une
modulation. En montant, tout arrive ensemble :

- chaque voix a ses petits défauts d'accord, d'enveloppe et de niveau, toujours les mêmes, comme les
  cartes d'un vieux synthé ; les notes passent d'une carte à l'autre ;
- le moteur **chauffe** : plus il joue, plus il s'écarte, lentement, et il s'en souvient d'une note à
  l'autre ;
- l'alimentation **fléchit** quand le son est fort ;
- le mélange des oscillateurs et l'ampli **résistent** : plus le son est fort, plus il plie ;
- un **souffle** très bas naît avant le mélange et traverse tout.

**À 0 %**, le moteur est propre, exactement comme avant. **Vers 35 %** (le départ d'un nouveau son), on ne
l'entend pas : on le sent quand on laisse tourner. **À 100 %**, c'est une vieille machine fatiguée.

**Ce que la Vie ne fait pas.** Elle ne déplace aucun réglage des briques. Elle agit sur les oscillateurs, et
sur la wave quand elle joue avec eux ; pas encore sur ZCR, ni sur la wave seule.

**Pour juger** : laisser tourner la même boucle plusieurs minutes à 0 %, puis à 35 %, au même volume.

**Anciens projets.** La Vie du moteur y est à zéro. Si l'ancienne Vie y était allumée, la hauteur vit comme
avant, mais les réglages des briques ne flottent plus. Ses réglages restent dans la page **Vie**, sous
« Ancienne vie ». La molette réglée sur Vie ouvre la Vie du moteur.

## Arrangeur : montage des blocs (1.17.5, premier volet)

**Var. > Arrangeur / montage des blocs** ouvre la nouvelle page. **Rack** revient
au travail du son ; les boutons Live A/B ramènent aussi au rack correspondant.
Le montage reste dans le projet, indépendamment de la variante actuellement ouverte.

Le montage est construit et sauvegardé depuis la 1.17.5. Depuis la 1.17.7,
**Préparer l'écoute** permet aussi de l'écouter : voir ci-dessous. Ouvrir la page
ne change pas à lui seul le transport Pattern / Song ni le son.

Choisissez une variante et un pattern A à P, puis **Ajouter**. Le bloc apparaît
après la sélection, ou à la fin si rien n'est sélectionné. Choisissez son nom,
sa longueur, ses répétitions et sa couleur, puis **Appliquer au bloc**. Les mêmes
sélecteurs permettent de changer la variante et le pattern du bloc sélectionné.

La longueur est en pas : **16 pas = une mesure en 4/4**. 80 pas font cinq mesures ;
il n'est pas nécessaire de faire des groupes de huit. Le départ affiché est une
position en mesures à partir de 1. La longueur totale inclut les répétitions.
Un pattern dont la longueur globale est INF donne au départ un bloc de 16 pas,
comme un cycle du Song existant ; cette longueur reste modifiable.

**Monter / Descendre** ou le glisser-déposer changent l'ordre. **Réutiliser**
crée une autre occurrence liée à la même variante et au même pattern. Modifier
ensuite la construction de cette variante affecte ses occurrences liées.
Les noms, couleurs, longueurs et répétitions restent propres à chaque occurrence.

**Créer variation** prépare une variante indépendante pour le bloc sélectionné,
sans changer le rack actuellement ouvert. Si la variante source est celle en cours,
arrêtez la lecture et terminez le bounce avant de la copier. La limite existante
est de seize variantes. **Ouvrir la variante**, à l'arrêt, rappelle sa construction
et sélectionne son pattern pour l'édition ; cela ne démarre pas la lecture.

**Copier le Song** remplace le montage par une copie de l'ordre et des répétitions
du Song de la variante choisie. Une confirmation protège le montage existant.
Le Song original est conservé et les changements ultérieurs de son ordre ne
réécrivent pas le montage. Les blocs importés restent liés à leurs variantes/patterns.
Aucune conversion inverse vers Song n'est effectuée.

**Annuler / Refaire** portent sur les 32 dernières modifications du montage.
Supprimer un bloc ne supprime pas sa variante ni ses fichiers. Une variante créée
par détachement reste disponible après annulation, pour que Refaire puisse la
retrouver. L'historique n'est pas conservé après fermeture du projet.
Les presets instruments et les constructions de bounce n'embarquent pas le montage.
Pensez à sauvegarder le projet complet avant de quitter.


## Écoute préparée de l'arrangement (1.17.7)

Arrêtez le séquenceur, le bounce et la lecture de l'hôte. Dans l'Arrangeur,
**Préparer l'écoute** capture les variantes référencées et le mix actuel des pistes,
puis calcule le montage en arrière-plan avec le moteur Modular. Le calcul peut
prendre du temps ; sa progression est affichée et **Annuler calcul** l'interrompt.
Les sources en direct sont silencieuses pendant ce calcul. Le rack ouvert, ses
réglages et le projet original ne sont pas remplacés par les variantes calculées.

**Lire tout** part du début. Sélectionnez une ligne puis **Depuis le bloc** pour
partir de son début jusqu'à la fin du montage. **Boucler** répète tout le montage
avec Lire tout, ou uniquement le bloc choisi avec Depuis le bloc. **Stop** termine
par un fondu court. Arrêtez la lecture avant de changer de point de départ.
Un cadre doré repère le bloc joué ; le compteur indique position, durée et tempo.

La longueur du bloc détermine le cycle du pattern préparé et ses répétitions.
Deux blocs contigus de même variante, pattern et longueur prolongent le même
moteur : les effets et les modulations ne sont pas réinitialisés à cette frontière.
Un changement de pattern relance sa séquence. Un changement de variante relance
sa construction, avec un raccord de 5 ms ; les longues queues ne traversent pas
encore cette transition. Le début, l'arrêt et la boucle ont un fondu de 5 ms.

**Cette écoute est figée, à tempo fixe.** Sources, automations locales, effets,
EQ, panoramiques et niveaux des pistes sont calculés au moment de Préparer.
Le gain, l'EQ, la compression et le limiteur du **master restent en direct**.
Si vous modifiez le son, les niveaux des pistes ou le tempo, préparez à nouveau
pour entendre ces changements. Le tempo affiché est celui du rendu, pas celui
d'un éventuel réglage ultérieur. Il ne s'agit pas encore d'une timeline multipiste
modifiable pendant la lecture. Le mode Song d'origine reste disponible séparément.

Une modification musicale du montage invalide son ancienne écoute ; renommer,
recolorer ou sélectionner une ligne ne nécessite pas de nouveau calcul. Changer
la fréquence audio invalide aussi le rendu. Le cache audio n'est pas enregistré
dans le projet : après réouverture, utilisez Préparer. Le montage reste sauvegardé.

Limites de ce premier lecteur : **10 minutes et 256 Mio de rendu stéréo**, selon
la première limite atteinte, plus les moteurs et leurs sources. Les instantanés
des sources sont limités à 128 Mio cumulés. Par exemple, quatre minutes à 48 kHz
occupent environ 88 Mio pour le rendu seul. La lecture ne calcule ensuite que
le rendu et le master ; les racks lourds ont été calculés avant lecture.
Les changements suivent les frontières absolues en échantillons, sans cumul
d'arrondis entre les blocs. La lecture préparée ne suit pas le transport de l'hôte ;
si le transport externe ou le séquenceur normal démarre, elle s'arrête.


## Copier une piste entre variantes (1.17.3)

Arretez le sequenceur et la lecture de l'hote. Dans la variante de destination,
ouvrez **Var. > Copier une piste depuis**, choisissez la variante source puis
la piste. Seules les pistes contenant de l'audio sont proposees. La copie utilise
le meme numero de piste : piste 1 vers piste 1, jusqu'a la piste 15. Une confirmation
est demandee avant de remplacer une piste contenant deja de l'audio.

La copie reprend le fichier, son nom, sa duree musicale, son decalage, ses reglages
de lecture et sa construction de bounce si elle existe. Pour la piste 1, elle
reprend aussi son rack aval. **Reprendre**, retoucher puis **Rebouncer** reste
possible ; la variante source conserve son ancien audio et sa construction.

La sequence copiee est celle du pattern selectionne dans la variante source ;
elle remplace uniquement cette piste dans le pattern selectionne a destination.
Notes, micro-timing, conditions, verrous, LFO de piste et reglages du sample sont
conserves. Les verrous de scene visant cette piste sont copies par numero de scene.
Les autres patterns, pistes, sequences de synthese et racks Live restent en place.
La console, le mastering, le tempo, le swing, la longueur globale du pattern et
les choix globaux de scenes restent ceux de la destination : ils peuvent donc donner une interpretation differente.

Une source sequencee exige Kinetakt deja actif a destination. La copie ne bascule
pas automatiquement tout le projet vers un autre mode de sequenceur. Une boucle
libre provenant d'une variante sans Kinetakt reste en lecture Continue dans la
copie, meme si Kinetakt est actif a destination.

La copie est refusee pendant la lecture, un bounce ou la reprise en cours de cette
meme piste. Repassez cette piste en lecture audio ou terminez son rebounce avant
de la remplacer. Une scene qui manquerait de place pour les verrous fait refuser
la copie entiere ; les donnees ne sont pas tronquees. Pensez a sauvegarder le projet.


## Variantes independantes (1.17.2)

Le bouton **Var. 1 / 16** dans la barre du haut ouvre les variantes du projet.
Arretez le sequenceur et la lecture d'Ableton, puis choisissez **Creer une variation
independante**. Vous travaillez maintenant dans la copie ; l'original reste dans
la liste. Vous pouvez renommer la variante courante (40 caracteres maximum).

La variante conserve les deux racks Live, les sources embarquees, les reglages,
les quatre banques de macros et leurs courbes, les sequences, les boucles et leurs
constructions de bounce. Modifiez la copie et rebouncez normalement. Le meme menu
permet de retrouver l'original, puis de revenir a la copie avec ses retouches.
Les changements sont retenus au changement de variante et lors de la sauvegarde
du projet. Pensez a sauvegarder le projet sur disque avant de quitter.

La console est commune : niveaux, panoramiques, mute/solo de la console, gain/EQ
et mastering gardent leurs valeurs courantes au rappel d'une variante. Les
reglages internes des modules, y compris leurs sorties, restent propres a chaque
variante. Les controles de lecture des boucles et leurs regions sont aussi locaux.

Les variantes inactives ne font pas tourner leurs moteurs audio. Elles occupent
de la memoire pour leurs reglages et leurs fichiers : les chaines audio identiques
sont partagees entre variantes et stockees dans une table commune. Le fichier
conserve aussi l'etat courant historique pour la compatibilite. La limite existante
de chargement d'un projet reste 320 Mio ; la taille peut augmenter avec les nouveaux
rendus. Un preset instrument n'embarque pas les variantes du projet.

Le rappel recharge les lecteurs a l'arret : relachez les touches avant de le lancer.
Ce premier volet ne fait pas encore l'enchainement des variantes pendant la lecture,
les occurrences liees ni l'arrangeur. Il ne faut pas confondre les variantes 1-16
avec les racks Live A/B, les memoires A/B des modules ou les patterns Kinetakt.


## Contrôles, banques et mémoires de module (1.17.1)

**Quatre banques par rack Live.** Le menu en haut des macros choisit A (1–8),
B (9–16), C (17–24) ou D (25–32). Les quatre banques travaillent ensemble : le menu
change uniquement les huit potards visibles et la banque commandée par MIDI.
Double-cliquez le nom LIFE, MOTION, LIVE ou ARRANGE pour le renommer.
Chaque macro garde ses réglages, son LFO, son dessin et son geste REC propres.
L'éditeur de dessin ouvre les huit macros de la banque concernée ; son annulation
reste indépendante pour chaque macro.

**MIDI.** Les CC appris s'appliquent à la banque choisie du rack concerné. Au changement
de banque, rejoignez la valeur affichée avec votre potard pour prendre la main :
il ne fait plus sauter la valeur dès son premier mouvement. Les huit macros historiques
conservent leur comportement initial tant qu'on ne change pas de banque. Live B
continue à recevoir le canal 2 quand il est actif. Les verrous Kinétakt continuent
à commander les huit macros historiques, même si une autre banque est affichée.

**Une cible claire.** Une macro vise un paramètre d'une instance ou du châssis.
Les réglages avancés, notamment le deuxième corps, les fréquences d'EQ ou le balayage
du grain, peuvent maintenant être ciblés. Les banques nouvelles n'écrasent pas
silencieusement un autre contrôleur absolu du même paramètre : la première banque
prioritaire A, puis B, C, D est conservée ; le conflit est indiqué. Les anciens
routages multiples de la banque A gardent leur priorité historique.

**Contrôle Suite.** Dans un module Contrôle 1/2, ouvrez « ... », choisissez Suite puis
l'instance à compléter. Les commandes déjà visibles sur l'original sont retirées de
la Suite. Un deuxième Contrôle prend la page suivante. Les modes Écran restent disponibles.
Selon l'algorithme, certaines commandes restent en sommeil. Quand la page n'a plus de
commandes supplémentaires, le panneau le signale.

**Identité.** Déplacer un module conserve ses cibles. Supprimer ou remplacer l'instance,
même en revenant au même type par automation, invalide ses anciennes liaisons. La macro
signale « Cible absente » ; ouvrez ses détails et utilisez « Relier à cette instance »
pour confirmer une nouvelle destination. La Suite dispose de sa propre commande Relier.

**A/B dans un module.** Les petits boutons A et B de son en-tête comparent deux jeux de
réglages de ce module. Ils sont distincts des deux racks Live et des deux oscillateurs.
Au premier usage, les deux mémoires partent des réglages actuels. Choisissez B,
modifiez le module, puis revenez à A pour comparer. Dans « ... », A→B et B→A copient
les réglages. Aucun deuxième traitement DSP n'est créé. Les macros continuent à agir
sur les paramètres courants ; elles peuvent donc prendre le dessus sur un réglage
comparé. Les réglages dormants sont conservés dans les deux mémoires.

Un projet, un preset instrument et un bounce gardent les quatre banques, les liens
et les mémoires A/B. Une recette de module copie ses deux mémoires vers une nouvelle
instance indépendante. Les fichiers anciens chargent leurs huit macros en banque A,
avec les trois autres banques non assignées. L'arrangeur et les routages multicibles
ou relatifs ne sont pas ajoutés par cette livraison.


## Deux racks Live A/B (1.17.0)

Les boutons **Live A / Live B** en haut choisissent le rack que vous éditez.
Changer de vue ne change pas le son ni les voix tenues. **B actif** autorise
le deuxième moteur. Chaque rack a sa source et sa polyphonie : 8 voix autorisées
sur A et 8 sur B peuvent donc faire travailler jusqu'à 16 voix au total.

Choisissez une source Wave, Oscillateurs ou ZCR dans chaque rack, puis ses modules.
Le séquenceur 16 pas de B possède ses notes et vélocités ; Play et le tempo sont
communs. Kinétakt commande toujours A et les pistes audio.
Activez B avant d'envoyer ses notes : une première activation automatisée depuis
l'hôte attend la préparation du moteur hors du calcul audio. Avec B actif, un clavier
sur le canal MIDI 2 joue B ; les autres canaux jouent A. B coupé, A reçoit les
canaux habituels. Les macros et leurs CC sont séparés de la même façon.

Les deux petits curseurs de la barre règlent le niveau en dB et le panoramique
**de B**. La tranche Synthé existante règle A ; la console audio et le master
restent communs. Vérifiez le niveau cumulé lorsque les deux moteurs jouent.

Pour libérer du calcul, choisissez A ou B, la durée en mesures, puis **Figer le
rack**. Lancez Play s'il est arrêté. À la fin du bounce réussi, ce rack est coupé
et son audio rejoint une piste libre. L'autre rack continue à jouer. Une annulation
laisse le moteur actif. Les boutons de reprise de la piste rappellent la construction
dans son moteur d'origine ; Rebouncer remplace l'audio de cette même piste.

Enregistrez un projet complet pour conserver les deux racks et les pistes audio.
Un preset instrument chargé depuis A ne remplace pas B, et inversement.
Les buffers du moteur figé restent en RAM ; son calcul de voix s'arrête.
Avant d'envisager davantage de moteurs, comparez le CSV CPU/mémoire fourni
avec le comportement sur votre PC. [Protocole et limites](VALIDATION_LIVE_3.md).


## Rack aval — piste 1 (prototype 1.16.14)

Charger une WAV ou créer un bounce dans la **piste audio 1**, puis cliquer sur
**Rack**, à côté d'Éditer. Activer **Rack ON**. Le premier bloc propose Vide,
Filtre ou Saturation avec huit emplacements de potards. Le second reprend le
**FX Rack** et ses effets A/B ; les trois points donnent les réglages supplémentaires.
Les deux blocs restent indépendants du rack de construction du synthé.

**FX > Traitement** inverse les deux blocs. Dans le FX Rack, **B > A** inverse
les effets internes. Les commandes ON permettent leurs bypass séparés. Le flux
passe par ces traitements, puis le gain/EQ/panoramique/fader de la piste et le master.
Un delay peut finir sa queue après une note du sampler.

Sur un bounce, **Reprendre** rappelle sa construction dans le synthé : sa lecture
WAV est remplacée par cette source vivante, qui traverse le même rack aval.
La préécoute suit donc la console de la **piste 1** et le niveau général des boucles,
et non la tranche synthé. **Audio** revient au fichier précédent. **Rebouncer**
recalcule seulement la construction avant le point de gel ; les traitements aval
restent actifs et ne sont pas imprimés une seconde fois. Annuler conserve le fichier
et sa construction précédents.

Les réglages aval sont sauvés dans la création complète. Charger un preset instrument
ou reprendre une construction ne les écrase pas. Le rack est éteint dans les anciens
projets. Ce premier prototype concerne uniquement la piste 1 : pas encore de rack
universel sur chaque piste, de consolidation des effets dans un nouveau WAV, ni de
banques de macros propres aux pistes audio. Les nouveaux paramètres sont automatisables
par l'hôte VST.

## Raccords du sampler (1.16.13)

Les modes **Redéclenchement** et **Tenue** utilisent maintenant un fondu de 2 ms
entre deux lectures vivantes. Si les verrous d'un pas changent le début, la fin,
la hauteur ou l'enveloppe juste avant la note, la sortie précédente conserve ses
propres réglages pendant sa courte extinction. La nouvelle note démarre avec
les nouveaux réglages. Le fondu reste stéréo.

Les retriggers très rapprochés ne multiplient pas les lecteurs : deux au maximum
par piste, uniquement pendant la transition. Le mixeur et l'EQ restent communs.
Les transitions sont effacées à l'arrêt du séquenceur, au reset ou au remplacement
d'un sample. La lecture **Continue** et le mode **Auto** conservent leur chemin de
lecture ; aucune nouvelle option ne modifie les anciens projets.

Cette correction vise les raccords du lecteur, pas les discontinuités déjà présentes
dans un fichier, ni toutes les transitions de l'arrangeur. Les cas historiques
6.anksres et V08 restent à vérifier avec leurs WAV. Les mesures CPU de CI ou de
conteneur ne remplacent pas le test sur l'ordinateur du studio.

## Contrôle Suite du Granulaire (1.16.12)

Placer un module **Contrôle 1** ou **Contrôle 2** après un Granulaire. Son bouton
**Écran / Suite**, ou **...**, ouvre le choix du mode. Choisir **Suite : Granulaire #1** pour la cible précédente proposée,
ou **Relier : Granulaire #1** pour une cible précise. Le prototype
complète uniquement le Granulaire ; les autres familles suivront après validation.

En Live / Nuage / Sync, la Suite affiche Douceur, Vitesse parcours et Fenêtre,
qui commandent directement les paramètres du granulaire. Ses huit réglages de
première ligne restent sur le module principal. Aucune valeur ni moteur audio
n'est dupliqué. Le mode Classique ne présente pas les réglages modernes inactifs ;
ils reviennent lorsqu'on réactive Live, Nuage ou Sync.

La ligne affiche la cible et la page Suite. Déplacer les modules conserve la cible.
La supprimer ou remplacer son type laisse la Suite vide : **Relier** dans le menu
permet de choisir la nouvelle cible. Les liaisons suivent les projets, presets
instrument, recettes de chaîne et états de bounce. Copier une Suite par recette
module dans le même rack propose la page complémentaire suivante. Une copie isolée
dans un autre rack reste à relier si son instance cible n'existe pas.

Une deuxième Suite prend les réglages complémentaires suivants, sans répétition.
Le granulaire actuel n'a que trois réglages complémentaires : la seconde page est
donc vide. Revenir à **Suivre l'écran (historique)** retrouve le fonctionnement
Contrôle 1 / 2 habituel. Aucun nouveau paramètre VST n'est ajouté.

## Console, sequenceur et edition des boucles (1.16.11)

### Console

**Mixage** ouvre les quinze pistes audio, le synthe et le master. Chaque tranche
possede un gain **Entree** (-24 a +24 dB), trois bandes **Grave** (plateau 120 Hz),
**Medium** (cloche 1 kHz), **Aigu** (plateau 6 kHz), puis son fader de sortie. Les
bandes vont de -12 a +12 dB. Double-clic : retour a 0. Le panoramique, M et S restent
sur les tranches audio et synthe ; le master conserve aussi sa compression/limiteur.

Les vumetres affichent les deux canaux apres volume/pan, en dBFS, avec graduations,
maintien des cretes et indication CLIP. Cliquer sur un vumetre efface son maintien et
son voyant. La graduation du vumetre mesure le signal ; le fader regle un gain en dB.
Baisser Entree ou les boosts EQ si une tranche sature ; le limiteur master ne remplace
pas une bonne reserve de niveau. Les valeurs d'entree/EQ sont sauvegardees et
exposees a l'automation. A zero, le nouveau traitement laisse passer les echantillons
sans modification. Les transitions sont lissees, les coefficients calcules seulement
lorsque les reglages changent. L'EQ n'est pas multipliee par les voix de synthese.

Le bounce du synthe reste pris **avant la console et le mastering**. Les corrections
de console restent donc editables sur les pistes audio ; elles ne sont pas gravees
dans la source ou le rack lors d'un bounce. Reprendre conserve le mixage courant.

### Jouer une boucle depuis le sequenceur

Sur une piste chargee, cliquer **Editer** (ou double-cliquer son nom dans la console) :
le sequenceur s'ouvre sur cette piste et
sa forme d'onde. Le fichier est celui de l'accompagnement, sans duplication. Le
selecteur du bandeau propose :

- **Auto (ancien)** : fonctionnement historique ; libre si aucun pas, pilote par les pas sinon.
- **Continue** : la boucle reste libre ; les notes ne la redemarrent pas.
- **Redeclenchement** : silence en l'absence de declenchement ; chaque pas relance la region choisie,
  remplace la lecture precedente et ignore la fin de note.
- **Tenue** : chaque note lance la region et sa fin relache la lecture selon l'enveloppe.

**Sync tempo** adapte la lecture au tempo en conservant la hauteur ; desactive,
la region se lit comme un sample one-shot. Dans les nouveaux modes, une region plus
courte garde le debit du fichier synchronise : elle n'est pas etiree sur la duree
de la boucle entiere. Le mode Auto garde l'ancien comportement.
Les notes peuvent regler la hauteur,
la velocite et la duree ; les locks peuvent changer la region a chaque pas. Les
redemarrages des nouveaux modes disposent d'un fondu court pour eviter une rupture brutale. La lecture
reste monophonique pour chaque piste audio : les coups ne multiplient pas les moteurs.

### Debut et fin dans la forme d'onde

Sur la page source : clic/glisser gauche = **debut**, clic droit/glisser ou Maj = **fin**.
Sans pas selectionne, cela regle la region de la piste. Selectionner des pas par
clic droit sur la grille puis agir sur l'onde pose des locks START/END sur ces pas :
on peut rejouer des fragments differents du meme fichier. Les potards de source
restent disponibles pour les reglages fins. Le WAV original n'est jamais decoupe
ni reecrit. Les reglages et les modes sont conserves avec la creation complete.

Le panneau du sequenceur reprend les fonds anthracite, rouge, ambre et blanc casse
de Modular ; sa mecanique de sequencage reste celle de Kinetakt.


## Bounces rééditables (1.16.10)

Un nouveau bounce associe son audio à une sauvegarde de construction : WAV source
embarquée ou oscillateurs/ZCR, réglages et ordre des dix modules, macros, LFO,
courbes dessinées, gestes enregistrés, polyphonie et motif du synthé. Il conserve
les paramètres à l'armement : évitez de modifier le rack ou la source pendant la
capture. Les gestes déjà enregistrés et les dessins sont conservés ; les notes
MIDI externes jouées en direct ne deviennent pas automatiquement une séquence.

Sur une piste bouncée, **Reprendre** demande confirmation avant de remplacer le
rack courant : sauvegardez ou bouncez d'abord votre travail. Le rappel ne recharge
pas le projet entier : les autres fichiers audio, leurs séquences, la console,
le master et le tempo actuel sont conservés. Le motif actif du synthé est repris,
y compris les 64 pas, micro-timing, locks, LFO et contexte de scènes Kinétakt.
Il est placé dans le pattern actuellement sélectionné ; les autres pistes de ce
pattern ne sont pas remplacées. Le Song global reste celui du projet courant.
Le tempo du premier bounce est mémorisé mais n'est pas imposé aux autres pistes.

Pendant les retouches, l'ancien audio de cette piste est suspendu sans changer son
bouton Mute ; le synthé joue la construction. **Rebouncer**, sur cette même ligne,
capture la longueur initiale, au tempo actuel, puis remplace l'audio et l'état sur
place. Les volumes, panoramiques et commandes de piste restent inchangés. Après
réussite, le synthé est coupé et la piste reprend sa lecture selon ses commandes.
**Audio** abandonne l'écoute du rack et revient au dernier audio conservé ; le rack
reste réglé, mais ses retouches n'ont pas remplacé l'état de la piste.

Une annulation, un STOP, un changement de tempo pendant la capture ou une erreur
conserve l'ancien audio et sa dernière construction. La création complète embarque
les états avec leurs sources : aucun fichier externe à retrouver. Cela augmente
la taille du projet, notamment si plusieurs bounces utilisent de longs WAV source,
mais ne laisse tourner aucun moteur supplémentaire. Ce sont des réglages et des
médias sauvegardés, pas une capture de la mémoire instantanée des grains/delays.

**Compatibilité** : les boucles importées et les anciens bounces n'ont pas d'état
récupérable ; Reprendre est grisé. Remplacer ou supprimer une boucle retire l'état
associé à cette piste. Un preset d'instrument ne contient pas la bibliothèque des
bounces : utilisez la création complète pour garder l'ensemble des pistes/états.


## MODULAR M+ pour la Maschine+ (1.16.9)

Une édition **MODULAR M+** pour la Maschine+ (système 2.4.0) : plugin Linux sans fenêtre, 64 potards nommés en
8 pages, son de départ oscillateurs → Double corps → Granulaire. Installation, pages et limites :
[MASCHINE_PLUS.md](MASCHINE_PLUS.md).

## Source ZCR — moteur RMC7 (1.16.8)

**Wave**, **Oscillateurs** et **ZCR** sont trois choix de source exclusifs. ZCR est le
moteur de synthèse TONE d'ANKS Labs / RMC7, indépendant des oscillateurs de Modular.
Sa sortie alimente le rack existant ; le séquenceur, le MIDI, les macros, le bounce
et le mixage restent ceux de Modular. Aucun séquenceur ni MFX de la RMC7 n'est ajouté.

Cliquer **ZCR**, dans les menus de l'écran A. L'écran A affiche le preset courant
et sa famille ; l'écran B liste **les 200 presets**, dans l'ordre de la banque RMC7 :
DARK BASS, INDUS, DRONE, METAL, DIST LEAD, FM DARK, ATMOS et ORGANIC (25 sons chacun).
Cliquer un nom, ou parcourir la liste à la molette, sélectionne ce son. La ligne
Preset ZCR à gauche se règle avec les flèches. Le séquenceur ou le clavier MIDI joue
le son choisi, comme pour les autres sources. Le choix n'enclenche pas de note tout seul.

Les recettes de synthèse sont conservées : partiels, sources, filtres, enveloppes,
modulations et unison. Les presets qui utilisaient un MFX dans la RMC7 sont disponibles
ici **sans ce MFX** ; leur rendu peut donc différer. Il n'y a pas de sélection artistique
ni de réduction de la banque. Les effets se travaillent dans le rack de Modular.
La polyphonie de Modular règle les notes simultanées ; l'unison d'un preset peut
multiplier les oscillateurs nécessaires à chaque note et accroître le coût CPU.

Cliquer **Oscillateurs** remplace ZCR par A/B. Importer ou choisir une Wave chargée
remplace ZCR par cette Wave. Le fichier WAV et les réglages d'oscillateurs sont conservés
pendant l'utilisation de ZCR. Sans Wave chargée, ouvrir Wave laisse la source courante
active, conformément au comportement existant. Play osc. revient aux oscillateurs.
Le bounce enregistre ZCR après les modules et macros ; Figer enregistre sa source seule.

Les paramètres ZCR sont ajoutés après les paramètres existants. Une création complète
ou un preset d'instrument conserve le choix et le numéro du preset. Les anciens projets
sans ZCR ne l'activent pas. Les six sons TONE historiques gardent leurs identifiants.
Ce moteur est une création indépendante d'ANKS Labs ; ce n'est pas le ZEN-Core de Roland.


## Compression et limiteur du master (1.16.7)

Dans **Voix & Master**, les pages **Comp** et **Lim** sont maintenant actives.
Elles traitent ensemble les canaux gauche et droit pour conserver l'image stéréo.
Le chemin est : synthé et pistes audio → console et volume master → gain d'entrée
mastering → compression → limiteur → sortie. La pré-écoute passe aussi dans cette sortie.
Il s'agit d'un seul traitement global, pas d'un traitement par voix polyphonique.

Les deux effets sont **éteints par défaut**. **Bypass mastering = On** contourne le gain
d'entrée et les deux effets. Les interrupteurs sont lissés pour éviter les ruptures.
Les anciens projets sans ces réglages gardent leur fonctionnement initial. Une création
complète enregistre le mastering ; charger un preset d'instrument ne le remplace pas.
Les réglages sont automatisables dans l'hôte.

**Protection simple** : ouvrir Lim, mettre Bypass mastering sur Off et Limiteur actif
sur On. Commencer avec un plafond de **−1 dBFS**, une entrée à **0 dB** et un relâchement
à **100 ms**. La réduction indique de combien les crêtes sont atténuées. Une forte réduction
permanente invite à baisser les pistes, plutôt qu'à pousser davantage le limiteur.
Il protège les crêtes des échantillons, sans latence ajoutée ; ce n'est pas un limiteur
true-peak avec suréchantillonnage et il ne répare pas une distorsion déjà présente en amont.
Un relâchement trop court peut modifier les basses et une limitation forte peut s'entendre.

**Compression** : activer Compression active dans Comp. Le seuil détermine à partir de
quel niveau elle agit ; le ratio dose la réduction. L'attaque laisse passer plus ou moins
les transitoires, le relâchement règle le retour au gain normal, et le coude doux adoucit
l'entrée en compression. Compensation remonte le niveau, sans réglage automatique.
Dose compression permet le mélange parallèle (0 % = signal sec, 100 % = compressé).
Le coupe-bas du détecteur empêche les graves de trop commander la compression ; il
ne coupe pas les graves du son. À 0 Hz il est désactivé. Pour démarrer : seuil −18 dB,
ratio 3:1, attaque 10 ms, relâchement 150 ms, coude 6 dB, compensation 0 dB.

Les mesures sont des **crêtes et réductions de gain**, pas des LUFS. Elles retombent
progressivement à l'écran. Les lignes supplémentaires défilent à la molette ; Maj permet
les changements fins. La page Voix conserve polyphonie, voix actives et volume master,
et donne accès au gain d'entrée et au bypass général. Le rouge signale la saturation de
sortie ; une réduction du limiteur n'est pas en elle-même une saturation.

Le **bounce du synthé** reste enregistré après les modules et macros, mais **avant la
console et le mastering**, sans les pistes d'accompagnement. Il n'imprime donc pas ces
deux effets globaux : à sa lecture, la piste passe dans le même master que les autres.
Les pages **Bande** et **Chorus** du master sont indiquées « Réservé / non actif ».
Elles ne traitent pas le son ; les modules du rack portant ces noms sont indépendants.

## Deux écrans, douze menus communs (1.16.6)

Les deux barres restent visibles en permanence. Barre A : Bibliothèque, Wave,
Bounce, Presets, Atelier, Oscillateurs. Barre B : Mélange, Enveloppe, Niveaux,
Hauteur, Vie, Figer. Un menu de n'importe quelle barre affiche son début sur A et
sa suite sur B. Si un seul écran suffit, B reste vide ; il ne garde pas une ancienne page.
La séparation et les douze choix restent fixes, même pendant l'affichage d'une page double.
Les modules Contrôle suivent les réglages réellement affichés sur leur écran.

Bibliothèque affiche les banques et les dossiers à gauche, leur contenu à droite.
Charger un WAV par clic (ou OK) en fait la source du synthé ; une nouvelle activation
du même fichier le retire. Les dossiers de loops, one-shots et autres banques restent
des bibliothèques de fichiers de l'utilisateur. Ajouter une bibliothèque permet d'en
choisir une autre sur le disque. Les réglages du WAV occupent Wave : début, fin,
boucle, reverse, stéréo, fondus et gain sur A ; hauteur, racine et enveloppe sur B.

Oscillateurs ouvre A à gauche et B à droite et choisit leur son. Wave retrouve le WAV
chargé et ses réglages et le choisit seul. S'il n'y a pas de WAV, ouvrir Wave laisse
les oscillateurs actifs. Play / Stop osc., à côté de Clear dans l'écran A, permet un
arrêt explicite, y compris sans WAV. Importer reste disponible au même endroit.
Les choix Mélange, Enveloppe, Niveaux, Hauteur, Vie et Figer ne changent pas la source.

Les créations complètes anciennes gardent leur mélange WAV/oscillateurs historique.
Un choix explicite Wave ou Oscillateurs active la sélection exclusive des sources,
conservée dans les sauvegardes suivantes. Les identifiants historiques des paramètres
et leurs positions restent inchangés ; le nouveau réglage est ajouté à la fin.

## Séquençage Kinétakt dans Modular (1.16.5)

### Ouvrir et revenir au rack

Le bouton **Kinetakt** du bandeau ouvre la présentation et les outils du séquenceur
Kinétakt dans le rectangle central. **Rack**, en haut à droite, retrouve les modules.
Le transport et les automations continuent pendant le changement de vue.
Le bandeau résume la piste synthé du pattern courant ; il suit sa page de 16 pas en lecture.
Il permet toujours de changer l'activation, la hauteur et la vélocité d'un pas sans
effacer ses conditions, ses locks, son micro-timing ou ses retriggers.

### Une destination fixe par piste

Les pistes **1 à 15** commandent les quinze lecteurs audio de Modular.
La piste **16** commande la source du synthé puis sa chaîne de modules.
Aucun second sampler, filtre, moteur d'effets ou moteur de synthèse n'est chargé.
Les réglages audio globaux et les périphériques MIDI restent dans **Options** de Modular.
Les pages FLTR, inserts FX, kits et exports de Kinétakt sont désactivées : utiliser
les modules, la bibliothèque et le bounce de Modular.
Le transport interne utilise les commandes PLAY / STOP et Tempo de Modular.
Il ne suit pas automatiquement le transport de l'hôte ; dans Ableton, les notes MIDI
de l'hôte restent utilisables. Il n'y a pas de sortie MIDI externe supplémentaire.

### Les commandes de Kinétakt

**TRK**, puis une des seize touches, choisit la piste. **REC** alterne l'édition de la
grille et le jeu PADS ; **LIVE REC** enregistre les notes jouées pendant la lecture.
Le clavier joue la piste sélectionnée. Dans **Réglages**, le mode pads associe les notes
36–51 aux seize pistes. Les fichiers audio restent chargés depuis les pistes de Modular ;
un clic droit sur une piste audio donne aussi accès au chargement.
Un clic pose un trig ; le clic droit sélectionne les pas pour les locks. Les pages de
seize touches donnent accès aux **64 pas**. Les huit commandes de **TRIG** éditent
note, vélocité, longueur, probabilité, condition, micro-timing, retrigger et slide.
**FUNC** active les commandes secondaires. **FILL** agit sur les conditions FILL / !FILL.
Copier/coller, annuler/rétablir et les générateurs de pas de Kinétakt restent disponibles.

Chaque piste possède une longueur de 1 à 64 pas et une vitesse indépendante.
Le micro-timing va de -23 à +23 vingt-quatrièmes de pas ; le retrigger va de 1 à 8.
Les conditions comprennent FIRST, PRE, NEI, FILL, leurs inverses et les cycles A:B.
Un pas sans note peut porter des locks : il change les réglages sans rejouer le son.

### Les pistes audio

Une piste sans pas programmé conserve sa lecture de boucle d'accompagnement.
Dès qu'elle contient des événements, Kinétakt la déclenche. Son mute, solo, niveau,
panoramique et son bouton Play / Stop dans Modular restent actifs.
Clic droit sur la piste, **Boucle / One-shot** : choisir boucle synchronisée avec gate,
one-shot entier ou one-shot avec gate. Le one-shot entier ignore le Note Off et finit
son sample ; le mode gate suit la longueur du trig. Une nouvelle frappe remplace
la lecture précédente de cette piste : les quinze lecteurs ne deviennent pas des
samplers polyphoniques supplémentaires.

**SRC** règle hauteur, début, fin, niveau et panoramique. **AMP** règle attaque, déclin,
sustain et relâchement. Les locks, slides compatibles, scènes et LFO utilisent ces
commandes ; ils ne créent pas un filtre ou un effet supplémentaire.

### La piste synthé et les macros

La piste 16 propose **NOTES** pour les accords et l'arpégiateur de Kinétakt.
Une note laissée à sa valeur par défaut conserve la racine actuelle de la source.
La page **MACROS** (touche AMP sur cette piste) commande **Macro 1 à Macro 8** de
Modular. Assigner d'abord ces macros aux réglages voulus dans les modules, puis
utiliser les locks, slides, scènes ou le LFO de la piste pour les faire évoluer.
Les valeurs internes des locks gardent 1001 positions, indépendamment des 128 valeurs MIDI.
Les modes Dessin, LFO et les courbes enregistrées d'une macro gardent leur priorité de
lecture ; choisir le mode manuel pour un pilotage direct par les locks de Kinétakt.
Le bouton Coupe coupe la source du trig précédent, tout en conservant les notes d'un
même accord et les queues des effets. Le nombre de voix reste limité par Polyphonie.

### Patterns, scènes et Song

**PTN** choisit les patterns A à P. Pendant la lecture, les changements mis en attente
s'effectuent à la frontière du pattern ; une longueur maître nulle laisse tourner
les longueurs de pistes indépendantes, avec une frontière de changement tous les 16 pas.
**PERF** retrouve les scènes et leur crossfader. **SONG** enchaîne les patterns et
leurs répétitions, puis arrête la lecture à la fin de la liste.
Les fenêtres de fichiers enregistrent et chargent le **projet Modular complet**.
Réinitialiser le séquençage efface les patterns et Song, en conservant les sons de Modular.

### Compatibilité et ressources

Les anciens projets restent sur leur lecteur simple jusqu'à l'ouverture de Kinetakt.
Leur ligne est alors reprise sur la piste synthé. Les identifiants historiques des
paramètres, y compris ceux de l'ancienne boucle 16, restent à leur place dans les hôtes.
Cette boucle n'est plus affichée ni jouée, mais son audio reste conservé dans les
sauvegardes complètes. La console affiche quinze pistes audio, le synthé et le master.
Le chargement d'un preset d'instrument conserve le séquenceur en cours.

Le calcul du séquenceur utilise des tableaux et files d'événements de capacité fixe.
Il n'alloue pas de mémoire et n'ouvre pas de fichiers dans le traitement audio.
La dépense principale reste celle des voix du synthé, de ses modules et des lecteurs
audio actifs. Accords, longs gates, retriggers et arpèges peuvent augmenter le nombre
de voix : commencer avec une polyphonie de 8 et écouter les indicateurs audio.
Une combinaison extrême qui remplit la file d'événements provoque un arrêt sécurisé
du séquenceur ; réduire la densité ou la longueur des gates avant de relancer.


## Editeur de dessin des automations (1.16.4)

Le bouton Dessin d'une macro ouvre un editeur commun a huit onglets, avec apercu de
chaque dessin. Ouvrir ou consulter cette page ne change pas le mode de lecture.
**Dessin actif** permet de choisir sa lecture ; une modification du trace active
le dessin de cette macro. L'enregistrement par mouvement (REC) garde son contenu et
son fonctionnement independants : il n'est pas converti ni retouche par cet editeur.

Trois outils : **Paliers** conserve une hauteur par pas comme auparavant ; **Main levee**
trace librement ; **Points** permet de placer et deplacer les points. Un carre entre
les points sert a courber le segment. Double-cliquer cette poignee remet sa courbure
a zero. Le menu Segment applique courbe, courbe en S, maintien, escalier, onde,
triangle ou impulsion aux segments partant des points selectionnes.

**Lisser** est cumulatif : la premiere pression adoucit les angles ; la deuxieme
arrondit davantage ; a partir de la troisieme les variations diminuent aussi en
amplitude. Les pressions suivantes rapprochent le trace d'une ligne plate autour
de son niveau moyen. Le compteur Lissage indique le nombre de pressions appliquees.
Annuler et Retablir permettent de retrouver les etapes. Dessin initial restaure
le trace rencontre au debut de cette session d'edition de la macro ; cette action
est annulable. L'historique (32 modifications par macro) reste propre a la fenetre,
pas au fichier de projet. Le dessin final, son lissage et son verrouillage sont sauvegardes.

Maj sur une zone vide permet une selection rectangulaire ; Maj sur un point ajoute
a la selection. Glisser un point selectionne deplace le groupe. Alt ou clic droit
sur un point interieur le supprime ; Supprimer points agit sur la selection.
Les extremites restent aux bords du temps. L'aimantation horizontale est facultative,
avec grille de 4, 8, 16, 32 ou 64 divisions. Les paliers restent fixes a 16 pas par mesure.

Les pinceaux rampe, triangle et sinus remplissent une cellule de grille. Le menu
Forme / niveau fournit des formes completes et les trois niveaux droits. Copier /
Coller copie le dessin et sa duree sans changer la destination ni la liaison MIDI.
Verrouiller protege le trace. Inverser, Raccorder, Varier 5 %, Reduire / Amplifier,
Phase, Etirer et Incliner sont annulables. Etirer / Incliner concernent les points
selectionnes. Une transformation qui ferait croiser les points est refusee.
Reduire / Amplifier agit autour de 50 % ; Lisser conserve le niveau moyen du trace.
Raccorder adoucit la jonction debut/fin ; une rampe sans raccord peut garder un saut volontaire.

La duree reste de 1 a 4 mesures. Les reperes des notes et la tete de lecture suivent
le sequenceur interne, comme auparavant. Les modifications a la souris sont
previsualisees pendant le glisser, puis appliquees au relachement. Les dessins
anciens gardent leur interpolation d'origine jusqu'a leur modification. Les nouveaux
traces sont prepares hors du calcul audio puis lus par interpolation dans une table.
Les menus Max, les ports loopMIDI et le traducteur textuel ne font pas partie de cette version.


## Mixage et presets Atelier (1.16.3)

Le bouton **Mixage**, dans Voix & Master, remplace le rack par une console. **Rack**
revient aux modules. Les 15 pistes audio ont chacune un fader en dB, une balance stéréo,
M (muet), S (solo) et un vumètre. Double-cliquer un fader ou une balance revient à zéro.
Le synthé dispose de sa propre tranche ; le master règle la sortie de l'ensemble,
pré-écoute comprise. Au centre, la balance conserve les deux canaux d'origine ; aux
extrêmes elle atténue le canal opposé. Le niveau global des boucles reste sous le logo.
Les changements de gain et de balance sont lissés. Un solo de boucle isole les boucles
solo ; ajouter le solo du synthé permet de l'entendre avec elles. Couper le synthé avec M
conserve le comportement de mise en veille existant. Les vumètres sont des crêtes, pas
une mesure de loudness. Le rouge signale le plafond : réduire les gains en amont.
Le bounce prend toujours le synthé après ses modules, avant le mixage et sans accompagnement.

**Presets**, dans l'écran Wave, ouvre la banque **Atelier**. Sélectionner la ligne Famille
puis utiliser ◀ / ▶ pour choisir Basses, Stabs et plucks, Nappes, Percussions, Textures ou
Mes sons. La molette parcourt les lignes ; OK ou double-clic charge le son choisi.
Le registre MIDI conseillé apparaît dans la liste ; la description s'affiche à la sélection.
La banque est intégrée : pas de WAV externe ni de téléchargement nécessaire.
Les 30 fichiers .anksres sont aussi présents dans le dossier Presets du ZIP.

**Sauver mon son** enregistre un instrument, sans l'audio des boucles ni le motif du
séquenceur. Le dossier proposé est Documents / ANKS Labs / MODULAR / Presets ; Mes sons
le parcourt. **Ouvrir un son** accepte un fichier situé ailleurs. Le chargement depuis
ce browser préserve boucles, tempo, motif, lecture, volumes, panoramiques, mute/solo et
liaisons CC des huit macros. Il remplace la source, le rack et les gestes des macros :
ce sont les composants du nouveau son. Les notes synthé en cours sont interrompues.
Pour restaurer aussi l'accompagnement, utiliser l'ancienne page de sauvegarde **Création complète**.

Les 30 sons sont des **points de départ évolutifs**, pas des sons définitifs. Huit macros
par son permettent des mouvements mesurés ; les réglages détaillés restent accessibles.
Le catalogue PRESETS_ATELIER.csv décrit familles et registres de départ. Le métal, les
claques et le hat sont des percussions de couleur, sans promesse de justesse mélodique.
Les autres registres sont des suggestions de jeu, pas des limites imposées ni une garantie
musicale sur toutes les gammes. Le peigne de Tuyauterie est fixe en Hz, pas suivi au clavier.
Les rendus de validation contrôlent signal fini, présence sonore et plafond ; l'écoute
et les essais sur votre machine restent nécessaires. Commencer en polyphonie 8. La banque
stockée ne consomme aucun calcul audio tant qu'un son n'est pas chargé ; le coût dépend
alors des oscillateurs, modules, notes actives, fréquence et taille de tampon, pas du nom du preset.


Modular est un instrument de sound design experimental. Une source traverse
jusqu'a dix modules, dans l'ordre choisi. Quelques traitements bien associes
peuvent produire un resultat plus lisible qu'un rack entier de moteurs complexes.
La bibliotheque propose 22 types selectionnables, utilisables plusieurs fois. Deux traitements historiques restent lisibles en compatibilite.


## Clear, Play / Stop, oscillateurs face a face (1.16.2)

**Clear** (ecran 1, a cote d'Importer) vide la wave : le synthe se tait, le
sequenceur et les boucles continuent. Pour reentendre une wave, la choisir dans la
bibliotheque ou Importer.

**Play / Stop osc.** (ecran 2, en haut a droite) remplace la ligne Source.
- **Play** : les oscillateurs jouent ; les deux ecrans montrent les oscillateurs.
- **Stop** : la wave seule (si une wave est chargee).
- Avec Play, une wave chargee joue aussi, au niveau de la ligne **Niveau wave**
  (page Melange) ; tout en bas, elle se tait. Importer une wave remet sur Stop.

**Oscillateur A / Oscillateur B.** L'onglet Oscill (ou Play) etend la page sur les
deux ecrans : A sur l'ecran 1, B sur l'ecran 2, avec les memes lignes : Type, les 16
reglages du type, puis Octave, Accord, Accord fin, Niveau, Phase, Depart, Suit le
clavier, Enregistrer. Le titre donne le type. **↩ Retour** revient a la page d'avant.
Un nouveau projet part en Analogique ; les modules Controle prennent toujours les
reglages 1 a 8 puis 9 a 16 du type.

**Volume des boucles.** Chaque piste a une glissiere de volume (tout a gauche =
coupee, double-clic = 0 dB).

## Demarrer sans installation

Extraire entierement le ZIP Windows, puis ouvrir `Standalone/Modular.exe`.
Aucun hote, compte, connexion Internet ou clavier MIDI n'est necessaire pour jouer
la ligne de sequence. Choisir une sortie audio dans les reglages de l'application
si necessaire. Les pilotes audio deja disponibles sur Windows conviennent pour un
premier essai. Pour Ableton ou un autre hote, copier le dossier `Modular.vst3`
dans le dossier VST3 du systeme, puis relancer l'analyse des plugins.

## Deux entrees sonores

**WAV importe** : cliquer Importer WAV et choisir son fichier. WAV/AIFF mono ou
stereo, 8 a 192 kHz, jusqu'a 10 secondes et 16 Mo sont acceptes. La banque
historique d'excitations a ete retiree de l'application. Un nouvel instrument
sans fichier reste silencieux tant qu'aucune source de module n'est presente.

Pour ecouter le fichier sans transformation : WAV, Stereo WAV active pour un
fichier stereo, Boucle WAV desactivee, tous les modules coupes, entree/sortie
0 dB et attaque zero. Le pas de sequence doit etre a 0 demi-ton, velocite 127.
A la frequence audio du fichier, les echantillons sont conserves, y compris les
cretes proches du plein volume. Les modules a latence fixe gardent leur retard
de compensation lorsqu'ils sont coupes. Une autre frequence de sortie impose
la conversion de frequence habituelle. Des frappes superposees ou un gain plus
fort peuvent saturer le melange : diminuer alors le niveau.

**Oscillateur a morphing** : choisir cette entree et tourner Balayage. Le passage
est continu : sinus, triangle, dent de scie, carre, avec toutes les positions
intermediaires. Le mouvement est lisse. Un seul oscillateur alimente le rack ;
les tables limitees en harmoniques sont preparees avant le traitement audio.
La note MIDI/sequence regle la hauteur. Le bouton ... de cette source donne acces
a l'accord en demi-tons et a la phase initiale (appliquee aux prochaines notes).
Cette source ne prend aucun des huit emplacements du rack.

Les deux entrees sont exclusives. Importer un fichier revient au mode WAV.
Les anciens presets gardent leur source historique en mode de compatibilite,
indique a l'ecran ; choisir WAV ou Oscillateur quitte ce mode. Les anciens sons
integres sauvegardes dans un preset restent lisibles grace a l'audio embarque.
La source TONE/FM historique n'est pas proposee comme troisieme entree nouvelle.

## La ligne de 16 pas

PLAY lance la lecture, STOP libere ses notes. Le tempo est interne et la resolution
fixe est une double croche (1/16). La lecture interne demarre seulement avec PLAY,
y compris dans le VST. Le clavier MIDI externe reste disponible en parallele.

Au depart, seul le premier pas est actif : une frappe par cycle de 16 pas. Cliquer
sur le corps d'un pas le selectionne ; cliquer sur son petit carre ou sur ON
active/coupe cette frappe. VALUE modifie la hauteur du pas selectionne entre
-12 et +12 demi-tons ; un cran de molette donne un demi-ton, sur VALUE ou sur le pas.
VELO va de 1 a 127 ; 127 conserve le niveau complet. Hauteur d'origine remet le pas
a zero. Zero suit la RACINE du WAV : le fichier joue a sa hauteur originale.

Un WAV non boucle peut aller jusqu'au bout, meme plus longtemps qu'un pas, dans
la limite de polyphonie. Plusieurs frappes peuvent donc se superposer. Les sources
continues/bouclees recoivent une note d'un pas. Transposer le meme WAV change sa
hauteur, sa duree et son timbre ; aucun multisample ou time-stretch n'est ajoute.
STOP ne coupe pas les notes jouees par le clavier MIDI externe ; les relachements
et queues d'effets peuvent finir. MLG, les accords et les fonctions de trig ont
ete retires. Les anciens motifs complexes ouvrent la nouvelle ligne arretee.

## Utiliser le rack

Choisir un type dans chaque emplacement ; Vide laisse passer le signal. ON active
ou contourne ce traitement. Glisser l'en-tete d'un module sur un autre change
l'ordre du rack. Le changement d'ordre peut changer radicalement le son.

Les huit commandes principales ont les memes dimensions. Le bouton ... ouvre
l'ensemble des reglages, avec defilement si necessaire. Huit commandes de facade
ne limitent donc pas le nombre de parametres du module. Les commandes d'un filtre
ou d'une FM peuvent changer selon leur mode. Les parametres restent accessibles
a l'automation de l'hote ; leurs anciens identifiants sont conserves.

Mix dose l'effet et Sortie ajuste son niveau. Comparer les sons a niveau proche
permet de distinguer la transformation de la simple augmentation de volume.
Le suiveur utilise ces cellules autrement : Dose globale regle la modulation et
Decalage son origine. Son passage audio reste intact.

## Les quatre nouveaux modules

**LPG / Low-pass gate** : commencer en Frappe avec une decroissance courte. Ouvrir
le couplage relie l'evolution de la brillance a celle du volume. Tenu suit la note
pour un comportement plus soutenu. Le panneau ... expose la courbe optique, une
ouverture minimum et la resonance. Un faible drive et une petite fuite d'aigus
peuvent conserver davantage d'attaque.

**Texture slew** : regler les contours montant et descendant progressivement.
La separation determine l'equilibre grave/aigu concerne ; l'asymetrie et le suivi
font reagir le traitement differemment aux variations du son. Dans ... : part
des graves, entree, coupe-bas et ecart stereo. Selon le signal, un reglage discret
peut rester presque transparent ; les transitoires riches le revelent davantage.

**Saturation a memoire** : le Drive construit le grain, Affaissement et Decharge
reglent la reaction aux impacts, Recuperation le retour entre eux. Commencer
avec peu d'affaissement. Dans ... : sensibilite, courbe du reservoir, reserve
minimum, liaison stereo et coupe-bas. Cette implementation native approche le
principe d'un reservoir energetique ; elle n'est pas une copie exacte de PowerSag2.

**Suiveur assignable** : placer ce module juste avant le traitement a piloter.
Choisir sa cible dans le selecteur. Sensibilite, Attaque, Relachement, Courbe et
Lissage definissent la forme du mouvement. Amplitude est signee : positive ouvre
le parametre, negative le ferme. Dose globale regle l'ensemble ; Decalage decale
le signal de commande. Le panneau ... propose quatre cibles/amplitudes au total.

Les cibles sont nommees et stables : sur Double corps, elles concernent Corps 1
et les commandes communes, meme si l'on regarde Corps 2 dans l'interface.
Sur Filtre/EQ ou FM, elles suivent le mode sonore du module cible. Le son original
traverse le suiveur ; les valeurs sauvegardees du module suivant restent intactes.
Changer l'ordre change le voisin pilote. Une case Vide juste apres, ou une position
en fin de rack, laisse le suiveur sans cible utile. Mettre Dose a zero annule ses
affectations. Moduler plusieurs parametres d'un moteur lourd peut augmenter le cout
de ce moteur, en plus de celui du suiveur.

## Comprendre les ressources

Le document HTML inclus dans le ZIP contient le graphique mesure des traitements (dont les deux historiques),
classes par consommation croissante. Choisir une ou huit voix, et le profil normal
ou avec parametres mobiles. Les barres indiquent la moyenne ; les valeurs P99 et
maximum montrent les fluctuations observees. P99 signifie que 99 % environ des
blocs mesures ont un cout inferieur ou egal a cette valeur.

Le pourcentage exprime le temps du bloc audio utilise par le traitement. A 48 kHz
et 128 echantillons, le calcul dispose d'environ 2,67 ms par bloc. Utiliser 25 % de
ce budget correspond a environ 0,67 ms sur la machine de reference. Le graphique
mesure le traitement stereo par voix, apres echauffement, hors preparation des
buffers et tables. Le cout complet de l'instrument comprend aussi la source,
les autres emplacements, les mises a jour de parametres et le pilote.

La configuration exacte figure a cote des mesures. Les chiffres du runner de
compilation ne prevoient pas ceux de votre PC. Un ancien i5 a deux coeurs peut
avoir beaucoup moins de marge. Les voix, la frequence audio, les reglages, le
mode d'un module et le tampon influencent le resultat. Le compteur Audio de
Modular suit le temps reel de vos blocs ; Pic conserve le plus haut cout observe
et Retards compte les blocs qui ont depasse leur temps disponible. Ce compteur
se distingue du pourcentage global du Gestionnaire des taches. Les pointes de
mesure peuvent aussi inclure l'ordonnancement du systeme.

Un module non utilise dans le rack ne lance pas son traitement audio. OFF le
suspend apres une courte transition ; certains traitements conservent leur retard
de compensation. Le nombre de types presents dans la bibliotheque ne signifie
pas qu'ils tournent tous en parallele.

Commencer avec huit voix, voire quatre sur un PC limite. Les voix incluent les
notes tenues et leurs queues ; la limite globale remplace une ancienne voix
lorsqu'elle est atteinte. Choisir un ou deux moteurs consequents, puis des modules
legers pour affiner leur resultat. Garder une marge sous 100 % et verifier aussi
les pics en jouant et en bougeant les reglages. Augmenter le tampon peut aider
au prix d'une latence plus importante. Tester chaque ajout et reduire la polyphonie
avant de supprimer toute la richesse du traitement.

Deux chaines de depart : WAV → Granulaire → LPG → Texture slew ; Oscillateur → FM
→ Saturation a memoire → Filtre. Le suiveur place devant le filtre peut apporter
un mouvement reactif sans ajouter une nouvelle couche sonore.

Pour refaire les mesures sur sa machine : dans Diagnostics, executer
`bench_catalog.exe > performance-catalog-local.csv`, puis ouvrir ce CSV dans
un tableur. Le graphique inclus reste celui de la configuration de reference.

## Sauvegarde et partage

Creation complete sauvegarde la source, le WAV embarque, les modules et la ligne
simple. Chaine sauvegarde les traitements et leur ordre ; Module sauvegarde les
reglages d'une instance. Charger une chaine ou un module conserve la source.
Les anciens projets et mappings sont conserves par des identifiants historiques.
Les nouveaux controles sont ajoutes a leur suite.

Les versions evoluent dans la serie 1.12.x : 1.12.0, 1.12.1, etc. Le programme
reste experimental. Le manuel et les credits accompagnent le ZIP ; les sources
correspondantes sont accessibles dans le tag de chaque version GitHub.


## FX Rack : deux effets Airwindows

Le FX Rack occupe une case ordinaire et se deplace comme les autres modules.
Choisir A et B dans ses deux menus. Vide laisse passer le signal. A ON et B ON
permettent de contourner chaque effet ; A>B / B>A inverse leur ordre. Le signal
traverse les deux effets en serie, sans branche parallele. Deux effets identiques
sont autorises. La premiere moitie des potards pilote A ; la seconde pilote B.
Une cellule inutilisee reste vide. Le panneau ... contient les autres parametres,
le Mix global du rack et son niveau de sortie. PurestEcho a cinq parametres : son
quatrieme tap est donc dans ce panneau. L'inversion ne deplace pas les identifiants
A et B : une macro affectee a A continue de commander le meme effet.

Huit effets internes sont disponibles : PurestDrive (saturation douce), Mackity
(entree de console poussee), Highpass, Lowpass, Chorus, PurestEcho (echo a quatre
taps), Reverb et Mojo (couleur de gain). Les parametres suivent le code Airwindows
et sont normalises de zero a un. Ils n'ont pas tous un cout equivalent. Reverb
peut etre plus lourde ; verifier les mesures et la marge sur son ordinateur.
Les anciens Delay et Chorus sont conserves pour ouvrir les creations historiques ;
leurs entrees du menu sont marquees anciennes et ne sont plus selectionnables.

Les banques DSP sont preparees hors du calcul audio. Aucun effet ne tourne juste
parce qu'il existe dans la bibliotheque. Les FX Racks presents reservent toutefois
de la memoire pour leurs traitements par voix. Les banques deja preparees peuvent rester en cache meme si on retire un rack : surveiller aussi la RAM si on en
empile beaucoup. Les grandes memoires de retard ne sont pas effacees a chaque note.
Leur contenu est invalide par generations. L'adaptation du DSP est documentee dans
third_party/airwindows ; les sources originales et leur licence MIT sont conservees.

## Six boucles d'accompagnement a gauche

Charger de une a six boucles WAV ou AIFF, mono ou stereo, jusqu'a 60 secondes et
32 Mo chacune. Charger remplace la boucle de la ligne ; X la retire. Mute coupe
une ligne ; Solo permet d'isoler une ou plusieurs lignes. Un Solo muet reste muet.
Niveau boucles regle l'accompagnement entier, avec une valeur initiale de -12 dB
pour garder de la marge. Reduire ce niveau si la somme avec le synthe sature.

PLAY lance les boucles sur la grille du sequenceur. STOP les arrete avec une courte
transition de volume. Le tempo du sequenceur commande leur duree de repetition,
sans transposer leur hauteur. Une boucle d'une mesure suit quatre temps ; deux
mesures suivent huit temps, et ainsi de suite. On peut melanger des fichiers de
longueurs et de tempos d'origine differents, si leur longueur musicale est correcte.

Le champ Mesures de chaque ligne indique la longueur du fichier. Elle est estimee
au chargement a partir de sa duree et du tempo courant. Cette estimation n'est pas
une detection infaillible des battements : la corriger si le fichier contient par
exemple quatre mesures alors que le menu en indique deux. Le BPM Source affiche est
calcule a partir du fichier et de ce choix, pour aider a verifier le reglage.
Une boucle de deux secondes reglee sur une mesure a un BPM source de 120 ; a 90 BPM,
elle dure environ 2,667 secondes, et a 150 BPM environ 1,6 seconde, avec hauteur conservee.

L'etirement utilise une methode WSOLA a grains lies en stereo, avec alignement par
correlation. Les tables et les memoires sont preparees avant le traitement audio ;
les changements de tempo ne demandent ni allocation ni recalcul de fichier complet.
Au tempo source exact, la lecture native est utilisee. L'etirement coute davantage
que cette lecture directe : les deux cas figurent dans les mesures du manuel.
Le chargement pendant la lecture suit la position musicale deja ecoulee.

Leur son rejoint directement la sortie, sans traverser les huit modules. Les six
lecteurs fonctionnent une seule fois pour tout l'instrument, independamment de sa
polyphonie. Le chargement se fait hors du traitement audio. L'audio est embarque
dans les creations completes, donc leur taille depend des boucles chargees.

## Huit macros : manuel, geste enregistre ou LFO

Ouvrir ... sur une macro. Choisir l'instance du module puis le parametre cible.
Les Mix des modules sont de bons premiers essais. Les huit commandes principales
sont proposees, ainsi que les commandes supplementaires des modules legers et
les effets internes du FX Rack. Regler Minimum et Maximum dans la course normalisee
du parametre. Inverser ces bornes inverse le mouvement. Une macro manuelle commande
immediatement sa cible. Une commande cible animee affiche son mouvement sans
reecrire la valeur de base sauvegardee dans le module.

REC arme l'enregistrement. Si la sequence tourne deja, l'enregistrement commence
au prochain bloc audio et dure un cycle complet de 16 pas, soit quatre temps. Sinon,
il attend PLAY. Tourner la macro a la souris ou avec un controleur MIDI : la courbe
se dessine et se repete ensuite sur chaque cycle. REC pendant l'enregistrement
l'arrete. Eff. supprime le mouvement et rend la commande manuelle. STOP interrompt
l'enregistrement en cours et conserve le geste deja capture ; la relecture reprend
avec PLAY. La courbe stocke 512 points interpoles sur le cycle.

Pour le MPK Mini MK3 : cliquer MIDI sur une macro, puis tourner le potard du
controleur a associer. Le CC et son canal sont memorises ; aucun preset Akai
particulier n'est impose. Le bouton affiche ensuite son numero de CC. Maj+clic sur
MIDI oublie cette affectation. Les CC appris sont reserves aux macros ; ils ne sont
pas egalement interpretes comme volume ou autre controle du moteur. Le clavier
MIDI reste disponible pour jouer les notes.

En mode LFO, le potard principal dose l'amplitude autour du milieu de la plage. Choisir Sinus, Triangle, Dent de scie ou Carre. Amplitude dose le
mouvement. Le mode synchronise exprime la duree en mesures ; il suit la position
du sequenceur. Le mode libre utilise la vitesse en Hz et peut tourner a l'arret.
Les reglages fins sont dans ... pour conserver huit potards principaux de meme
format. Les sources de modulation sont calculees globalement par bloc audio ; en cas de contention avec l'interface, leurs dernieres valeurs sont conservees.
les destinations lissent leurs parametres selon leur propre moteur.

Une affectation suit l'identite du module quand il change de place. Remplacer son
type retire ses affectations. Si plusieurs macros ciblent le meme parametre,
le numero le plus eleve prend la priorite. Les valeurs de base restent intactes.
Les anciennes automations de l'hote restent possibles ; eviter de faire commander
la meme destination simultanement par l'hote et une macro sans le vouloir.

## Disposition et sauvegardes de la version 1.11.3

La page reunit les boucles a gauche, les huit cases au centre et les macros a droite.
Les panneaux lateraux partagent exactement le haut des modules et le bas du sequenceur. Un bandeau rectangulaire sur toute la largeur accueille les commandes globales, le niveau des boucles et la polyphonie. REC, Effacer et MIDI se trouvent a cote des potards de macro. Le sequenceur garde une marge visible sous ses pas. Tous les modules et potards
conservent leurs dimensions de reference, et l'ensemble s'adapte a la fenetre.
Les boutons fermer, reduire et maximiser restent disponibles en autonome.

Une creation complete enregistre les sons embarques, l'accompagnement, les macros,
leurs gestes et affectations MIDI, la longueur musicale de chaque boucle et le motif. Une recette de chaine ou de module
ne remplace ni l'accompagnement ni les macros. Apres le chargement d'une recette
qui remplace les types, verifier les destinations encore affectees. Les anciens
projets s'ouvrent avec accompagnement vide et macros non affectees.


## Oscillateurs riches (1.16.0 et 1.16.1)

**Le principe.** On construit d'abord une oscillation riche, puis on la deforme dans
le rack. Les deux emplacements d'oscillateur du chassis (A et B) choisissent chacun
leur type. Chaque type a ses 16 reglages ; chaque type garde ses valeurs quand on
change de type et qu'on revient.

**Ecran 2, page Oscill** (A sur l'ecran 1, B sur l'ecran 2) : la ligne **Type**, puis
les 16 reglages du type. Un module **Controle 1** sous l'ecran 1 prend les reglages
1 a 8 de A ; un deuxieme module Controle 1 plus loin dans la chaine prend les
reglages 9 a 16. Meme chose pour B avec deux modules **Controle 2**. Les modules
Controle ne prennent jamais la ligne Type.

**Les 8 types (passe 1).**

- **Historique** : l'oscillateur d'avant (4 formes en balayage, largeur). Les anciens
  projets s'ouvrent sur ce type et sonnent exactement pareil.
- **Analogique** : triangle > scie > carre en continu ; la largeur agit sur toute la
  course (triangle penche, scie pliee, impulsion). PWM (vitesse, quantite, sinus ou
  hasard doux), repli, asymetrie, brillance, saturation, unisson 1 a 4 voix, enveloppe
  vers forme et largeur, instabilite (petits defauts propres a chaque note), derive de forme.
- **Table d'onde** : 13 tables calculees (Classique, Scie > carre, Impulsion, Sync, Repli,
  Formant, Growl, Metal, Digital, Creux, Crush, Reso, Bruit) et **Ma table**. Position,
  mouvement (triangle, hasard, un passage), enveloppe vers position, lecture lissee ou en
  escalier, inclinaisons, formant, saturation, repli, brillance, unisson.
- **FM** : une porteuse et deux modulateurs (24 rapports), trois branchements, retour,
  frequence fixe, enveloppe propre a l'intensite, velocite et suivi du clavier.
- **Formant** : formant simple, VOSIM (deux formants) ou voyelles (a, e, i, o, u) ;
  mouvement et enveloppe vers la voyelle, souffle, unisson.
- **Bruit** : blanc, rose, brun, crepitement, metal (6 carres facon cymbale 808 qui
  suivent la note) ; filtre (centre, largeur, resonance, suivi de la note), horloge
  (bruit echantillonne), correlation, coupe-bas, coupe-haut.
- **Numerique sale** : formes volontairement non lissees, repli, masque de bits, seuil,
  reduction de bits et de frequence, marches, arpege facon chiptune.
- **Excitation** : le marteau du Double corps. A chaque note : clic, impulsion, coup de
  bruit, coup de FM, balayage de hauteur ou claques facon clap ; tenue de bruit en option.

**Les 7 types moyens et lourds (1.16.1).** Ils demandent un peu plus au processeur ;
le menu des types l'indique.

- **Super** : jusqu'a 7 voix desaccordees (scie, carre ou sinus). Ecart et courbe de
  l'ecart (voix serrees au centre ou reparties), niveau du centre et des cotes, derive
  des voix, phases au hasard, mouvement de l'ecart, octave une voix sur deux, brillance,
  saturation, et **essaim** : les voix apparaissent et disparaissent au hasard (densite,
  duree des grains).
- **Replieur** : triangle a pente, sinus ou scie plie sur lui-meme (facon Buchla 259),
  symetrie, decalage, puis un faconneur (tanh, doux asymetrique, dur, sinus, plis
  multiples, redresseur, bits). Enveloppe et mouvement vers le repli. **Limite
  automatique** : moins de repli dans les aigus pour rester propre ; **Grave protege** :
  rend le fondamental ; suréchantillonnage x2.
- **Distorsion de phase** : un cosinus lu avec une phase tordue, comme le Casio CZ : scie,
  carre, impulsion, double sinus, scie-impulsion, et les 3 resonances (fenetre scie,
  triangle, trapeze). Quantite, resonance, asymetrie, enveloppe vers les deux, un
  triangle qui pousse la phase, unisson 1 a 4 voix.
- **Additif** : jusqu'a 32 harmoniques sinus. Pente (doux ou brillant), paires /
  impaires, une **bosse** qui renforce une zone et peut balayer, etirement (son de
  cloche), trous (une harmonique sur 2, 3...), niveau du fondamental, phases alignees ou
  dispersees, scintillement, octave dessous.
- **Corde** : une corde pincee ou frottee. 8 excitations (bruit, clic, doux, frottement,
  salves sinus / scie / carre, balayage), declin, raideur, position du pincement,
  amortissement des aigus, frottement continu, **deuxieme corde** (niveau, desaccord,
  declin) et couplage entre les deux, saturation dans la boucle, hauteur instable.
- **Metal** : jusqu'a 8 resonances accordees selon un modele : cloche, gong, plaque,
  tuyau, barre, felee, fer-blanc, enclume. Coup (clic, bruit, doux) et sa durete,
  inharmonicite, etirement des rapports, **battements** (chaque resonance a une jumelle
  un peu desaccordee), tenue, position de frappe, derive lente.
- **Machine a cordes** : scies et carres en octaves 16', 8', 4', 2' ; le **Registre**
  passe d'un melange doux a un melange brillant. Largeur du carre, **Paraphonie** (quinte,
  octave, accords mineur ou majeur, quarte ajoutes a la note), **ensemble** facon Solina,
  attaque douce, bruit d'archet, derive.

**Page Base** (A sur l'ecran 1, B sur l'ecran 2) : octave, accord, accord fin, niveau,
phase, **Depart** (fixe : l'onde repart a chaque note ; libre : elle continue ; au hasard),
**Suit le clavier** (eteint : hauteur fixe sur Do 3) et **Enregistrer l'oscillateur**.

**Page Melange** : bruit, sous-oscillateur (sinus, carre ou impulsion, une ou deux
octaves sous A ou sous B), **Sync B sur A** dosable de 0 a 100 % (corrigee : plus de
gresillement aigu), **FM de B vers A**, **Anneau A x B**, **Poly Mod** (l'enveloppe de
modulation ou l'oscillateur B agit sur la hauteur, la forme ou la largeur de A),
enveloppe de modulation (attaque, declin), **B en mode lent** (B devient un modulateur
lent propre a chaque note et ne s'entend plus), epaisseur, glisse (sur A et B, A ou B),
niveaux, **Enregistrer la source**.

**Page Figer.** Elle calcule la source seule (sans le rack), hors temps reel, et
l'enregistre en WAV dans la bibliotheque « ANKS Labs / MODULAR / Sources figees ».
La note jouee est ecrite dans le fichier : au chargement, la racine est juste.

- **Note** : une note avec sa queue.
- **Boucle** : un nombre entier de cycles, raccord fondu, rechargee en boucle.
- **Cycle unique** : un cycle de 2048 points, ajoute a **Ma table** (16 cycles au plus).
  « Figer et charger » met alors A sur Table d'onde / Ma table.

« Figer et charger » recharge aussitot la wave : les oscillateurs s'arretent, le
processeur est libre pour le rack.

**Presets.** Un oscillateur (.anksosc, dossier Oscillateurs) se charge dans A ou dans
B (menu au double-clic). Une source (.ankssrc, dossier Sources) remplace A, B et la
page Melange. Le rack n'est jamais touche.

**Processeur** (A et B du meme type, 8 voix qui sonnent, sans rack) : de 0,7 a 2,7 fois
l'oscillateur d'avant selon le type, soit quelques pour cent d'un coeur. L'unisson
multiplie le cout par le nombre de voix d'unisson.

**Anciens projets.** Ils sonnent exactement comme avant tant qu'on ne touche aucun
reglage 1.16. Leur sync tout-ou-rien devient la sync dosee a 100 %.

## Fenetre pleine, 16 boucles, macros dessinees (1.15.2)

**La fenetre** mesure 1880 x 960 et remplit un ecran 1920 x 1080. Les deux ecrans
du haut montrent une dizaine de lignes. Sous le logo : Sortie, Relachement, Vie,
Transposition et Niveau boucles.

**Le rack** montre 6 modules entiers. Les fleches ▲ ▼ a droite de la barre Chaine
avancent d'une rangee de 2 modules : 1 a 6, 3 a 8, 5 a 10. La molette sur le fond
du rack fait pareil. Un clic dans la barre Chaine amene le module a l'ecran.

**Les boucles** : 16 pistes, 8 visibles. Les fleches ▲ ▼ en haut de la colonne, ou
la molette, deplacent la fenetre d'une piste (1-8, 2-9 ... 9-16). Chaque piste a
Charger, Play / Stop, Mute, Solo et X (vider). **Stop** coupe la piste tout de
suite. **Play** la relance au debut de son cycle suivant : une boucle de 4 mesures
repart toujours sur son 1. Le bounce va dans la premiere piste libre.

**Dessiner une macro.** Le bouton ✎ d'une macro ouvre la fenetre de dessin,
par-dessus le rack (bouton Fermer pour la quitter).
- La grille : 16 pas par mesure, de 1 a 4 mesures (menu).
- **Escalier** : un clic ou un glisser fait monter la barre du pas jusqu'a la souris.
- **Courbe** : le meme dessin, lisse ; la courbe passe par le milieu de chaque pas.
- **Points** : un clic pose (ou deplace) le point d'un pas ; les points sont relies.
  Clic droit ou Maj+clic : enlever le point.
- **Tout en bas / Tout au milieu / Tout en haut** : repartir d'une ligne droite.
- Les traits roses en haut sont les notes du sequenceur 16 pas, repetees a chaque
  mesure ; le trait blanc est la tete de lecture.
- **Dessin actif** : allume, la macro suit le dessin pendant la lecture (a l'arret,
  elle reprend son bouton) ; eteint, retour au manuel. Ouvrir le dessin l'allume.
- Le dessin suit les bornes Min / Max de la macro et sa cible, comme le geste.

## Ecrans plus clairs (1.15.1)

**Boutons directs du moteur.** Sortie, Relachement, Vie et Transposition sont sous le
logo, en haut a gauche : ils agissent sur tout le synthe, quelle que soit la source.

**Faire defiler les lignes.** Un ecran montre 5 lignes. Quand il y en a d'autres, une
fleche ▲ ou ▼ s'affiche a droite. Un clic dans la bande de droite fait defiler :
moitie haute pour monter, moitie basse pour descendre. La molette posee sur cette
bande fait aussi defiler ; ailleurs, elle regle la ligne sous la souris.

**Titres.** Le titre de chaque ecran dit ce qu'il montre : « Oscillateur A » sur
l'ecran 1, « Oscillateur B » sur l'ecran 2. L'oscillateur B part coupe : monter son
Niveau pour l'entendre.

## La Vie du chassis (1.15.0)

**Page Vie** (ecran 2, onglet Vie). Elle s'etend sur l'ecran 1. En tete de page,
l'interrupteur **Vie** : eteint, rien ne bouge (le son est exactement celui d'avant).

**Ecran 2, vie du rack.** C'est l'ancienne DERIVE, sortie du rack, avec ses 7 reglages
et le meme calcul : Caractere (Lent, Cible, Retour), Quantite, Vitesse, Hauteur (en
centiemes), Modules (combien les reglages des 10 emplacements flottent), Depart au
hasard, Ecart entre voix. Le petit bouton direct **Vie** regle la Quantite.

**Ecran 1, vie de la source.**
- **Derive des oscillateurs** : A, B et le sous-oscillateur derivent lentement, chacun
  a sa facon, jusqu'au nombre de centiemes choisi ; ils se frottent entre eux.
- **Vitesse** : de 1 seconde a 2 minutes.
- **Depart au hasard** : la phase de depart des oscillateurs change a chaque note.
- **Variation enveloppe** et **Variation niveau** : Attaque, Decay, Relachement et
  niveau varient legerement d'une note a l'autre (jusqu'a ±15 %).

**Page Hauteur** (ecran 2).
- **Transposition** : -24 a +24 demi-tons, sur toutes les sources (oscillateurs, wave,
  FM, KICK...). Aussi sur le petit bouton direct Transposition.
- **Plage du bend** : de 0 a ±24 demi-tons ; ±2 au depart, comme avant.
- **Molette de modulation** : rien (depart), Vie (quantite), Derive des oscillateurs,
  Niveau B, Bruit, Glisse, ou une macro de 1 a 8. Vers un reglage : a zero la molette
  ne change rien, a fond le reglage atteint son maximum. Vers une macro : la molette
  tient la macro comme un CC appris. Une macro qui a appris le CC 1 garde la priorite.

**Macros.** Le menu « Module cible » propose **Moteur** : la Vie, la transposition,
la plage du bend et les reglages du chassis (oscillateurs, melange, enveloppe, wave).

**Anciens projets.** Une DERIVE posee dans un emplacement passe dans la page Vie avec
ses reglages (meme son) ; l'emplacement se libere ; une macro qui la visait vise la
page Vie. Une automatisation Ableton posee sur cette DERIVE ne pilote plus rien.
« Derive » reste dans le menu des modules, grise.

**Bus synthe.** Un point de passage apres le melange des notes, avant la Sortie
synthe. Il est vide : il recevra BANDE en 1.16.

## Les sources du chassis (1.14.0)

**Deux ecrans, un travail chacun.** L'ecran 1 est la wave : la bibliotheque et le
travail du sample. L'ecran 2 est le chassis : oscillateurs, melange, enveloppe,
niveaux (et la Vie en 1.15). Une page qui a besoin de place **s'etend sur l'autre
ecran** : l'ecran prete s'entoure d'ambre et son titre dit qui l'occupe
(« prete au MOTEUR · Oscillateur A »). Le bouton **Bibliotheque** (ecran 1) ou
**Moteur** (ecran 2) le rend a ses propres pages. Quand une page a plus de 5 lignes,
elles defilent ; une petite fleche le signale.

**La bibliotheque (ecran 1, page Biblio).** Tes bibliotheques sont tes dossiers, la ou
ils sont sur l'ordinateur. « + Ajouter une bibliotheque » en choisit un ; MODULAR
retient la liste et le dernier dossier ouvert. On navigue dans l'arborescence reelle :
les sous-dossiers d'abord, puis les WAV, AIFF et presets MODULAR. La **molette** fait
defiler la liste ; chaque WAV choisi s'entend aussitot (**pre-ecoute**, sans passer par
le synthe, avec son volume et son interrupteur). Un **double-clic** (ou OK) entre dans
un dossier ou charge le fichier ; « .. » remonte. « - Retirer cette bibliotheque »
l'enleve de la liste sans toucher au dossier. Le chemin s'affiche en haut de l'ecran.

**La page Wave (ecran 1, etendue sur l'ecran 2).** Ecran 1 : Source (WAV ou
oscillateurs), Debut, Fin, Boucle, Envers, Stereo, Fondu d'entree, Fondu de sortie,
Gain. Ecran 2 : Accord, Accord fin, **Racine** et l'enveloppe. La racine est cherchee
toute seule au chargement d'un WAV ; sans note nette (bruit, percussion), elle reste a
Do 3 et l'ecran l'indique. On peut toujours la corriger. Dans le sequenceur interne
elle s'annule : elle ne sert qu'au clavier MIDI et au piano roll.

**Les oscillateurs (ecran 2, page Oscill, etendue sur l'ecran 1).** Oscillateur A sur
l'ecran 1, oscillateur B sur l'ecran 2. Chacun : Forme (sinus, triangle, scie, carre),
Octave, Accord, Accord fin, Largeur (agit sur la partie carree ; 50 % = le carre
d'avant), Niveau, Phase. L'oscillateur A garde les reglages d'avant ; B est coupe au
depart.

**La page Melange.** Bruit (coupe au depart) et sa couleur (du blanc brillant au rose
plus doux), Sous-oscillateur (une octave sous A), Sync B sur A (B repart a chaque cycle
de A : son metallique), Epaisseur (ecarte A et B de quelques centiemes), Glisse (la note
glisse depuis la precedente), niveaux A et B.

**L'enveloppe complete.** Attaque, Decay, Sustain, Relachement : une seule enveloppe
pour toutes les sources, affichee page Envel. et sur la page Wave (memes valeurs).
Sustain a 100 % au depart : le Decay n'agit qu'une fois le Sustain baisse.

**Les modules Controle 1 et Controle 2** (en fin de liste des modules). Controle 1 suit
l'ecran 1, Controle 2 l'ecran 2 : leurs 8 potards prennent les reglages de la page
affichee (les interrupteurs restent dans l'ecran). Sur la bibliotheque, Controle 1
donne Parcourir, le volume de pre-ecoute, Ouvrir / Charger et Remonter. Ils ne
touchent pas au son ; les enlever ne remet rien a zero.

Le petit bouton direct de l'ecran Moteur appele « Accord » en 1.13.0 s'appelle
maintenant **Transposition** ; il s'allumera en 1.15.

## Nouvelle disposition (1.13.0)

La fenetre suit un plan fixe de 1720 x 900, mis a l'echelle de l'ecran. Le son ne
change pas : seuls la place et l'acces des reglages changent. Aucune fonction n'est
retiree.

**Le bandeau du haut**, en 4 cases au-dessus des 4 colonnes :

- **Case 1** : logo, version, taille de l'interface (100, 125 ou 150 %, retenue d'une
  ouverture a l'autre), charge du processeur avec sa barre, etat MIDI.
- **Ecran 1 - Fichiers** : pages Importer (importer un WAV, nom du WAV, source WAV ou
  oscillateur), Oscill (forme, accord et phase de depart de l'oscillateur), Boucle
  (Boucle WAV, Stereo WAV), Biblio (la bibliotheque, prochaine etape), Bounce (lancer
  ou annuler, longueur 1 a 8 mesures, Couper synthe, etat), Presets (type : creation
  complete, chaine ou module A a J ; Charger ; Sauver ; Migrer vers le rack). Le bouton
  **Importer** reste en acces direct.
- **Ecran 2 - Moteur** : pages Niveaux (Entree, Sortie synthe), Enveloppe (Attaque,
  Relachement), Origine (la note d'origine, ancienne « Racine », affichee par son nom :
  60 = Do 3 ; elle sert au clavier MIDI et au piano roll). Les pages Hauteur et Vie
  arrivent avec l'etape suivante. Quatre boutons directs : Sortie, Accord, Vie,
  Relachement (Accord et Vie sont grises jusqu'a l'etape suivante).
- **Voix & Master** : page Voix (Polyphonie, Voix actives) et niveau de sortie sous
  l'ecran. Mixage ouvre la console ; Comp et Lim traitent le mix complet depuis 1.16.7.
  Bande et Chorus restent reserves, sans traitement (voir la section mastering en debut de guide).

**Se servir d'un ecran** : cliquer un onglet ou utiliser les fleches pour changer de
page ; cliquer une ligne pour la choisir ; la molette ou un glisser vertical change sa
valeur (Maj pour un pas plus fin) ; OK ou un double-clic lance l'action de la ligne.
Les reglages ranges dans les ecrans restent automatisables dans Ableton.

**Le rack** : 10 emplacements, A a J, en 5 rangees de 2. La zone defile a la molette ;
on voit environ 6 modules a la fois. La barre **Chaine** au-dessus montre les 10
emplacements dans l'ordre du son (contour rouge : occupe, gris : libre) ; un clic sur
une etiquette amene au module. On change l'ordre en glissant l'en-tete d'un module sur
un autre, comme avant. Un emplacement libre est dessine en pointilles.

**En bas**, le sequenceur 16 pas reste fixe. **A gauche**, Niveau boucles est en haut de
la colonne Boucles.

Les anciens projets et recettes s'ouvrent avec I et J vides. L'ordre des 10
emplacements est enregistre dans le projet et dans les recettes de chaine ; il n'est
pas automatisable dans Ableton quand I ou J ont ete deplaces.

## Module KICK (1.12.3)

**Kick (corps de kick)**, en fin de liste des modules, fabrique un corps de kick a
chaque note, comme dans un modulaire : un oscillateur grave, une enveloppe branchee sur
sa hauteur et un volume court, reunis dans un seul module. La note part plus haut et
retombe sur sa hauteur : c'est le « poum » d'un kick techno.

- **Accord** : hauteur du corps. A 0, deux octaves sous la note jouee (Do4 donne Do2,
  65 Hz). Il suit la note : jouer plus haut donne des toms.
- **Balayage** : de combien la note part plus haut, de 0 a +48 demi-tons (30 au depart).
- **Temps** : duree de la chute, de 5 a 200 ms (45 ms au depart).
- **Courbe** : 0 = chute ronde, 1 = chute seche qui claque.
- **Longueur** : duree du coup, de 50 ms a 2 s (350 ms au depart). Le coup sonne jusqu'au
  bout, meme si la note du sequenceur est courte.
- **Clic** : un tout petit coup de bruit au debut, pour l'attaque.
- **Mix** : au maximum, le corps seul (reglage pose quand on choisit le module). En le
  baissant, le son qui arrive (oscillateur, Impact, WAV) se pose par-dessus le corps,
  qui reste entier. **Sortie dB** : le volume.

Le corps est mono, comme tout ce qui est sous 120 Hz. La velocite regle la force du
coup. Avec **Coupe** dans le sequenceur, le coup suivant coupe proprement le precedent.
Saturation, Filtre, Double corps, DERIVE et BANDE se placent apres lui. DERIVE fait
varier tres legerement Balayage, Temps et Longueur : chaque coup differe un peu. Les
huit reglages se pilotent par les macros et le suiveur. Le moteur ne change pas.

## Mode Coupe du sequenceur (1.12.2)

Le bouton **Coupe**, dans le bandeau du sequenceur 16 pas, fait jouer la ligne comme
une groovebox : chaque nouveau pas coupe la source de la note precedente (WAV,
oscillateur, FM, morph, modules FM et Wavetable ; fondu de 5 ms, sans clic). Les
effets de la note coupee finissent de sonner : resonance du double corps, reverb et
echo du FX Rack, grains, Freeze. Un WAV joue en entier (Boucle WAV decochee) ne
s'empile donc plus a chaque pas. Le clavier et le MIDI venant d'Ableton ne sont pas
concernes : ils restent polyphoniques. Avec la source TONE, la note coupee s'eteint
selon le relachement propre a TONE. Coupe est eteint par defaut.

## Notes fantomes et charge processeur (1.12.1)

Une note relachee qui reste silencieuse (sous -90 dB) n'est plus calculee, meme si
la queue prevue de ses modules n'est pas finie. MODULAR attend d'abord le retour
d'un eventuel echo (Delay, echo du FX Rack, grains relus dans le passe) ; un Freeze
tenu n'est jamais coupe. Les emplacements vides ne sont plus visites. Le son ne
change pas. Le compteur « Voix actives » montre maintenant les notes qu'on entend
vraiment : inutile de baisser la polyphonie pour soulager le processeur.

## Modules de vie : Derive et Bande (1.12.0)

Un moteur numerique est trop parfait : il sonne plat. Ces deux modules remettent
de petites imperfections, si faibles qu'on ne les entend pas une par une, mais
qu'on regrette quand on les coupe. Leurs reglages par defaut sont discrets.

### Derive (vie du moteur)

Derive ne traite pas le son. Il fait vivre le moteur de l'interieur, ou qu'il
soit place (le dernier emplacement est le plus logique) :

- **La note** : sa hauteur flotte tres legerement (reglage **Hauteur**, en cents).
  Chaque note peut aussi demarrer son onde a un endroit different (**Depart**) :
  deux notes identiques ne sont plus des copies. Baisser Depart pour un kick ou une
  basse percutante qui doit rester net.
- **Tous les autres modules** : leurs reglages principaux flottent un peu
  (reglage **Modules**), chacun avec son propre hasard, pour que rien ne bouge en bloc.
  Les reglages en crans (type, mode, forme) ne bougent jamais. Les reglages
  sensibles (retour, resonance, niveaux, accords) bougent moins. Un reglage pose
  a zero reste eteint : Derive n'allume pas un LFO coupe.
- **Chaque voix** a sa propre vie et demarre deja decalee. **Ecart entre voix** a 0 :
  toutes les voix bougent ensemble ; a 1 : chacune a la sienne.

**Quantite** dose l'ensemble, **Vitesse** regle la lenteur du mouvement (de 0,5 a
30 secondes). Le menu choisit le caractere : **Lent** (triangle tres lent, facon
temperature), **Cible** (glisse vers une valeur tiree au hasard, puis une autre),
**Retour** (hasard doux qui revient toujours au centre, par defaut).
S'il y a deux Derive dans le rack, seul le premier compte. Couper Derive rend le
son exactement identique a un rack sans Derive.

### Bande magnetique

Bande colore le son qui le traverse ; le placer en fin de chaine pour colorer tout
le reste. Il retarde le son de 5 ms (son direct et son traite restent alignes).

- **Pousser** : a quel point on entre fort dans la bande ; le niveau de sortie est compense.
- **Chaleur** : saturation douce facon bande.
- **Vitesse de bande** (menu) : 3,75 / 7,5 / 15 / 30 po/s. Plus lent = aigus plus arrondis.
- **Wow** (flottement lent) et **Flutter** (tremblement rapide) : tres fins en bas
  de course, car meme un tout petit reglage s'entend.
- **Souffle** : bruit de bande qui suit le volume (silence en entree = silence).
- **Grave intact** (bouton) : le grave passe a cote de la saturation, le sub reste propre.
- **Abime** : usure et petits creux de niveau, pour l'indus. Coupe par defaut.
- **Mix** et **Sortie dB** comme les autres modules.

MODULAR calcule les modules voix par voix : chaque voix a sa propre bande.
C'est bon pour la vie du son, mais compte un peu dans le calcul avec beaucoup de voix.

## Bounce du synthe vers une piste de boucles (1.11.4)

Le bandeau global contient **Bounce -> piste vide**, une duree de **1, 2, 4 ou
8 mesures** et **Couper synthe**. Une mesure correspond a quatre temps.

1. Choisir la duree et cliquer sur Bounce. La premiere piste vide est reservee.
2. Si la ligne est deja en lecture, la capture attend le debut de la prochaine
   mesure. Sinon, appuyer sur PLAY : elle commence au premier pas.
3. Laisser tourner pendant la duree choisie. Les modules, leurs parametres et les
   mouvements de macros sont imprimes dans la boucle stereo. Le lecteur de boucles
   reste audible mais ne rentre jamais dans la capture.
4. La boucle apparait dans la piste reservee. Elle suit le tempo comme les boucles
   importees ; sa longueur et son decalage musical sont conserves automatiquement,
   y compris pour plusieurs mesures capturees apres le debut de la sequence.
5. Activer **Couper synthe** pour ecouter l'accompagnement seul et preparer le son
   suivant. Reactiver le synthe avant un nouveau bounce. Sauver une **creation
   complete** pour embarquer toutes les boucles capturees.

Couper synthe applique une transition de 5 ms, eteint les voix et ignore les
nouvelles notes, tout en laissant avancer le sequenceur, les macros et les boucles.
Il libere le calcul des voix ; le rack et le lecteur de boucles gardent leur cout
global. Les reglages des modules restent editables. La reprise se fait sur les
prochaines notes, sans rejouer les notes ignorees pendant la coupure. Le niveau
accompagnement, Mute et Solo continuent de determiner ce que l'on entend.

Un second clic sur le bouton annule le bounce. Arreter la ligne pendant la capture,
modifier le tempo, couper le synthe, charger une autre WAV ou creation, ou
reinitialiser/interrompre l'audio abandonne la capture incomplete. Rien n'est ajoute
et les pistes deja occupees restent intactes. Si les six pistes sont pleines,
liberer une piste avant de recommencer. Une piste reservee ne peut pas etre chargee
ou effacee pendant la capture.

La capture est limitee a **60 secondes et 32 Mo stereo**, selon la frequence audio.
Une duree trop longue est refusee avant de commencer : reduire les mesures ou
augmenter le tempo. La memoire est reservee hors du traitement audio. Le bounce
copie le signal deja calcule ; il ne fait pas tourner une deuxieme instance des
modules. L'encodage du WAV et son ajout a la piste se font apres la capture, hors
traitement audio. Une courte finalisation peut etre visible.

La boucle restitue le signal de sortie du synthe, sans normalisation ni fondu
ajoute au fichier. Le niveau des boucles est independant de celui du synthe : les
ajuster pour comparer. Pendant que les deux jouent, ils se superposent ; utiliser
Couper synthe pour eviter ce doublage. Les queues de reverberation ou de delay
au-dela de la duree choisie ne sont pas ajoutees. Pour un raccord plus naturel,
laisser le son se stabiliser avant d'armer et choisir une duree adaptee. Un raccord
parfait n'est pas garanti pour un son non periodique.

La duree choisie dans le menu Bounce est un choix de session. Le contenu audio,
la longueur et le decalage de chaque boucle ainsi que Couper synthe sont sauvegardes
dans la creation complete ; une capture en cours ne l'est pas. Les recettes de
module ou de chaine n'enregistrent pas l'accompagnement.
