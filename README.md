# ANKS LABS / MODULAR 1.16.8

Nouveau 1.16.8 : **ZCR** devient la troisième source, à côté de **Wave** et des
**Oscillateurs**. Le moteur TONE de la RMC7 joue ses **200 presets sombres originaux**,
sans sélection ni ajout de MFX. Dans l'onglet ZCR, le preset se règle à gauche et
les 200 sons sont listés à droite, avec leurs familles d'origine. Le son choisi
passe ensuite dans les modules de Modular. Les sources sont alternatives : ZCR
ne se superpose ni à la WAV ni aux oscillateurs A/B. Le choix est sauvegardé avec
la création complète et les presets d'instrument. Les six anciens sons TONE et
les anciens projets restent compatibles.


Nouveau 1.16.7 : **Voix & Master → Comp / Lim** pilote une compression et un
limiteur stéréo sur le mix complet (synthé + pistes audio). Réglages automatisables,
bypass général, mesures d'entrée/sortie et de réduction de gain. Sans latence ajoutée.
Les deux traitements sont éteints par défaut pour préserver les anciens projets.
Pour protéger la sortie : activer **Limiteur actif**, conserver le plafond à **−1 dBFS**
et laisser **Bypass mastering** sur Off. Bande et Chorus restent réservés, sans traitement.
Le bounce du synthé reste pris avant la console et le mastering.

Nouveau : les deux écrans forment une seule zone de travail. Douze menus restent
visibles : Bibliothèque, Wave, Bounce, Presets, Atelier, Oscillateurs à gauche ;
Mélange, Enveloppe, Niveaux, Hauteur, Vie, Figer à droite. Chaque menu commence
sur A puis utilise B si nécessaire. Une page courte laisse B vide.
Bibliothèque : banques et dossiers sur A, contenu sur B. Clic sur un WAV pour le
charger, nouveau clic pour le retirer. Oscillateurs : A et B face à face.
Wave et Oscillateurs choisissent directement la source, sans effacer leurs réglages.
Une page Wave vide laisse les oscillateurs actifs ; Stop osc. les arrête explicitement.
Play / Stop osc., Clear et Importer sont regroupés côté A.

Nouveau : **Kinetakt**, dans le bandeau des pas, ouvre le séquenceur original de
Kinétakt à la place du rack central. **Rack** ramène aux modules, sans arrêter la lecture.
Les pistes **1–15** commandent les pistes audio ; la **16** joue le synthé de Modular.
64 pas par piste, longueurs et vitesses indépendantes, notes et accords, vélocités,
conditions, micro-timing, retriggers, locks, slides, LFO, scènes, patterns A–P et Song.
Les huit commandes de la piste synthé pilotent les huit macros de Modular.
Un seul moteur audio : celui de Modular. Les samples, filtres et effets audio de
Kinétakt ne sont pas ajoutés. Le bandeau reste utilisable comme résumé du séquençage.
Les anciens projets conservent leur lecture simple jusqu'à l'ouverture de Kinetakt.
Les données de l'ancienne boucle 16 sont archivées dans le projet, sans être jouées.
Voir le [mode d'emploi](docs/MODE_EMPLOI.md).

Nouveau : **Dessin** dispose de huit onglets, des paliers historiques, du trait libre,
des points avec courbures, d'une selection multiple et de pinceaux rythmiques.
Le lissage est progressif : arrondir, puis attenuer vers le niveau moyen.
Copier/coller, annuler/retablir, dessin initial, transformations et verrouillage.
L'enregistrement au potard reste independant. Voir le [mode d'emploi](docs/MODE_EMPLOI.md).

Nouveau : **Mixage** ouvre la console des 15 pistes audio, du synthé et du master (volume,
balance stéréo, mute/solo, vumètres). **Presets**, dans l'écran Wave, ouvre les 30 sons
Atelier classés en cinq familles. Chaque son offre huit macros avec des plages limitées.
Le chargement d'un son conserve les boucles, le mixage, le séquenceur et les affectations
MIDI des macros. La commande « Création complète » garde sa fonction de restauration du projet entier.
Voir [la banque](docs/PRESETS_ATELIER.csv) et [le guide](docs/MODE_EMPLOI.md).
Les moteurs existants et les identifiants historiques des paramètres sont conservés.


