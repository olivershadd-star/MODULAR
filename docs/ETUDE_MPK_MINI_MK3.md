# Modular — étude d’intégration Akai MPK Mini MK3

Statut : étude et proposition d’implantation. Aucune commande MIDI décrite ici n’est encore ajoutée au VST. Modèle confirmé par l’utilisateur : MPK Mini MK3. Base examinée : Modular 1.5.1, JUCE 8.0.6.

## Conclusion

Le besoin est réalisable : sélectionner une instance du rack depuis les pads, puis utiliser les huit encodeurs pour les huit cellules visibles de cette instance. La réaffectation doit vivre dans Modular, indépendamment de la fenêtre de son éditeur. Elle ne nécessite pas de changer de programme matériel pour chaque module, ni de dupliquer les traitements audio.

Le profil recommandé sépare le jeu et le contrôle : pads en mode notes pour Ableton/le générateur MIDI, pads en mode CC pour le rack ; clavier et pédale continuent de jouer. Le séquenceur interne de Modular reste retiré.

## Matériel et messages établis

Le guide Akai indique huit encodeurs 360° émettant des CC, huit pads avec deux banques, des modes pads Notes/CC/Program Change, ainsi que huit programmes de configuration. Bank A/B concerne les pads ; Prog Select choisit une configuration matérielle. Ces fonctions ne constituent pas un message universel « sélectionner le module du VST ». Le MK3 possède arpégiateur et Note Repeat, pas le séquenceur seize pas recherché ici. Les seize assignations de pads peuvent piloter un séquenceur logiciel, à condition que celui-ci les interprète ainsi. [Guide officiel MK3](https://cdn.inmusicbrands.com/akai/mpk3mini/MPK-mini-Quickstart-Guide-v1_3.pdf).

Le mode relatif des encodeurs est attesté par une étude originale de leur configuration, avec observations du logiciel Akai et captures du protocole. Il convient très bien aux changements de cible. Le sens et le codage exact des incréments seront vérifiés sur les messages reçus, plutôt que devinés à partir du seul mot « 360° ». [Mesures originales et éditeur MK3](https://joonas.fi/2021/02/reverse-engineering-midi-devices-akai-mpk-mini-mk3/).

Un seul programme matériel « Modular » peut porter notre configuration. Les numéros ci-dessous sont une proposition à programmer ou à apprendre ; ce ne sont pas les valeurs d’usine supposées du contrôleur.

## Implantation proposée

### Huit encodeurs

| Contrôle | CC proposé | Destination |
|---|---:|---|
| K1 | 16 | Cellule 1 du module ciblé |
| K2 | 17 | Cellule 2 |
| K3 | 18 | Cellule 3 |
| K4 | 19 | Cellule 4 |
| K5 | 20 | Cellule 5 |
| K6 | 21 | Cellule 6 |
| K7 | 22 | Mix |
| K8 | 23 | Sortie dB |

Le routage suit les inscriptions K1–K8 du matériel, pas une interprétation de leur emplacement à l’écran. Les cellules vides du freeze ou de la saturation sont inactives ; elles ne pilotent aucun paramètre caché. Les CC de volume, sustain, banque et commandes globales MIDI sont évités dans ce profil.

### Sélection des modules

En mode CC, banque A : pads 1–6 sélectionnent les positions 1–6 du rack. Les pads 7/8 peuvent devenir précédent/suivant après vérification du comportement appui/relâchement. CC proposés : 102–109. Le changement de cible ne déclenche pas de note et ne modifie pas les valeurs du nouveau module.

La banque B peut conserver des CC distincts 110–117 pour une extension, par exemple ON/OFF des six modules et des modificateurs de précision. Ce n’est pas nécessaire à la première version ; éviter des commandes supplémentaires non validées.

En mode notes, les deux banques conservent leurs seize assignations pour jouer ou commander le générateur/séquenceur dans Ableton. Ce ne sont pas seize boutons physiques simultanés. Ne pas réintroduire automatiquement un séquenceur dans Modular.

Les appuis de contrôle doivent être distingués des relâchements, pressions et répétitions. Une nouvelle sélection du même module ne doit pas réarmer sans cesse les encodeurs ou déclencher un second basculement.

### Identité du module et déplacement

Un pad désigne une position visible au moment de l’appui. Modular résout cette position dans `rack_order` et mémorise ensuite l’identité stable de l’instance (`m1` à `m6`). Si cette instance est déplacée, le contrôle la suit. Un nouvel appui sur Pad 3 sélectionne alors l’instance située en troisième position. Un remplacement du type de traitement adapte les commandes et réinitialise seulement la reprise des contrôleurs.

Le cadre ciblé reçoit un repère visible et un statut du type « MPK → C / Granulaire ». Pas de changement de taille des cadres ou des potards.

## Paramètres suivis par les encodeurs

K7 = Mix et K8 = Sortie pour tous les modules. Les six premières cibles sont celles du rack actuel :

| Traitement | K1 à K6 |
|---|---|
| Double corps | Résonance, brillance, position, accord, niveau du corps, balance |
| Filtre | Fréquence, Q, vitesse/durée LFO, profondeur, morphologie, suivi d’entrée |
| EQ | Quatre gains, déplacement global, largeur |
| Saturation | Drive, biais, asymétrie, coupe-bas, tonalité, libre |
| Granulaire | Taille, densité, recul, dispersion, hauteur, douceur |
| Delay | Temps, feedback, couleur, coupe-bas, saturation, écart stéréo |
| Chorus | Vitesse, profondeur, délai moyen, largeur, répartition, feedback |
| Shifter | Décalage, accord fin, vitesse de mouvement, profondeur, couleur, feedback |
| Freeze | Fondu de capture, fondu de relâchement, coupe-bas, coupe-haut, libre, libre |
| Semi-modulaire | VCF, résonance, drive, attaque, relâchement, patch 1 |
| Ring mod | Porteuse, accord fin, forme, Ring/AM, vitesse de mouvement, profondeur |
| Bitcrusher | Bits, réduction, instabilité, dither, entrée dB, couleur |
| Phaser | Centre, vitesse, profondeur, feedback, étalement, stéréo |
| Peigne | Accord, accord fin, feedback, amortissement, vitesse de mouvement, profondeur |

Pour le double corps, le choix Corps 1/Corps 2/Liés doit être partagé entre l’interface et le processeur : il est actuellement en partie local à l’éditeur. Les variantes Filtre/EQ et LFO libre/synchronisé doivent également être prises en compte. Il faut extraire une table de commandes commune au GUI et au MIDI, pas coder deux listes qui finiront par diverger.

## Finesse et absence de saut

Mode recommandé : relatif, une fois le format vérifié par capture. Chaque mouvement ajoute ou retire une petite quantité à la valeur actuelle du paramètre ciblé. Changer de module ne réinitialise aucun paramètre. Prévoir une sensibilité réglable et une précision adaptée aux paramètres discrets. Conserver les fractions d’incrément entre événements pour qu’un petit mouvement ne disparaisse pas à chaque arrondi.

Alternative : absolu avec reprise douce (« pickup »). Après changement de cible, le contrôle agit lorsque sa valeur rejoint ou traverse celle du logiciel. Ne pas déduire le mode relatif automatiquement d’un paquet contenant 1 ou 127 : ces valeurs peuvent aussi être absolues.

Les courbes doivent être celles des potards de Modular. Le granulaire et le peigne ont notamment des courses internes différentes de la normalisation historique exposée à l’hôte. Envoyer simplement CC/127 à l’ancien paramètre recréerait les zones peu utilisables déjà signalées. Utiliser une conversion commune position du potard ↔ valeur réelle, puis écrire le véritable paramètre.

## Ableton et VST3

Pour le contrôle direct du plugin, activer l’entrée Track du MPK et faire parvenir ses CC à la piste de Modular. Remote sert aux affectations de Live : ne pas conserver des affectations concurrentes de ces mêmes commandes sur des macros. Vérifier aussi les scripts de surface de contrôle. Live distingue le routage vers les pistes de son système de télécommande. [Réglages MIDI officiels](https://help.ableton.com/hc/en-us/articles/209774205-Live-s-MIDI-Settings), [manuel télécommande](https://www.ableton.com/en/manual/midi-and-key-remote-control/).

Ne pas fonder la séparation clavier/pads uniquement sur les canaux : le routage interne ordinaire de Live utilise le canal 1. Les numéros CC distincts rendent le profil plus robuste. [Documentation Ableton sur les CC](https://help.ableton.com/hc/en-us/articles/360010389480-Using-MIDI-CC-in-Live).

VST3 transporte les CC via son mécanisme de correspondance avec des paramètres. Le wrapper JUCE 8.0.6 utilisé par Modular active leur émulation lorsqu’une entrée MIDI est demandée, fournit `IMidiMapping` et reconstruit les points reçus dans le tampon MIDI. La configuration actuelle de Modular demande bien cette entrée. Cela fournit le chemin de base, à tester dans Live : un essai du processeur seul ne prouve pas le passage du CC dans le VST3. [Interface Steinberg](https://steinbergmedia.github.io/vst3_doc/vstinterfaces/classSteinberg_1_1Vst_1_1IMidiMapping.html), [source JUCE épinglée](https://github.com/juce-framework/JUCE/blob/51a8a6d7aeae7326956d747737ccf1575e61e209/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp).

Tester le générateur MIDI utilisé avant Modular : il peut filtrer ou transformer des messages. Si nécessaire, prévoir une route de contrôle qui laisse arriver les CC au plugin ; ne pas supposer que tous les générateurs les transmettent.

### Automation et enregistrement

L’édition doit viser les paramètres réels, avec leurs IDs/indices stables. Enregistrer uniquement huit macros génériques réaffectables rendrait la lecture dépendante du module ciblé au moment de la relecture.

Valider dans Live les gestes d’automation et la coexistence avec les enveloppes CC des clips. L’entrée Track peut enregistrer des CC dans un clip : il faut éviter que des CC bruts et l’automation des paramètres rejouent deux fois le même geste. Un enregistrement brut nécessite aussi un état initial de sélection déterministe. L’enregistrement d’automation doit être testé, pas promis sur la seule base de la réception MIDI.

Un script de surface Live spécifique est une option ultérieure pour une intégration plus poussée. Il ne remplace pas la logique commune du profil et n’est pas un prérequis pour son premier essai.

## Intégration au programme actuel

`PluginProcessor::handle` traite les notes, pitch bend et quelques CC standards. Il ne contient actuellement ni sélection d’un module par pads ni affectation dynamique de huit CC. Les listes des commandes visibles se trouvent dans `RackSlot::rebuild`.

Travail nécessaire :

1. Centraliser les huit commandes et leurs variantes, y compris les courbes et le choix du corps résonant.
2. Ajouter un profil MPK MK3 activable, avec sélection d’instance et apprentissage des CC en cas de configuration différente.
3. Résoudre les cibles sans dépendre d’un éditeur ouvert. Le plugin ne connaît pas automatiquement le nom du périphérique source d’un message transmis par l’hôte.
4. Traiter les valeurs dans des structures bornées et sans allocation audio ; accumuler les incréments relatifs, respecter l’ordre sélection/mouvement dans un même bloc.
5. Séparer le travail temps réel des notifications GUI/hôte. Mesurer la latence, limiter les notifications et éviter un recalcul de toutes les voix à chaque CC.
6. Conserver les IDs existants et isoler les préférences du contrôleur des recettes sonores. Un changement de preset ne doit pas reprogrammer le MPK ni écraser son profil par surprise.
7. Ajouter le repère de cible dans l’espace disponible de l’interface.

Le travail est déclenché par des événements MIDI, pas par chaque échantillon audio. Aucun nouveau traitement sonore ou voix supplémentaire n’est requis ; le coût exact doit néanmoins être mesuré avec un flot dense de CC et huit voix sur six modules.

## Ce qu’il ne faut pas promettre sans validation

- Aucun changement de module uniquement parce que l’utilisateur presse Bank A/B ou Prog Select : leurs messages de sortie ne sont pas présumés.
- Aucun retour automatique du nom du paramètre, de la valeur réelle ou du module sur l’OLED ; aucune LED de pad censée refléter l’état du logiciel. Le guide décrit surtout l’affichage local. Un retour dynamique nécessiterait une voie MIDI/protocole supplémentaire à étudier.
- Aucun accès USB exclusif depuis le VST alors qu’Ableton utilise déjà le contrôleur.
- Aucun séquenceur seize pas autonome ajouté au MK3 ou à Modular par simple changement de mapping.

## Validation avant livraison

Capturer d’abord les huit encodeurs et les seize assignations de pads : CC, valeurs, sens, relâchement et répétition. Valider le profil configuré plutôt que des numéros d’usine supposés. Le guide Akai décrit la programmation/sauvegarde du matériel et rappelle de fermer les applications concurrentes pendant l’édition. [Procédure officielle Akai](https://support.akaipro.com/en/support/solutions/articles/69000859755-mpk-mini-series-how-to-program-mpk-mini-pads-in-a-daw).

Puis tester :

- Tous les types et variantes ; modules vides et cellules libres ; sélection au contrôleur et à la souris.
- Réaffectation sans saut, changements de type et déplacement du module ciblé.
- Clavier, sustain et pitch bend pendant l’édition ; pads de contrôle sans notes parasites.
- Fenêtre fermée, deux instances de Modular, rechargement du projet et du preset.
- VST3 dans Live avec le générateur, conflits de macros, réouverture de la piste et automation.
- Messages identiques répétés d’un encodeur relatif ; ordre d’événements dans un même bloc ; aucun incrément perdu.
- Six modules et huit voix avec un flot dense de CC : temps moyen, pointes, zéro allocation dans le chemin audio, file bornée et comportement déterministe en surcharge.

Première livraison recommandée : profil huit encodeurs + six sélections directes, relatif vérifié et absolu/pickup, repère visuel et apprentissage des CC. Les commandes supplémentaires de banque B, les retours OLED/LED et un éventuel séquenceur restent des étapes distinctes.
