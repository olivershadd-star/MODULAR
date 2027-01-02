# ANKS LABS / MODULAR 1.18.0

Nouveau 1.18.0 : **la Vie du moteur**. Un seul bouton, **Vie**, sous le logo. Il ne fait pas bouger les
reglages : il rend le circuit des oscillateurs imparfait. Chaque voix a ses petits defauts, le moteur
chauffe lentement, l'alimentation flechit quand ca joue fort, le melange et l'ampli resistent, un souffle
tres bas traverse le tout. Tout agit sur tout, et aucun tour de boucle n'est la copie d'un autre. Les
briques ne bougent plus avec la Vie. A zero, le moteur est exactement celui d'avant. Les nouveaux sons
partent a 35 % ; les anciens projets gardent cette Vie a zero. Aussi dans MODULAR OSC pour la Maschine+.

Nouveau 1.17.7 : **ecoute preparee de l'arrangement**. Depuis la page Arrangeur,
Preparer calcule les variantes hors du traitement audio. Lire tout ou Depuis le bloc
permet d'ecouter le montage, avec boucle et arret progressif. Les sources et le mix
par piste sont figes dans cette ecoute ; le master reste reglable en direct.
Apres modification du son ou du tempo, preparer de nouveau. Aucun rack n'est recharge
dans le traitement audio. Les projets et les trois editions Maschine+ sont conserves.
[Portee et verification du lot 6B](docs/VALIDATION_ARRANGEUR_6B.md).