**Instrument de sound design expérimental — Windows x64, portable et VST3.**

[**TÉLÉCHARGER LA DERNIÈRE VERSION WINDOWS**](https://github.com/olivershadd-star/MODULAR/releases/latest/download/MODULAR-Windows-x64.zip)

[Versions](https://github.com/olivershadd-star/MODULAR/releases) · [Mode d’emploi](docs/MODE_EMPLOI.md) · [Compilation et tests](https://github.com/olivershadd-star/MODULAR/actions)

Extraire entièrement le ZIP puis ouvrir **Standalone/Modular.exe**. Aucun installateur, hôte ou clavier MIDI n’est nécessaire. Choisir la sortie audio dans Options si nécessaire. Pour un hôte : copier le dossier Modular.vst3 dans `C:\Program Files\Common Files\VST3`, puis relancer son analyse des plugins.

## Nouveau dans 1.16.2 : Clear, Play / Stop des oscillateurs, écrans A / B, volume des boucles

- **Bouton Clear** (écran 1, à côté d'Importer) : la wave est vidée. Le synthé se tait ; le séquenceur et les boucles continuent.
- **Play / Stop osc.** (écran 2, en haut) : la ligne Source disparaît. **Play** : les oscillateurs jouent, et les deux écrans passent sur les oscillateurs. **Stop** : la wave seule.
- **Wave et oscillateurs ensemble** : avec Play, la wave chargée joue aussi, à son niveau (page Mélange, ligne **Niveau wave**, tout en bas = coupée).
- **Oscillateur A / Oscillateur B face à face** : écran 1 = A, écran 2 = B, mêmes lignes dans le même ordre (Type, ses 16 réglages, puis octave, accord, niveau, phase, départ, suit le clavier, enregistrer). Le titre dit le type (« Oscillateur A · Super »). La page Base disparaît (elle est dans chaque oscillateur). **↩ Retour** ramène à la page d'avant.
- **Un nouveau projet part en Analogique** (son riche). Les anciens projets restent en Historique et sonnent pareil.
- **Volume par piste de boucle** : une glissière sur chacune des 16 lignes (double-clic = 0 dB), gardée dans le projet.
- Corrections : plus de « clic » de l'ancienne source juste après Clear ; lecture hors table de l'unisson à 2 ou 3 voix (sans effet audible).

## Nouveau dans 1.16.1 : les 7 oscillateurs moyens et lourds

Il y a maintenant **15 types** au choix pour A et pour B. Chacun a ses 16 réglages.

- **Super** : jusqu'à 7 voix désaccordées (scie, carré ou sinus) ; écart et sa courbe, niveaux du centre et des côtés, dérive, octave une voix sur deux, et un **essaim** où les voix apparaissent et disparaissent au hasard.
- **Replieur** : un triangle à pente, un sinus ou une scie plié sur lui-même (façon Buchla), puis 8 façonneurs (tanh, dur, plis multiples, redresseur, bits…). Il se retient tout seul dans les aigus pour rester propre.
- **Distorsion de phase** : les formes du Casio CZ (scie, carré, impulsion, double sinus, scie-impulsion) et ses 3 résonances ; un triangle peut pousser la phase ; unisson.
- **Additif** : jusqu'à 32 harmoniques ; pente, paires / impaires, une bosse qui balaie, étirement (son de cloche), trous, scintillement, octave dessous.
- **Corde** : une corde pincée ou frottée, 8 façons de l'exciter, raideur, position du pincement, deuxième corde désaccordée et couplée, saturation dans la boucle.
- **Métal** : 8 résonances accordées comme une cloche, un gong, une plaque, un tuyau, une barre, une cloche fêlée, du fer-blanc ou une enclume ; battements, tenue, position de frappe.
- **Machine à cordes** : scies et carrés en 16', 8', 4', 2', registres, accord fixe ajouté à la note, ensemble façon Solina, attaque douce, bruit d'archet.

Les réglages de la 1.16.0 gardent leur place dans Ableton : les automations déjà faites restent sur les bons réglages.

## Nouveau dans 1.16.0 : oscillateurs riches

On construit d'abord une oscillation riche, puis on la déforme dans le rack. Les anciens projets sonnent exactement pareil.

- **A et B choisissent chacun leur type** (écran 2, page Oscill, ligne Type) : Historique (l'oscillateur d'avant), Analogique, Table d'onde, FM, Formant, Bruit, Numérique sale, Excitation. Chaque type a **16 réglages** et garde ses valeurs quand on change de type.
- **Deux modules Contrôle sous le même écran** : le premier prend les réglages 1 à 8, le deuxième les réglages 9 à 16.
- **Page Base** : octave, accord, niveau, phase, départ (fixe, libre, au hasard), suit le clavier, enregistrer l'oscillateur.
- **Page Mélange** : sync B sur A dosable et sans grésillement, FM de B vers A, anneau A × B, Poly Mod (enveloppe ou B vers la hauteur, la forme ou la largeur de A), B en mode lent, sous-oscillateur sinus / carré / impulsion à −1 ou −2 octaves sous A ou B, enregistrer la source.
- **Page Figer** : la source seule devient un WAV avec sa note écrite dedans (note, boucle ou cycle unique). Le cycle unique s'ajoute à **Ma table**, une table d'onde faite de tes propres oscillations.
- **Presets d'oscillateur (.anksosc) et de source (.ankssrc)** dans la bibliothèque « ANKS Labs / MODULAR » (dans tes Documents).

## Nouveau dans 1.15.2 : la fenêtre remplit l'écran, 16 boucles, macros dessinées

- **Fenêtre de 1880 × 960** : elle remplit un écran 1920 × 1080 (la 4K de Windows grossie). Les deux écrans du haut sont plus hauts (une dizaine de lignes visibles) ; le logo et Voix & Master restent petits.
- **Sous le logo, 5 boutons directs** : Sortie, Relâchement, Vie, Transposition et **Niveau boucles**.
- **Le rack montre 6 modules entiers.** Les flèches ▲ ▼ (à droite de la barre Chaîne) avancent d'une rangée : 1 à 6, 3 à 8, 5 à 10. La molette sur le fond du rack fait pareil. Plus de barre de défilement.
- **16 pistes de boucles, 8 visibles.** Les flèches ▲ ▼ de la colonne (ou la molette) déplacent la fenêtre d'une piste : 1-8, 2-9 … 9-16. Chaque piste : Charger, **Play / Stop**, Mute, Solo, X. Une piste relancée attend le début de son cycle suivant (son « 1 ») pour repartir. Le bounce va dans la première piste libre des 16.
- **Macros : mode Dessin.** Le bouton **✎** d'une macro ouvre une fenêtre par-dessus le rack : la ligne de la macro sur 1 à 4 mesures, 16 pas par mesure.
  - Clic ou glisser : la barre du pas monte jusqu'à la souris (**escalier**).
  - **Courbe** : l'escalier lissé. **Points** : on pose des points reliés entre eux (clic droit ou Maj+clic pour enlever).
  - **Tout en bas / au milieu / en haut** : repartir d'une ligne droite.
  - Les **notes du séquenceur** sont marquées en rose, la tête de lecture avance.
  - **Dessin actif** éteint : retour au manuel. Le dessin est gardé dans le projet et les presets.
- Le son du synthé ne change pas ; les anciens projets gardent leurs 6 boucles (pistes 7 à 16 vides).

## Nouveau dans 1.15.1 : écrans plus clairs

- Les 4 boutons directs du moteur (**Sortie, Relâchement, Vie, Transposition**) sont sous le logo : ils agissent sur tout le synthé. L'écran 2 retrouve toute sa largeur.
- **Les flèches ▲ ▼ des écrans défilent** : un clic sur la bande de droite (moitié haute pour monter, moitié basse pour descendre), ou la molette sur cette bande. Toutes les lignes sont accessibles (Niveau B, Sync, Sous-oscillateur…), et on remonte quand on veut.
- Le titre dit sur quel oscillateur tu es : « Oscillateur A » sur l'écran 1, « Oscillateur B » sur l'écran 2.
- Le numéro de version sous le logo est à jour.

## Nouveau dans 1.15.0 : la Vie du châssis

Le synthé respire ; les anciens projets sans DÉRIVE sonnent exactement pareil (la Vie part éteinte).

- **Page Vie** (écran 2, qui s'étend sur l'écran 1) avec un interrupteur **Vie**, éteint au départ.
  - **Écran 1, vie de la source** : les oscillateurs A, B et le sous-oscillateur dérivent lentement de quelques centièmes, chacun à sa façon ; départ au hasard de la phase à chaque note ; légères variations de l'enveloppe et du niveau d'une note à l'autre.
  - **Écran 2, vie du rack** : c'est la DÉRIVE, sortie du rack, avec ses 7 réglages (Caractère Lent / Cible / Retour, Quantité, Vitesse, Hauteur, Modules, Départ au hasard, Écart entre voix). Elle agit sur les 10 emplacements.
- Le bouton direct **Vie** règle la Quantité de la vie du rack. Le bouton **Transposition** est actif : −24 à +24 demi-tons, sur toutes les sources.
- **Page Hauteur** : Transposition, **plage du bend** (±2 au départ, jusqu'à ±24), **molette de modulation** à envoyer où l'on veut (Vie, dérive des oscillateurs, niveau B, bruit, glissé, ou une des 8 macros). À zéro, la molette ne change rien ; à fond, le réglage atteint son maximum.
- **Macros** : nouvelle cible **Moteur** (Vie, transposition, plage du bend, oscillateurs, mélange, enveloppe, wave).
- **Anciens projets avec DÉRIVE** : elle passe dans la page Vie avec ses réglages (même son), l'emplacement se libère, les macros qui la visaient visent la page Vie. « Dérive » est grisé dans le menu des modules.
- Bus synthé préparé après le mélange des notes (vide : il recevra BANDE en 1.16).

## Nouveau dans 1.14.0 : les sources du châssis

Le synthé s'enrichit à la source ; les anciens projets sonnent exactement pareil (tout part coupé ou neutre).

- **Écran 1 = la wave**, **écran 2 = le châssis**. Une page peut **s'étendre sur l'autre écran** : l'écran prêté s'entoure d'ambre et dit qui l'occupe ; le bouton **Bibliothèque** (ou **Moteur**) le rend.
- **Bibliothèque** : tes dossiers de sons (plusieurs bibliothèques), parcourus dans leur arborescence réelle. **Molette** pour défiler avec **pré-écoute** des WAV, **double-clic** pour entrer dans un dossier ou charger un fichier.
- **Deux oscillateurs** (page Oscill : A sur l'écran 1, B sur l'écran 2) : forme, octave, accord, accord fin, largeur d'impulsion, niveau, phase. Page **Mélange** : bruit blanc → rose, sous-oscillateur, sync B sur A, épaisseur, glissé.
- **Page Wave** : début, fin, boucle, envers, stéréo, fondus, gain, accord, accord fin, **racine détectée toute seule** au chargement.
- **Enveloppe complète** : Attaque, Decay, Sustain, Relâchement (Sustain à 100 % au départ).
- **Modules Contrôle 1 et Contrôle 2** : 8 potards qui suivent la page de leur écran ; ils ne touchent pas au son.
- Le petit bouton direct « Accord » de l'écran Moteur s'appelle maintenant **Transposition**.

## Nouveau dans 1.13.0 : nouvelle disposition et rack de 10 emplacements

La fenêtre est réorganisée ; le son ne change pas.

- **Bandeau du haut en 4 cases** : logo et charge du processeur ; **écran Fichiers** (importer, oscillateur, boucle du WAV, bounce, presets) ; **écran Moteur** (niveaux, enveloppe, note d'origine, avec les boutons directs Sortie et Relâchement) ; **Voix & Master** (polyphonie, voix actives, niveau de sortie).
- **Les écrans** : des onglets et 5 lignes « nom … valeur ». ◀ ▶ changent de page, la molette ou un glisser change la valeur de la ligne, OK (ou double-clic) lance l'action de la ligne (importer, charger, sauver, bounce…).
- **Rack de 10 emplacements, A à J**, qui défile : on en voit 6 à la fois. La **barre Chaîne** au-dessus montre les 10 emplacements dans l'ordre ; un clic sur une étiquette amène au module.
- **Séquenceur fixe** en bas, **Niveau boucles** en haut de la colonne Boucles.
- **Taille de l'interface** 100 / 125 / 150 %, en haut de la case du logo, retenue d'une ouverture à l'autre.
- La note d'origine (l'ancienne « Racine ») s'affiche par son nom : Do 3, La 2…
- Les anciens projets et recettes s'ouvrent avec I et J vides. L'ordre des 10 emplacements est gardé dans le projet et dans les recettes de chaîne.
- Prochaines étapes : la vie du moteur (DÉRIVE dans l'écran Moteur), la transposition, puis la bibliothèque.

## Nouveau dans 1.12.3 : module KICK

Un nouveau module, **Kick (corps de kick)**, en fin de liste des modules. À chaque note, il fabrique son propre corps de kick : une onde grave qui part plus haut et retombe sur sa note en quelques millisecondes, le « poum » d'un vrai kick techno. Six potards : **Accord** (0 = deux octaves sous la note jouée : Do4 donne un corps à 65 Hz), **Balayage** (de combien la note part plus haut, jusqu'à +48 demi-tons), **Temps** (durée de la chute, 5 à 200 ms), **Courbe** (chute ronde ou sèche), **Longueur** (durée du coup), **Clic** (petite attaque). **Mix** au maximum = corps seul ; en le baissant, le son qui arrive (oscillateur, Impact, WAV) se pose par-dessus le corps. Le corps est mono. Saturation, Filtre, Double corps, Dérive et Bande se mettent après lui comme d'habitude. Le moteur ne change pas : les anciens projets sonnent pareil.

## Nouveau dans 1.12.2 : mode « Coupe » pour le séquenceur

Un bouton **Coupe** dans le bandeau du séquenceur 16 pas, comme sur une groovebox : chaque nouveau pas coupe la source de la note précédente (WAV, oscillateur, FM… fondu de 5 ms, sans clic), mais ses effets finissent de sonner (résonance du double corps, reverb et écho du FX Rack, grains, Freeze). Fini la « bouillie » quand un pad WAV de plusieurs secondes est joué à chaque pas : une seule source à la fois, la boucle reste propre et légère. Le clavier et le MIDI d'Ableton restent polyphoniques, pour les nappes. Éteint par défaut : les anciens projets jouent comme avant.

## Nouveau dans 1.12.1 : plus de notes fantômes, beaucoup moins de calcul

Le son ne change pas : c'est de l'intendance.

- **Les notes devenues inaudibles ne sont plus calculées.** Avant, une note relâchée restait calculée pendant toute la queue prévue de ses modules (jusqu'à 30 secondes, 6 avec la reverb du FX Rack), même quand on ne l'entendait plus. Ces « notes fantômes » remplissaient le compteur de voix et le processeur. Maintenant, une note relâchée qui reste sous −90 dB est arrêtée, après avoir attendu le retour d'un éventuel écho (Delay, écho du FX Rack, grains relus dans le passé ; un Freeze tenu n'est jamais coupé). Mesure : 20 secondes de jeu rythmique (3 coups par seconde, 8 modules dont une reverb) passent de 104 % à 29 % d'un cœur de processeur, et de 14 à 5 voix calculées en moyenne.
- **Les emplacements vides ne coûtent plus rien.** Une voix avec un rack presque vide coûte environ six fois moins.

Plus besoin de baisser la polyphonie pour soulager le processeur : la laisser à 16 ne coûte plus que les notes qu'on entend.

## Nouveau dans 1.12.0 : deux modules de vie, DÉRIVE et BANDE

Un moteur numérique est trop parfait : il sonne plat. Ces deux modules remettent de la vie, de façon presque inaudible seule, mais qu'on regrette quand on les coupe.

- **Dérive (vie du moteur)** ne traite pas le son. Placé dans n'importe quel emplacement (le dernier est le plus logique), il fait flotter très légèrement **la hauteur de la note** et **les réglages de tous les autres modules**, chacun avec son propre hasard. Chaque voix a sa propre vie et démarre déjà décalée. Trois caractères : **Lent** (façon température), **Cible** (glisse vers une valeur tirée au hasard), **Retour** (hasard doux qui revient toujours au centre). Réglages : Quantité, Vitesse, Hauteur, Modules, Départ (point de départ de l'onde au hasard, à baisser pour un kick net), Écart entre voix. Les réglages en crans ne bougent jamais, et un réglage posé à zéro reste éteint.
- **Bande magnétique** colore le son, à placer en fin de chaîne : Pousser, Chaleur (saturation douce), vitesse de bande en 4 crans (3,75 / 7,5 / 15 / 30 po/s : plus lent = aigus plus arrondis), Wow et Flutter très fins en bas de course, Souffle qui suit le volume, **Grave intact** (le sub reste propre), Abîmé (usure, coupé par défaut), Mix et Sortie.

Les anciens projets s'ouvrent à l'identique : aucun module existant ne change de son.

## Nouveau dans 1.11.5 : code rangé, son inchangé

Version de maintenance : aucun changement de son ni de fonctionnement. Le code est aéré (une instruction par ligne), les modules sont désignés par leur nom au lieu de numéros et l'écran de chaque module a ses propres fonctions. Le fichier `AGENTS.md` donne les règles de travail et la carte du programme aux assistants de code.

## Nouveau dans 1.11.4 : bounce vers l'accompagnement

Choisir **1, 2, 4 ou 8 mesures**, puis **Bounce → piste vide** dans le bandeau. La sortie stéréo du synthé, modules et macros compris, est enregistrée à partir de la prochaine mesure dans la première piste libre. Les boucles d'accompagnement sont exclues de la capture. Si la ligne est arrêtée, armer le bounce puis appuyer sur PLAY.

Après la capture, **Couper synthé** permet de laisser tourner les boucles et de libérer le calcul des voix pour préparer un autre son. La boucle est embarquée dans la création complète. Aucun fichier existant n'est écrasé. Maximum : 60 secondes et 32 Mo par capture ; STOP, changement de tempo ou réinitialisation audio annulent une capture incomplète.

## Synchronisation et disposition conservées

Les six boucles **suivent réellement le tempo du séquenceur en conservant leur hauteur**, grâce à un étirement WSOLA global. Le nombre de mesures est estimé au chargement ; corriger le champ **Mesures** si nécessaire. Une mesure correspond à quatre temps. Le BPM source affiché est dérivé de la durée du fichier et de ce nombre de mesures.

La disposition forme une grille : bandeau global sur toute la largeur, huit modules et séquenceur au centre, panneaux gauche et droit alignés exactement du haut des modules au bas du séquenceur. Le niveau des boucles et la polyphonie sont dans le bandeau. REC/Effacer/MIDI se placent à côté des macros.

## Un espace de travail pour sculpter le son

- **Au centre : huit emplacements interchangeables**, avec modules et potards de dimensions uniformes. Glisser les en-têtes pour changer l’ordre. Le bouton « … » expose les autres paramètres.
- **À gauche : six boucles d’accompagnement** WAV/AIFF, chargement, retrait, Mute, Solo et volume général. Elles démarrent et s’arrêtent avec PLAY/STOP du séquenceur. Synchronisation au tempo avec hauteur conservée ; indiquer la longueur musicale correcte dans Mesures. Le son reste hors des traitements du rack. Jusqu’à 60 secondes / 32 Mo par fichier.
- **À droite : huit macros**, quatre rangées de deux. Affectation au module et au paramètre, plage minimum/maximum, geste enregistré en boucle sur un cycle de 16 pas, ou LFO. Apprentissage MIDI pour les huit potards d’un MPK Mini MK3 ou un autre contrôleur CC.
- **En bas : la ligne simple de 16 pas**, avec hauteur par demi-ton et vélocité. La fenêtre réserve une marge sous les pas et s’adapte à l’écran.

## FX Rack : deux effets dans un emplacement

A → B ou B → A ; chaque effet peut être contourné ou laissé vide. Deux fois le même effet sont autorisés. Quatre commandes par effet en façade ; les commandes supplémentaires et le mix/niveau du rack sont dans « … ». Les cellules inutilisées restent libres.

Première sélection issue d’Airwindows, via la bibliothèque de Kick : **PurestDrive, Mackity, Highpass, Lowpass, Chorus, PurestEcho, Reverb et Mojo**. Ce sont des adaptations du code DSP double précision sous licence MIT, avec mémoires réinitialisées sans effacement massif à chaque note. Les crédits et les sources correspondantes sont fournis.

La bibliothèque principale propose **24 types sélectionnables** : Double corps, Filtre/EQ, Saturation, Granulaire, Décalage de fréquence, Freeze spectral, Semi-modulaire, Ring mod, Bitcrusher, Phaser, Peigne, FM, Wavetable, quatre traitements Surge, LPG, Texture slew, Saturation à mémoire, Suiveur assignable, FX Rack, Dérive et Bande magnétique. Les deux anciens modules Delay et Chorus restent lisibles pour la compatibilité ; leurs entrées sont désactivées pour les nouvelles sélections. Utiliser désormais le FX Rack pour ces effets.

Les huit emplacements restent libres. **Un ou deux moteurs forts, ou quatre selon la machine, accompagnés de FX Racks** constituent des points de départ, pas une répartition imposée. Huit voix restent le réglage initial conseillé.

## Sources et sauvegardes

Choisir un **WAV importé** ou l’**oscillateur à balayage continu** sinus → triangle → dent de scie → carré. FM et Wavetable en module s’adaptent à leur position et à la présence d’une entrée. La banque d’excitations intégrée a été retirée en 1.11.1 ; les anciens sons embarqués restent lisibles.

Une création complète sauvegarde le WAV, les boucles d’accompagnement embarquées, les modules, les macros, leurs mouvements et leurs CC, et la ligne de séquence. Les fichiers peuvent donc grossir selon les boucles chargées. Une recette de chaîne ou de module conserve les sources et l’accompagnement actuels.

Les anciens identifiants de paramètres sont conservés pour les automatisations. Les affectations des macros suivent les modules lors du changement d’ordre. Remplacer le type d’un module retire ses affectations ; si plusieurs macros pilotent la même commande, celle de numéro le plus élevé est prioritaire.

## Ressources : vérifier sur sa machine

**Mode_emploi.html est inclus dans le ZIP et fonctionne hors ligne.** Il contient les mesures moyennes, P99 et maximales à une et huit voix, la machine de référence et les mesures des effets Airwindows / du contexte complet, ainsi que le coût de six boucles en lecture native et synchronisées.

Un pourcentage de budget audio indique le temps de calcul d’un bloc sur cette machine, pas un pourcentage universel valable sur tous les PC. Les effets du rack se calculent par voix ; les six lecteurs de boucles et les huit sources de modulation sont globaux. Une réverbération peut coûter davantage qu’un filtre, et moduler un paramètre coûteux peut augmenter le travail de son moteur. Les mémoires des FX Racks sont préparées hors traitement audio ; elles peuvent augmenter sensiblement la RAM utilisée quand plusieurs racks sont présents.

Les combinaisons peuvent produire des textures intéressantes, mais aussi de la saturation ou des résultats brouillés. La version reste expérimentale. Le compteur Audio / Pic / Retards permet de surveiller la marge réelle.

## Sources, compilation, licences

C++20, CMake 3.22+, Visual Studio C++ x64 et Python 3. Lancer Construire_Windows.ps1 : il récupère JUCE 8.0.6 à la révision épinglée, compile les tests, le VST3 et l’application autonome, mesure les traitements et génère le manuel. Il ne copie rien dans les dossiers système.

Projet distribué sous **AGPL-3.0-or-later**. Lire LICENSE et THIRD_PARTY_NOTICES.md. Les sources exactes, dépendances et scripts figurent dans chaque tag. Airwindows : Chris Johnson, MIT ; Surge/SST : licences dans third_party/surge ; TONE historique : adaptation indépendante de RMC7, pas le moteur propriétaire Roland ZEN-Core.

Versions : 1.11.1 → 1.11.2 → 1.11.3 → 1.11.4 → 1.11.5 → 1.12.0 → 1.12.1 → 1.12.3 → 1.13.0 → 1.14.0 → 1.15.0 → 1.15.1 → **1.15.2**, etc.
