# Une ligne de 16 pas pour sculpter le son — Modular 1.11

Extraire le ZIP puis lancer Standalone/Modular.exe. Aucun installateur, clavier
MIDI ou séquenceur externe nécessaire. Les paramètres audio/pilote restent
accessibles dans les réglages audio de l’application autonome.

Importer un WAV, choisir ses modules, puis cliquer PLAY. Une seule frappe est
activée au départ : le pas 1, rejoué tous les 16 pas. Tous les pas démarrent à
0 demi-ton et vélocité 127. La résolution est fixe : doubles croches (1/16).

- Cliquer sur un pas sélectionne ce pas et conserve son activation.
- Cliquer son petit carré, ou ON, active/coupe le pas sélectionné.
- VALUE règle la hauteur du pas entre -12 et +12 demi-tons. Un cran de molette
  correspond à un demi-ton, sur VALUE ou directement sur le pas.
- VELO règle sa vélocité de 1 à 127. 127 conserve le niveau complet du fichier.
- Hauteur d’origine remet le pas sélectionné à 0 demi-ton.
- TEMPO règle la vitesse. STOP libère les notes de cette ligne ; les notes MIDI
  externes ne sont pas coupées. Les relâchements et queues d’effets peuvent finir.

Pour un WAV non bouclé, la note dure le temps de lecture du fichier, même si ce
temps dépasse un pas. Plusieurs frappes peuvent donc se superposer, dans le budget
de polyphonie global. Sur les sources continues/bouclées, la durée de note est
un pas. Le séquenceur interne démarre uniquement avec PLAY, y compris dans le VST.

## Écouter le WAV sans transformation

Couper tous les modules ; SOURCE sur WAV, stéréo activée pour un fichier stéréo,
entrée/sortie à 0 dB, attaque à zéro, boucle désactivée. Garder un seul pas à
0 demi-ton et vélocité 127. À la fréquence audio du fichier, sa lecture conserve
les échantillons des deux canaux, y compris les crêtes proches du plein volume.
Les traitements à latence fixe gardent leur retard de compensation lorsqu’ils
sont coupés, sans ajouter leur effet. Le test de lecture sèche utilise aussi une
frappe plus longue qu’un pas pour vérifier que le fichier n’est pas coupé trop tôt.

À 0 demi-ton, le numéro de note envoyé suit la RACINE du WAV : aucune détection
ou correction automatique de hauteur n’est appliquée. En changeant la hauteur,
on transpose le même fichier, ce qui modifie aussi sa durée et son timbre.
Aucun multisample, étirement temporel ou rééchantillonnage par octave n’est ajouté.
Une autre fréquence de sortie nécessite la conversion de fréquence habituelle.
Des frappes superposées ou un gain augmenté peuvent saturer le mélange : réduire
le niveau de sortie dans ce cas.

La page séparée, MLG, les accords, probabilités, micro-timing, retrigs et conditions
ont été retirés. Les anciens états de séquenceur ne sont pas rejoués : ils ouvrent
la nouvelle ligne arrêtée. WAV, moteurs, modules et mappings existants restent
conservés. Les anciens identifiants de paramètres non utilisés restent réservés
pour ne pas décaler les mappings Ableton ; ils ne font aucun calcul de séquence.
