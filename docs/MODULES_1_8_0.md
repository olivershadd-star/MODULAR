# Modular 1.8.1 — Granulaire V2 et cohérence des chemins audio

Cette révision applique la première partie de [l'audit des 19 modules](AUDIT_MODULAR_2026_12_03.md). La bibliothèque conserve **19 types de modules et huit emplacements libres**. Elle ne modifie pas encore tous les effets : les priorités sont le granulaire, la FM en traitement, la stéréo et les raccords du Freeze/décalage de fréquence.

## Granulaire V2

Le menu du module propose **Classique, Live, Nuage et Sync**. Les nouveaux instruments démarrent en Live ; les anciens états et presets retrouvent Classique.

- **Live** : grains à intervalles réguliers, sans boucler artificiellement un minuscule fragment au démarrage d'une note.
- **Nuage** : variation des intervalles de déclenchement, en plus de la dispersion des positions.
- **Sync** : densité quantifiée en divisions du tempo et départs alignés à la position musicale de l'hôte. Un déplacement du transport recale les départs. Le contenu reste celui de l'historique de chaque voix.
- **Largeur** : répartition stéréo des grains, audible aussi avec une source mono. Les canaux d'une source stéréo gardent leur indépendance.
- **Gel** : arrête l'écriture de l'historique et relit la matière capturée. **Reverse** inverse la lecture des grains.
- Dans **…** : fenêtre Hann, triangle ou plateau, douceur et vitesse de parcours de −2 à +2. Parcours 1 suit l'arrivée du son, 0 immobilise le curseur de source, les valeurs négatives parcourent l'historique en arrière. Le gel conserve la mémoire indépendamment de ce parcours.

Les huit potards principaux restent de même taille : taille, densité, recul, dispersion, hauteur, largeur, mix, sortie. En Classique, douceur remplace largeur. Les courbes fines de taille, densité, recul et dispersion sont conservées dans l'interface sans changer les valeurs normalisées des anciennes automations de l'hôte.

Le lecteur dispose de **16 grains stéréo maximum par module et par voix**, avec mémoire de 2,1 secondes. Les lectures sont bornées par l'historique réellement disponible : au début d'une note, un grain peut être raccourci ou son recul réduit. Il ne lit pas le futur et ne remplit pas sa durée en répétant quelques échantillons. Le gel avant toute capture reste silencieux ; il faut d'abord laisser entrer de la matière. Une fois la note relâchée, le gel cesse de créer de nouveaux grains ; les grains restants se terminent.

Les commandes continues sont lissées et les changements gel/mode sont raccordés. Reverse et les fenêtres s'appliquent aux nouveaux grains. L'interpolation reste linéaire : ce lecteur n'élimine pas tout aliasing aux transpositions extrêmes. La granularisation change volontairement le temps du signal ; aucun retard fixe n'est déclaré pour ce module.

## FM selon sa position

Sans source en amont, la FM reste un générateur avec rapport et feedback. Avec une source en amont, la voie V2 traite cette entrée : ses six commandes de sculpture deviennent **intensité, gain d'entrée, coupe-haut, accord, déclin et maintien**, suivies de mix et sortie. Le rapport et le feedback du générateur restent disponibles pour le mode source ; ils ne sont plus présentés comme des commandes utiles de la modulation externe.

Cette voie externe évite de calculer le modulateur interne inutilisé. Elle conserve le suréchantillonnage et le filtre existants. Le filtre, l'enveloppe et le chemin sec ne forment pas un retard fixe unique : cette révision n'ajoute pas une compensation arbitraire à la FM. Dans **…**, « Moteur V2 / classique » permet de revenir à l'ancien chemin.

## WAV stéréo

**Stereo WAV**, près du sélecteur de source, conserve les canaux gauche et droit des fichiers importés lorsqu'ils alimentent le rack. La FM et les ondes internes fonctionnent comme auparavant. Les fichiers mono restent mono jusqu'à un effet qui crée de la stéréo.

Le downmix mono historique reste disponible et s'active automatiquement pour les anciens états complets qui n'enregistraient pas cette option. Le moteur historique hors rack reste mono. Les créations complètes embarquent toujours le fichier d'origine ; les recettes de chaîne ou de module conservent la source et son choix de stéréo.

## Freeze spectral, décalage de fréquence et bypass

La voie V2 du Freeze restitue aussi le début d'un son lancé à froid, que l'ancienne fenêtre pouvait perdre. Le chemin sec, le mix et OFF conservent un retard cohérent : **1024 échantillons pour Freeze, 63 pour le décalage de fréquence**. L'hôte reçoit la somme des retards fixes des modules connectés, même OFF. À 48 kHz, cela représente environ 21,3 ms et 1,31 ms par module. Les traitements de Surge conservent leur compensation existante.

OFF suspend le traitement après le fondu ; seul le petit tampon nécessaire au bypass retardé continue. Au retour ON, le traitement se remplit avant son fondu. Un changement de type ou de compatibilité peut modifier le retard total et demande une mise à jour par l'hôte. Les anciens états gardent leur comportement Classique et leur ancien retard déclaré, pour préserver leur rendu.

## Correctif 1.8.1 : queues en reverse

La durée de vie de la voix tient compte du recul supplémentaire produit par la lecture inversée. Les grains longs ne sont plus coupés avant leur fin au relâchement de la note. Le son calculé par le lecteur reste identique ; la voix continue simplement le temps nécessaire. Des queues inversées longues peuvent donc conserver une voix plus longtemps, dans la limite de polyphonie choisie. Le gel garde sa durée propre.

## Compatibilité et coût

Le schéma de sauvegarde passe à **8**. Tous les anciens identifiants, indices et plages de paramètres sont conservés ; les nouvelles commandes sont ajoutées à la fin. Les recettes anciennes sont complétées avec Granulaire Classique et DSP classique, sans hériter des réglages V2 du module de destination. Les 40 320 ordres, identités des huit modules et chemins de source restent inchangés.

Les tables de fenêtres sont partagées. Les grains utilisent un pool fixe, les historiques sont réservés dans prepare, et le rendu audio ne demande pas d'allocation. Réserver les nouveaux historiques pour 16 voix × huit emplacements ajoute environ **98,45 Mio à 48 kHz**. Les fichiers stéréo décodés gardent aussi le downmix pour la compatibilité. Un emplacement inactif ne calcule pas son effet, mais ses mémoires préparées existent.

Voir le [banc comparatif Classic/V2](PERFORMANCES_GRANULAIRE_V2.md). Une mesure dans l'environnement de développement n'est pas un pourcentage CPU d'Ableton ni une garantie pour un ancien i5. Les 16 grains bornent le calcul du granulaire ; ils ne bornent pas le coût total des huit modules et de la polyphonie. Aucun gain automatique, suppression de voix supplémentaire ou limitation cachée de résonance n'est ajouté.

Le séquenceur interne, la page clavier et la prise en charge spécialisée MPK Mini ne sont pas ajoutés dans cette révision. Le MIDI externe/Ableton reste la source de notes.
