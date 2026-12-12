# Modular 1.11.1 — Mode d'emploi

Modular est un instrument de sound design experimental. Une source traverse
jusqu'a huit modules, dans l'ordre choisi. Quelques traitements bien associes
peuvent produire un resultat plus lisible qu'un rack entier de moteurs complexes.
La bibliotheque contient 23 types de modules, utilisables plusieurs fois.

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

Le document HTML inclus dans le ZIP contient le graphique mesure des 23 modules,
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

Les versions evoluent dans la serie 1.11.x : 1.11.1, 1.11.2, etc. Le programme
reste experimental. Le manuel et les credits accompagnent le ZIP ; les sources
correspondantes sont accessibles dans le tag de chaque version GitHub.