Nouveau 1.17.6 : **MODULAR pour la Maschine+ en trois VST**. MODULAR OSC (les deux oscillateurs et
leurs 16 reglages chacun), MODULAR ZCR (le moteur complet de la RMC7 : 328 sons, 4 couches, 29 effets)
et MODULAR BRIQUE (les 23 briques dans un seul effet, a empiler derriere n'importe quel son). Ils
remplacent MODULAR M+ et les cinq briques separees de la 1.17.4. MODULAR pour Windows ne change pas.
[Installation et pages de potards](docs/MASCHINE_PLUS.md).

Nouveau 1.17.5 : **premier volet de l'arrangeur : le montage des blocs**.
Depuis **Var. > Arrangeur**, organisez jusqu'a 128 occurrences : variante, pattern,
longueur au pas, repetitions, nom, couleur et deplacement par glisser-deposer.
Reutiliser garde le lien ; Creer variation detache la construction. Le Song existant
s'importe par copie, avec annulation/refaire. Le montage est sauvegarde dans le projet.
**Ce volet prepare le montage ; il ne joue pas encore l'enchainement des variantes.**
La lecture actuelle reste celle du pattern ou du Song existant. Le moteur audio et les briques Maschine+
sont conserves. [Portee et verification du lot 6A](docs/VALIDATION_ARRANGEUR_6A.md).

Nouveau 1.17.4 : **cinq briques separees pour la Maschine+**. Double corps, Granulaire,
Filtre, Saturation et Bitcrusher deviennent des effets a empiler et a deplacer derriere
n'importe quel son de la Maschine (Massive, un sample, un kick...). Meme calcul que dans
le rack. MODULAR pour Windows et MODULAR M+ ne changent pas.
[Installation et pages de potards](docs/MASCHINE_PLUS.md).

Nouveau 1.17.3 : **copier une piste audio entre variantes**, au meme numero, depuis
le menu Var. Audio, construction de bounce, region et sequence de la piste sont
recuperes sans rappeler tout le projet. La console, les autres pistes et les racks
Live courants sont conserves. Copie a l'arret, avec confirmation si la destination
contient deja de l'audio. Le rack aval de la piste 1 accompagne sa copie.
[Utilisation et verification du lot 5B](docs/VALIDATION_COPIE_PISTE_5B.md).

Nouveau 1.17.2 : **variantes independantes a l'arret**, jusqu'a seize constructions
par projet, accessibles par le bouton Var. de la barre superieure. Dupliquer,
modifier, rebouncer puis revenir a l'original. Les racks Live, sources, sequences,
macros et bounces sont propres a la variante ; la console et le mastering restent
communs. Les variantes partagent les donnees audio identiques dans leur table de
ressources, sans faire tourner de moteurs supplementaires.
[Portee et verification du lot 5A](docs/VALIDATION_VARIANTES_5A.md).

Nouveau 1.17.1 : **Contrôle Suite pour les familles de modules audio**, quatre banques
renommables de huit macros par rack Live et **deux mémoires de réglages A/B par module**.
Les 32 macros restent actives ensemble ; changer la banque affichée ne change pas le son.
Le MIDI utilise un rattrapage de valeur au changement de banque. Les liens suivent
l'instance, y compris après déplacement, rappel et bounce ; un remplacement demande
une nouvelle liaison. Les anciens paramètres VST conservent leur identifiant et leur index.
[Utilisation et validation du lot 4](docs/VALIDATION_CONTROLES_4.md).

Nouveau 1.17.0 : **deux racks Live A/B indépendants et polyphoniques**.
Chaque rack conserve sa source, ses modules et ses macros. Le transport et le master
restent communs. **Figer le rack** bounce la construction sélectionnée puis coupe
son calcul, en conservant l'autre rack. B est désactivé par défaut ; canal MIDI 2
quand il est actif. Sa ligne 16 pas rejoint le transport commun.
[Utilisation et portée](docs/VALIDATION_LIVE_3.md). Le ZIP inclut les mesures comparées
CPU/mémoire de la machine de compilation (`performance-live-pair.csv`).

Nouveau 1.16.14 : **premier rack aval sur la piste audio 1**. Le bouton Rack ouvre
un traitement Filtre/Saturation et un FX Rack A/B, avec inversion de l'ordre.
Une WAV importée et un bounce passent par le même insert, avant la console.
Pendant Reprendre, la construction remplace le fichier et traverse cet insert
une seule fois. Rebouncer conserve le rack aval et capture la source avant lui.
Le rack est éteint par défaut ; les anciennes sessions conservent leur lecture.
[Portée et validation du lot 2](docs/VALIDATION_RACK_AVAL_2.md).

Nouveau 1.16.13 : **raccords du sampler**. Dans les nouveaux modes de lecture,
le fondu de redéclenchement poursuit réellement l'ancienne lecture pendant 2 ms,
avec sa région, sa hauteur et son enveloppe. Les retriggers rapprochés restent
limités à deux lecteurs, sans allocation audio ni copie du mixeur. Les préparations
WSOLA que la lecture sortante n'atteindra jamais sont évitées. Le mode Auto
historique et les formats de sauvegarde sont conservés. Voir la
[validation du lot 1B](docs/VALIDATION_SAMPLER_1B.md) et les cas réels encore à vérifier.

Nouveau 1.16.12 : **Contrôle Suite — premier prototype Granulaire**. Dans un module
Contrôle 1 ou 2, **Écran / Suite** permet de compléter un granulaire avec ses réglages
avancés existants (douceur, parcours, fenêtre). La liaison reste sur la même instance
quand on déplace le rack. Après suppression de la cible, il faut la relier explicitement.
Les modes écran historiques et les paramètres audio restent inchangés. Voir le
[suivi du plan](docs/ARCHITECTURE_SUIVI.md) pour les étapes suivantes.

Nouveau 1.16.11 : **console et jeu des boucles**. La console propose gain d'entree,
EQ grave/medium/aigu, faders et vumetres stereo gradues avec cretes et CLIP. Le
sequenceur adopte les couleurs de Modular. **Editer**, sur une boucle, ouvre sa
forme d'onde ; debut et fin se glissent dans le graphique et peuvent etre poses
sur les pas selectionnes. Les modes Continue, Redeclenchement et Tenue rendent
le jeu de la boucle explicite. Les anciens projets restent neutres en mode Auto.

Nouveau 1.16.10 : **bounces rééditables**. Chaque nouveau bounce conserve sa source,
son rack, ses macros et sa séquence de synthé. **Reprendre**, sur la piste, rappelle
cette construction sans restaurer les autres pistes ni le mixage. **Rebouncer**
remplace ensuite cette même piste et actualise son état ; l'ancien audio reste intact
si la capture échoue ou est annulée. **Audio** permet de revenir à l'ancien rendu.
Les constructions sont embarquées dans la création complète. Les anciens bounces
sans état et les boucles importées restent lisibles, sans bouton de rappel actif.

**Instrument de sound design expérimental — gratuit — Windows x64, application autonome et VST3.**
Une source (wave, oscillateurs riches ou moteur ZCR) passe dans un rack de 10 modules, avec la vie du châssis,
un séquenceur Kinétakt, 15 pistes audio, une table de mixage, un master et 8 macros qu'on peut dessiner.

[**⬇ TÉLÉCHARGER LA DERNIÈRE VERSION WINDOWS (ZIP)**](https://github.com/olivershadd-star/MODULAR/releases/latest/download/MODULAR-Windows-x64.zip)

[**⬇ MODULAR POUR LA MASCHINE+ (ZIP, expérimental)**](https://github.com/olivershadd-star/MODULAR/releases/latest/download/MODULAR-MaschinePlus-Linux-x64.zip) — [notice](docs/MASCHINE_PLUS.md)

[Toutes les versions](https://github.com/olivershadd-star/MODULAR/releases) ·
[Mode d’emploi](docs/MODE_EMPLOI.md) ·
[Presets Atelier](docs/PRESETS_ATELIER.csv) ·
[Licence](LICENSE) ·
[Crédits](THIRD_PARTY_NOTICES.md) ·
[Compilation et tests](https://github.com/olivershadd-star/MODULAR/actions)

## Installer

1. Télécharger le ZIP ci-dessus, puis clic droit → **Extraire tout**.
2. **Sans rien installer** : ouvrir `Standalone/Modular.exe`. Choisir la sortie audio dans **Options** si besoin.
3. **Dans Ableton (ou un autre hôte)** : copier le dossier `Modular.vst3` dans `C:\Program Files\Common Files\VST3`,
   puis relancer l’analyse des plugins. Il apparaît chez l’éditeur **ANKS Labs**.
4. Le fichier `Mode_emploi.html`, dans le ZIP, se lit hors ligne.

Aucun clavier MIDI n’est obligatoire ; un MPK Mini ou tout contrôleur MIDI se branche sur les macros et la molette.

## Ce qu’il y a dedans (1.17.0)

| Partie | Contenu |
|---|---|
| **Sources** (au choix) | **Wave** : bibliothèque de tes dossiers avec pré-écoute, début / fin / boucle / envers, racine détectée, bouton Clear. **Oscillateurs** A et B, 15 types chacun (Historique, Analogique, Table d’onde, FM, Formant, Bruit, Numérique sale, Excitation, Super, Replieur, Distorsion de phase, Additif, Corde, Métal, Machine à cordes), bruit, sous-oscillateur, sync, FM, anneau. **ZCR** : les 200 presets sombres de la RMC7. |
| **Châssis** | Enveloppe ADSR, glissé, transposition ±24, plage du bend, molette de modulation assignable, page **Vie** (vie de la source et vie du rack), page **Figer** (la source en WAV). |
| **Rack par moteur Live** | 10 emplacements (A à J), 6 visibles : Double corps, Filtre / EQ, Saturation, Granulaire, Décalage de fréquence, Freeze spectral, Semi-modulaire, Ring mod, Bitcrusher, Phaser, Peigne, FM, Wavetable, 4 modules Surge, LPG, Texture slew, Saturation à mémoire, Suiveur, **FX Rack** (Airwindows), Bande magnétique, Kick, Contrôle 1 et 2. |
| **Séquence** | Ligne simple de 16 pas, ou **Kinétakt** : 15 pistes audio + la piste 16 pour le synthé, 64 pas, conditions, micro-timing, locks, scènes, patterns A–P et Song. |
| **Audio** | Pistes de boucles calées au tempo (hauteur conservée), Play / Stop au début du cycle, bounce du synthé vers une piste libre. |
| **Mixage et master** | Console : volume, balance, mute / solo, vumètres. Master : compresseur et limiteur stéréo (éteints au départ). |
| **Macros** | 8 macros : manuel, geste enregistré, LFO ou **dessin** (escaliers, trait libre, points courbes, lissage, notes du séquenceur en repère). Apprentissage MIDI. |
| **Sons** | 30 presets **Atelier** en 5 familles, presets d’oscillateur et de source, création complète qui embarque tout. |

## Nouveautés récentes

### 1.16.9 — MODULAR M+ pour la Maschine+
Une édition **MODULAR M+** pour la **Maschine+** (système 2.4.0, plugins de la carte SD) : même moteur, compilé pour
Linux x86-64 sans AVX, sans fenêtre. **64 potards nommés en 8 pages** (Source, Osc A, Osc B, Double corps, Granulaire,
Env & Vie, Mélange, Sortie). Son de départ : oscillateurs Analogique → Double corps → Granulaire, 6 voix. Deuxième ZIP
dans les Releases : `MODULAR-MaschinePlus-Linux-x64.zip`. Installation : [notice Maschine+](docs/MASCHINE_PLUS.md).
Première version, pas encore essayée sur une vraie Maschine+. Le MODULAR Windows ne change pas.

### 1.16.8 — ZCR, la troisième source
**ZCR** rejoint **Wave** et **Oscillateurs**. Le moteur TONE de la RMC7 joue ses **200 presets sombres originaux**
(DARK BASS, INDUS, DRONE, METAL, DIST LEAD, FM DARK, ATMOS, ORGANIC), sans MFX. Écran A : le preset et ses réglages ;
écran B : les 200 sons. Le son passe ensuite dans les modules. Les trois sources sont exclusives. Anciens projets et
anciens sons TONE conservés.

### 1.16.7 — Compresseur et limiteur du master
**Voix & Master → Comp / Lim** : compression et limiteur stéréo sur le mix complet (synthé + pistes audio),
automatisables, bypass général, mesures de réduction de gain, sans latence. Éteints par défaut. Pour protéger la sortie :
**Limiteur actif**, plafond à **−1 dBFS**. Le bounce du synthé reste pris avant la console et le master.
Bande et Chorus du master : réservés, pas encore actifs.

### 1.16.6 — Deux écrans, douze menus
Les deux écrans forment une seule zone. Douze menus toujours visibles : Bibliothèque, Wave, Bounce, Presets, Atelier,
Oscillateurs à gauche ; Mélange, Enveloppe, Niveaux, Hauteur, Vie, Figer à droite. Chaque menu commence sur A puis
utilise B si besoin. Bibliothèque : banques et dossiers sur A, contenu sur B ; un clic charge un WAV, un nouveau clic
le retire. Oscillateurs : A et B face à face. Play / Stop osc., Clear et Importer regroupés côté A.

### 1.16.5 — Kinétakt dans Modular
Le bouton **Kinetakt** du bandeau des pas ouvre le séquenceur Kinétakt à la place du rack ; **Rack** ramène aux modules
sans arrêter la lecture. Pistes **1–15** : les pistes audio ; piste **16** : le synthé (ses 8 commandes pilotent les
8 macros). 64 pas par piste, longueurs et vitesses indépendantes, accords, vélocités, conditions, micro-timing,
retriggers, locks, slides, LFO, scènes, patterns A–P et Song. Un seul moteur audio, celui de Modular.

### 1.16.4 — Éditeur de dessin des macros
Huit onglets, paliers, trait libre, points avec courbures, sélection multiple, pinceaux rythmiques. Lissage progressif
(arrondir, puis atténuer vers le niveau moyen), copier / coller, annuler / rétablir, transformations, verrouillage.
L’enregistrement au potard reste indépendant.

### 1.16.3 — Mixage et presets Atelier
**Mixage** ouvre la console des pistes audio, du synthé et du master. **Presets** ouvre les 30 sons **Atelier** en cinq
familles, chacun avec huit macros aux plages limitées. Charger un son garde les boucles, le mixage, la séquence et les
affectations MIDI. Voir [la banque](docs/PRESETS_ATELIER.csv).

<details>
<summary><b>Versions précédentes (1.11.4 à 1.16.2)</b></summary>

### Nouveau dans 1.16.2 : Clear, Play / Stop des oscillateurs, écrans A / B, volume des boucles

- **Bouton Clear** (écran 1, à côté d'Importer) : la wave est vidée. Le synthé se tait ; le séquenceur et les boucles continuent.
- **Play / Stop osc.** (écran 2, en haut) : la ligne Source disparaît. **Play** : les oscillateurs jouent, et les deux écrans passent sur les oscillateurs. **Stop** : la wave seule.
- **Wave et oscillateurs ensemble** : avec Play, la wave chargée joue aussi, à son niveau (page Mélange, ligne **Niveau wave**, tout en bas = coupée).
- **Oscillateur A / Oscillateur B face à face** : écran 1 = A, écran 2 = B, mêmes lignes dans le même ordre (Type, ses 16 réglages, puis octave, accord, niveau, phase, départ, suit le clavier, enregistrer). Le titre dit le type (« Oscillateur A · Super »). La page Base disparaît (elle est dans chaque oscillateur). **↩ Retour** ramène à la page d'avant.
- **Un nouveau projet part en Analogique** (son riche). Les anciens projets restent en Historique et sonnent pareil.
- **Volume par piste de boucle** : une glissière sur chacune des 16 lignes (double-clic = 0 dB), gardée dans le projet.
- Corrections : plus de « clic » de l'ancienne source juste après Clear ; lecture hors table de l'unisson à 2 ou 3 voix (sans effet audible).

### Nouveau dans 1.16.1 : les 7 oscillateurs moyens et lourds

Il y a maintenant **15 types** au choix pour A et pour B. Chacun a ses 16 réglages.

- **Super** : jusqu'à 7 voix désaccordées (scie, carré ou sinus) ; écart et sa courbe, niveaux du centre et des côtés, dérive, octave une voix sur deux, et un **essaim** où les voix apparaissent et disparaissent au hasard.
- **Replieur** : un triangle à pente, un sinus ou une scie plié sur lui-même (façon Buchla), puis 8 façonneurs (tanh, dur, plis multiples, redresseur, bits…). Il se retient tout seul dans les aigus pour rester propre.
- **Distorsion de phase** : les formes du Casio CZ (scie, carré, impulsion, double sinus, scie-impulsion) et ses 3 résonances ; un triangle peut pousser la phase ; unisson.
- **Additif** : jusqu'à 32 harmoniques ; pente, paires / impaires, une bosse qui balaie, étirement (son de cloche), trous, scintillement, octave dessous.
- **Corde** : une corde pincée ou frottée, 8 façons de l'exciter, raideur, position du pincement, deuxième corde désaccordée et couplée, saturation dans la boucle.
- **Métal** : 8 résonances accordées comme une cloche, un gong, une plaque, un tuyau, une barre, une cloche fêlée, du fer-blanc ou une enclume ; battements, tenue, position de frappe.
- **Machine à cordes** : scies et carrés en 16', 8', 4', 2', registres, accord fixe ajouté à la note, ensemble façon Solina, attaque douce, bruit d'archet.

Les réglages de la 1.16.0 gardent leur place dans Ableton : les automations déjà faites restent sur les bons réglages.

### Nouveau dans 1.16.0 : oscillateurs riches

On construit d'abord une oscillation riche, puis on la déforme dans le rack. Les anciens projets sonnent exactement pareil.

- **A et B choisissent chacun leur type** (écran 2, page Oscill, ligne Type) : Historique (l'oscillateur d'avant), Analogique, Table d'onde, FM, Formant, Bruit, Numérique sale, Excitation. Chaque type a **16 réglages** et garde ses valeurs quand on change de type.
- **Deux modules Contrôle sous le même écran** : le premier prend les réglages 1 à 8, le deuxième les réglages 9 à 16.
- **Page Base** : octave, accord, niveau, phase, départ (fixe, libre, au hasard), suit le clavier, enregistrer l'oscillateur.
- **Page Mélange** : sync B sur A dosable et sans grésillement, FM de B vers A, anneau A × B, Poly Mod (enveloppe ou B vers la hauteur, la forme ou la largeur de A), B en mode lent, sous-oscillateur sinus / carré / impulsion à −1 ou −2 octaves sous A ou B, enregistrer la source.
- **Page Figer** : la source seule devient un WAV avec sa note écrite dedans (note, boucle ou cycle unique). Le cycle unique s'ajoute à **Ma table**, une table d'onde faite de tes propres oscillations.
- **Presets d'oscillateur (.anksosc) et de source (.ankssrc)** dans la bibliothèque « ANKS Labs / MODULAR » (dans tes Documents).

### Nouveau dans 1.15.2 : la fenêtre remplit l'écran, 16 boucles, macros dessinées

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

### Nouveau dans 1.15.1 : écrans plus clairs

- Les 4 boutons directs du moteur (**Sortie, Relâchement, Vie, Transposition**) sont sous le logo : ils agissent sur tout le synthé. L'écran 2 retrouve toute sa largeur.
- **Les flèches ▲ ▼ des écrans défilent** : un clic sur la bande de droite (moitié haute pour monter, moitié basse pour descendre), ou la molette sur cette bande. Toutes les lignes sont accessibles (Niveau B, Sync, Sous-oscillateur…), et on remonte quand on veut.
- Le titre dit sur quel oscillateur tu es : « Oscillateur A » sur l'écran 1, « Oscillateur B » sur l'écran 2.
- Le numéro de version sous le logo est à jour.

### Nouveau dans 1.15.0 : la Vie du châssis

Le synthé respire ; les anciens projets sans DÉRIVE sonnent exactement pareil (la Vie part éteinte).

- **Page Vie** (écran 2, qui s'étend sur l'écran 1) avec un interrupteur **Vie**, éteint au départ.
  - **Écran 1, vie de la source** : les oscillateurs A, B et le sous-oscillateur dérivent lentement de quelques centièmes, chacun à sa façon ; départ au hasard de la phase à chaque note ; légères variations de l'enveloppe et du niveau d'une note à l'autre.
  - **Écran 2, vie du rack** : c'est la DÉRIVE, sortie du rack, avec ses 7 réglages (Caractère Lent / Cible / Retour, Quantité, Vitesse, Hauteur, Modules, Départ au hasard, Écart entre voix). Elle agit sur les 10 emplacements.
- Le bouton direct **Vie** règle la Quantité de la vie du rack. Le bouton **Transposition** est actif : −24 à +24 demi-tons, sur toutes les sources.
- **Page Hauteur** : Transposition, **plage du bend** (±2 au départ, jusqu'à ±24), **molette de modulation** à envoyer où l'on veut (Vie, dérive des oscillateurs, niveau B, bruit, glissé, ou une des 8 macros). À zéro, la molette ne change rien ; à fond, le réglage atteint son maximum.
- **Macros** : nouvelle cible **Moteur** (Vie, transposition, plage du bend, oscillateurs, mélange, enveloppe, wave).
- **Anciens projets avec DÉRIVE** : elle passe dans la page Vie avec ses réglages (même son), l'emplacement se libère, les macros qui la visaient visent la page Vie. « Dérive » est grisé dans le menu des modules.
- Bus synthé préparé après le mélange des notes (vide : il recevra BANDE en 1.16).

### Nouveau dans 1.14.0 : les sources du châssis

Le synthé s'enrichit à la source ; les anciens projets sonnent exactement pareil (tout part coupé ou neutre).

- **Écran 1 = la wave**, **écran 2 = le châssis**. Une page peut **s'étendre sur l'autre écran** : l'écran prêté s'entoure d'ambre et dit qui l'occupe ; le bouton **Bibliothèque** (ou **Moteur**) le rend.
- **Bibliothèque** : tes dossiers de sons (plusieurs bibliothèques), parcourus dans leur arborescence réelle. **Molette** pour défiler avec **pré-écoute** des WAV, **double-clic** pour entrer dans un dossier ou charger un fichier.
- **Deux oscillateurs** (page Oscill : A sur l'écran 1, B sur l'écran 2) : forme, octave, accord, accord fin, largeur d'impulsion, niveau, phase. Page **Mélange** : bruit blanc → rose, sous-oscillateur, sync B sur A, épaisseur, glissé.
- **Page Wave** : début, fin, boucle, envers, stéréo, fondus, gain, accord, accord fin, **racine détectée toute seule** au chargement.
- **Enveloppe complète** : Attaque, Decay, Sustain, Relâchement (Sustain à 100 % au départ).
- **Modules Contrôle 1 et Contrôle 2** : 8 potards qui suivent la page de leur écran ; ils ne touchent pas au son.
- Le petit bouton direct « Accord » de l'écran Moteur s'appelle maintenant **Transposition**.

### Nouveau dans 1.13.0 : nouvelle disposition et rack de 10 emplacements

La fenêtre est réorganisée ; le son ne change pas.

- **Bandeau du haut en 4 cases** : logo et charge du processeur ; **écran Fichiers** (importer, oscillateur, boucle du WAV, bounce, presets) ; **écran Moteur** (niveaux, enveloppe, note d'origine, avec les boutons directs Sortie et Relâchement) ; **Voix & Master** (polyphonie, voix actives, niveau de sortie).
- **Les écrans** : des onglets et 5 lignes « nom … valeur ». ◀ ▶ changent de page, la molette ou un glisser change la valeur de la ligne, OK (ou double-clic) lance l'action de la ligne (importer, charger, sauver, bounce…).
- **Rack de 10 emplacements, A à J**, qui défile : on en voit 6 à la fois. La **barre Chaîne** au-dessus montre les 10 emplacements dans l'ordre ; un clic sur une étiquette amène au module.
- **Séquenceur fixe** en bas, **Niveau boucles** en haut de la colonne Boucles.
- **Taille de l'interface** 100 / 125 / 150 %, en haut de la case du logo, retenue d'une ouverture à l'autre.
- La note d'origine (l'ancienne « Racine ») s'affiche par son nom : Do 3, La 2…
- Les anciens projets et recettes s'ouvrent avec I et J vides. L'ordre des 10 emplacements est gardé dans le projet et dans les recettes de chaîne.
- Prochaines étapes : la vie du moteur (DÉRIVE dans l'écran Moteur), la transposition, puis la bibliothèque.

### Nouveau dans 1.12.3 : module KICK

Un nouveau module, **Kick (corps de kick)**, en fin de liste des modules. À chaque note, il fabrique son propre corps de kick : une onde grave qui part plus haut et retombe sur sa note en quelques millisecondes, le « poum » d'un vrai kick techno. Six potards : **Accord** (0 = deux octaves sous la note jouée : Do4 donne un corps à 65 Hz), **Balayage** (de combien la note part plus haut, jusqu'à +48 demi-tons), **Temps** (durée de la chute, 5 à 200 ms), **Courbe** (chute ronde ou sèche), **Longueur** (durée du coup), **Clic** (petite attaque). **Mix** au maximum = corps seul ; en le baissant, le son qui arrive (oscillateur, Impact, WAV) se pose par-dessus le corps. Le corps est mono. Saturation, Filtre, Double corps, Dérive et Bande se mettent après lui comme d'habitude. Le moteur ne change pas : les anciens projets sonnent pareil.

### Nouveau dans 1.12.2 : mode « Coupe » pour le séquenceur

Un bouton **Coupe** dans le bandeau du séquenceur 16 pas, comme sur une groovebox : chaque nouveau pas coupe la source de la note précédente (WAV, oscillateur, FM… fondu de 5 ms, sans clic), mais ses effets finissent de sonner (résonance du double corps, reverb et écho du FX Rack, grains, Freeze). Fini la « bouillie » quand un pad WAV de plusieurs secondes est joué à chaque pas : une seule source à la fois, la boucle reste propre et légère. Le clavier et le MIDI d'Ableton restent polyphoniques, pour les nappes. Éteint par défaut : les anciens projets jouent comme avant.

### Nouveau dans 1.12.1 : plus de notes fantômes, beaucoup moins de calcul

Le son ne change pas : c'est de l'intendance.

- **Les notes devenues inaudibles ne sont plus calculées.** Avant, une note relâchée restait calculée pendant toute la queue prévue de ses modules (jusqu'à 30 secondes, 6 avec la reverb du FX Rack), même quand on ne l'entendait plus. Ces « notes fantômes » remplissaient le compteur de voix et le processeur. Maintenant, une note relâchée qui reste sous −90 dB est arrêtée, après avoir attendu le retour d'un éventuel écho (Delay, écho du FX Rack, grains relus dans le passé ; un Freeze tenu n'est jamais coupé). Mesure : 20 secondes de jeu rythmique (3 coups par seconde, 8 modules dont une reverb) passent de 104 % à 29 % d'un cœur de processeur, et de 14 à 5 voix calculées en moyenne.
- **Les emplacements vides ne coûtent plus rien.** Une voix avec un rack presque vide coûte environ six fois moins.

Plus besoin de baisser la polyphonie pour soulager le processeur : la laisser à 16 ne coûte plus que les notes qu'on entend.

### Nouveau dans 1.12.0 : deux modules de vie, DÉRIVE et BANDE

Un moteur numérique est trop parfait : il sonne plat. Ces deux modules remettent de la vie, de façon presque inaudible seule, mais qu'on regrette quand on les coupe.

- **Dérive (vie du moteur)** ne traite pas le son. Placé dans n'importe quel emplacement (le dernier est le plus logique), il fait flotter très légèrement **la hauteur de la note** et **les réglages de tous les autres modules**, chacun avec son propre hasard. Chaque voix a sa propre vie et démarre déjà décalée. Trois caractères : **Lent** (façon température), **Cible** (glisse vers une valeur tirée au hasard), **Retour** (hasard doux qui revient toujours au centre). Réglages : Quantité, Vitesse, Hauteur, Modules, Départ (point de départ de l'onde au hasard, à baisser pour un kick net), Écart entre voix. Les réglages en crans ne bougent jamais, et un réglage posé à zéro reste éteint.
- **Bande magnétique** colore le son, à placer en fin de chaîne : Pousser, Chaleur (saturation douce), vitesse de bande en 4 crans (3,75 / 7,5 / 15 / 30 po/s : plus lent = aigus plus arrondis), Wow et Flutter très fins en bas de course, Souffle qui suit le volume, **Grave intact** (le sub reste propre), Abîmé (usure, coupé par défaut), Mix et Sortie.

Les anciens projets s'ouvrent à l'identique : aucun module existant ne change de son.

### Nouveau dans 1.11.5 : code rangé, son inchangé

Version de maintenance : aucun changement de son ni de fonctionnement. Le code est aéré (une instruction par ligne), les modules sont désignés par leur nom au lieu de numéros et l'écran de chaque module a ses propres fonctions. Le fichier `AGENTS.md` donne les règles de travail et la carte du programme aux assistants de code.

### Nouveau dans 1.11.4 : bounce vers l'accompagnement

Choisir **1, 2, 4 ou 8 mesures**, puis **Bounce → piste vide** dans le bandeau. La sortie stéréo du synthé, modules et macros compris, est enregistrée à partir de la prochaine mesure dans la première piste libre. Les boucles d'accompagnement sont exclues de la capture. Si la ligne est arrêtée, armer le bounce puis appuyer sur PLAY.

Après la capture, **Couper synthé** permet de laisser tourner les boucles et de libérer le calcul des voix pour préparer un autre son. La boucle est embarquée dans la création complète. Aucun fichier existant n'est écrasé. Maximum : 60 secondes et 32 Mo par capture ; STOP, changement de tempo ou réinitialisation audio annulent une capture incomplète.

</details>

## Bon à savoir

- Les **anciens projets** s’ouvrent avec le même son : chaque nouveauté part éteinte ou neutre pour eux.
- Les **identifiants des réglages** ne changent jamais : les automations Ableton restent sur les bons potards.
- MODULAR reste **expérimental** : certaines combinaisons de modules donnent des textures superbes, d’autres saturent ou
  brouillent. Le compteur **Processeur / pic / retards**, sous le logo, montre la marge réelle de ta machine.

## FX Rack : deux effets dans un emplacement

A → B ou B → A ; chaque effet peut être contourné ou laissé vide. Deux fois le même effet sont autorisés. Quatre commandes par effet en façade ; les commandes supplémentaires et le mix/niveau du rack sont dans « … ». Les cellules inutilisées restent libres.

Première sélection issue d’Airwindows, via la bibliothèque de Kick : **PurestDrive, Mackity, Highpass, Lowpass, Chorus, PurestEcho, Reverb et Mojo**. Ce sont des adaptations du code DSP double précision sous licence MIT, avec mémoires réinitialisées sans effacement massif à chaque note. Les crédits et les sources correspondantes sont fournis.

Le FX Rack remplace les anciens modules Delay et Chorus : ils restent lisibles dans les anciens projets mais ne se
choisissent plus. La Dérive est devenue la page **Vie** du châssis (1.15.0).

Les 10 emplacements restent libres. **Un ou deux moteurs forts accompagnés de FX Racks** sont un bon point de départ,
pas une règle.

## Ressources : vérifier sur sa machine

**Mode_emploi.html est inclus dans le ZIP et fonctionne hors ligne.** Il contient les mesures moyennes, P99 et maximales à une et huit voix, la machine de référence et les mesures des effets Airwindows / du contexte complet, ainsi que le coût des boucles en lecture native et synchronisées.

Un pourcentage de budget audio indique le temps de calcul d’un bloc sur cette machine, pas un pourcentage universel valable sur tous les PC. Les effets du rack se calculent par voix ; les lecteurs de boucles et les huit sources de modulation sont globaux. Une réverbération peut coûter davantage qu’un filtre, et moduler un paramètre coûteux peut augmenter le travail de son moteur. Les mémoires des FX Racks sont préparées hors traitement audio ; elles peuvent augmenter sensiblement la RAM utilisée quand plusieurs racks sont présents.

Les combinaisons peuvent produire des textures intéressantes, mais aussi de la saturation ou des résultats brouillés. La version reste expérimentale. Le compteur Processeur / pic / retards, sous le logo, permet de surveiller la marge réelle.

## Sources, compilation, licences

C++20, CMake 3.22+, Visual Studio C++ x64 et Python 3. Lancer [Construire_Windows.ps1](Construire_Windows.ps1) : il récupère JUCE 8.0.6 à la révision épinglée, compile les tests, le VST3 et l’application autonome, mesure les traitements et génère le manuel. Il ne copie rien dans les dossiers système.

Projet distribué sous **AGPL-3.0-or-later**. Lire [LICENSE](LICENSE) et [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Les sources exactes, dépendances et scripts figurent dans chaque tag. Airwindows : Chris Johnson, MIT ; Surge/SST : licences dans third_party/surge ; TONE / ZCR : adaptation indépendante de RMC7, pas le moteur propriétaire Roland ZEN-Core.

Versions : 1.11.x → 1.12 → 1.13 → 1.14 → 1.15 → 1.16.0 … 1.16.8 → 1.16.9 → 1.16.10 → **1.16.11**. Le détail de chaque version est dans
[Toutes les versions](https://github.com/olivershadd-star/MODULAR/releases) et dans le [mode d’emploi](docs/MODE_EMPLOI.md).
