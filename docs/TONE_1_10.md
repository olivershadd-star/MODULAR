# TONE — source d’essai Modular 1.10

Choisir Source → TONE / RMC7 (essai), puis le preset à droite du menu.
La note MIDI déclenche le preset, puis le son passe dans les huit modules
selon leur ordre. Le séquenceur interne ou Ableton pilote cette même source.

Six recettes de synthèse de RMC7 : SUB BASS (2 partials), SQUARE LEAD (1),
WARM PAD (2), PLUCK (2), BELL (3, structure ring), DARK DRONE (3).
Ce sont des oscillateurs et des filtres, pas des fichiers WAV. Leurs enveloppes
internes sont conservées ; les commandes Attaque, Relâchement et Racine du WAV
ne sont pas utilisées. Entrée et Sortie restent actives. Les huit slots restent
libres et les modules générateurs FM/WT reçoivent bien cette source comme entrée.

Le moteur est celui du projet ouvert RMC7 de l’auteur, pas Roland ZEN-Core.
Essai sec : aucun effet MFX de piste, aucune piste/drum machine RMC7, aucun
unison ni portamento. Les recettes sont donc adaptées, pas une reproduction
des presets RMC7 avec leurs effets de piste.

## Budget

Une voix TONE native par voix de Modular : pas de pool polyphonique imbriqué.
La limite globale reste 1 à 16, avec 8 par défaut pour les nouvelles instances.
Choisir WAV ou une autre source arrête le rendu TONE. Les structures et petits
buffers restent préparés en mémoire (environ 2 Mio pour les lignes/comb des
16 voix) ; aucun moteur ne tourne en parallèle en mode WAV.

Le coût dépend des partials et des filtres : les nappes peuvent être plus chères
qu’un sample. Aucun engagement de huit modules lourds sur un ancien i5.
Comparer à polyphonie, notes, fréquence et tampon identiques ; commencer par
quatre voix et peu de modules, puis augmenter. Un preset TONE reste optionnel.

Diagnostics/performance-tone.csv contient une mesure du rendu de source seul,
à 48 kHz, blocs de 128, une et huit voix, après échauffement. Ce n’est ni le
pourcentage CPU du Gestionnaire des tâches, ni une mesure du rack complet.
Les nombres du runner GitHub ne prédisent pas ceux du PC de test.
Pour mesurer sur son PC : `bench_tone.exe --bench > tone-local.csv`.

Les anciens projets restaurent TONE sur OFF. Les nouveaux projets sauvegardent
le choix du moteur et du preset. Les recettes de module/chaîne ne changent pas
la source. Charger une excitation ou importer un WAV revient au WAV.
