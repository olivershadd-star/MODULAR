# Modular 1.9 — une ligne, un lecteur, deux pages

Le bouton SEQUENCEUR / RACK change la page affichée. La lecture audio et MIDI
continue lorsque l'autre page est affichée. La page rack conserve ses huit cadres.

## Démarrer en autonome

1. Choisir la source et les modules dans RACK.
2. Ouvrir SEQUENCEUR, choisir longueur, division, gamme et tessiture.
3. Cliquer GENERER, puis LECTURE. Ou double-cliquer des pas pour écrire à la main.
4. Revenir au rack pour sculpter le son pendant la boucle.

En VST, Suivre Ableton utilise le transport et le tempo de l'hôte. Lecture arme
la ligne. Désactiver Suivre Ableton utilise le tempo interne. Lecture éteinte
laisse passer le MIDI externe : ne pas armer les deux sources de notes si l'on
veut seulement entendre la ligne envoyée par Ableton.

## Édition de la ligne

64 pas maximum, quatre pages de 16. Clic choisit un pas ; double-clic ou le bouton
Activer/couper change son déclenchement. Maj+clic permet aussi de le basculer.
Chaque pas possède quatre hauteurs (notes 2–4 à -1 = absentes), vélocité, durée en
pas, probabilité, condition, micro-timing -23..+23 en vingt-quatrièmes de pas,
1–8 retrigs et liaison. Les noms de notes suivent Ableton : C3 = MIDI60.

Conditions : toujours, FILL, sans FILL, PRE / sans PRE, premier passage / suivants,
et cycles A:B de 1:2 à 8:8. PRE reprend la dernière décision conditionnelle de la
ligne, comme KINETAKT. Pas de condition de piste voisine dans cette version monopiste.
La liaison sur une hauteur tenue prolonge sa durée sans nouvelle attaque.
Un micro-timing négatif sur le premier pas peut anticiper le début de la boucle :
il ne joue pas avant le lancement initial, mais joue aux tours suivants.

Longueur 1–64, vitesse 2x à 1/8x, divisions 1/4 à 1/32 avec triolets, swing50–80.
Les accords utilisent le même instrument et le même budget de polyphonie.
Les notes internes passent par le canal16 ; les contrôleurs externes peuvent
utiliser le canal1 pour garder une origine distincte.

## Génération MLG

Générer propose une nouvelle ligne, Muter applique de petites variations.
Rythme aléatoire ou euclidien, impulsions/rotation, densité, gamme/tonique,
tessiture/écart, durées et vélocités min/max, accents et legato sont disponibles.
Les graines et mutations sont sauvegardées avec la création complète.
Les verrous gardent les événements rythmiques ou les hauteurs déjà édités.
La génération remplace les notes/rythmes autorisés par les verrous ; les réglages
fins des pas (micro, retrigs, conditions) sont conservés.
MLG conserve au moins un déclenchement lorsqu'il génère une ligne.

La génération est effectuée à la demande dans le thread de l'interface.
Le lecteur audio a une mémoire fixe, joue les événements à l'échantillon et
libère ses notes à l'arrêt ou à un déplacement du transport. Les changements
de page ne pilotent jamais le lecteur. Les bibliothèques de dizaines de milliers
de motifs et le traducteur de texte de MLG ne sont pas embarqués.

Les créations complètes conservent le motif et les réglages de génération.
Les recettes de chaîne ou de module conservent la ligne actuelle. Les anciens
paramètres seq_* restent inertes pour la compatibilité ; la nouvelle ligne est
arrêtée par défaut à l'ouverture d'un ancien projet. Aucun moteur RMC7 n'est
ajouté dans cette livraison consacrée à la conception du séquenceur validée.
