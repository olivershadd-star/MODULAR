# MODULAR M+ — MODULAR sur la Maschine+

**MODULAR M+** est une édition de MODULAR faite pour la **Maschine+** de Native Instruments
(mise à jour système **2.4.0** ou plus récente). Le moteur sonore est le même que dans MODULAR. Seule la façon de le
piloter change : la Maschine+ n'ouvre jamais la fenêtre d'un plugin. Elle montre ses réglages sur ses 8 potards, page
par page. MODULAR M+ n'a donc pas de fenêtre, mais **64 potards nommés, rangés en 8 pages**.

## Ce qu'il faut

- Une Maschine+ avec la mise à jour système 2.4.0 ou plus récente.
- La fonction **Custom VSTs** de la Maschine+ (plugins de la carte SD). D'après Native Instruments, elle demande une
  Maschine+ **déverrouillée** (*unlocked*). Les étapes de déverrouillage sont celles de Native Instruments.
- La carte SD de la Maschine+ et un ordinateur pour copier le plugin dessus.

## Installer

1. Télécharge `MODULAR-MaschinePlus-Linux-x64.zip` dans la page **Releases** de MODULAR, puis extrais-le.
2. Éteins la Maschine+ et mets sa carte SD dans l'ordinateur.
3. Sur la carte, ouvre le dossier `Native Instruments`, puis le dossier `VST` (crée `VST` s'il n'existe pas).
4. Copie-y le dossier `MODULAR-MPlus.vst3` tel quel. Le chemin final doit être :
   `Native Instruments/VST/MODULAR-MPlus.vst3/Contents/x86_64-linux/MODULAR-MPlus.so`
5. Remets la carte dans la Maschine+ et rallume-la.
6. Sur la Maschine+ : **Settings → SYSTEM → ADVANCED**, case **Custom VSTs** sur **ON**, puis **RESCAN**.
7. **LIST** montre le résultat : MODULAR M+ doit apparaître chez l'éditeur **ANKS Labs**. Si un problème est
   signalé, la ligne marquée donne la raison.
8. Dans un son, choisis le plugin **MODULAR M+** (instrument).

**Attention** : n'enlève jamais la carte SD pendant qu'un son utilise MODULAR M+. La Maschine+ plante quand un plugin
de la carte disparaît pendant qu'il joue.

## Le son de départ (l'ADN)

Chaque nouveau MODULAR M+ démarre sur le même son :

- source : les **oscillateurs A et B**, type **Analogique** ;
- emplacement A : **Double corps** (deux corps qui résonnent) ;
- emplacement B : **Granulaire** ;
- **6 voix**, macros vides, séquenceur arrêté.

## Les 8 pages

Les potards suivent l'ordre de la Maschine : page 1 = potards 1 à 8, page 2 = potards 9 à 16, etc.

| Page | Potard 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| **1 Source** | Source (Oscillateurs / ZCR) | Type A | Type B | Niveau A | Niveau B | Accord B | Bruit | Sub |
| **2 Osc A** | A 1 | A 2 | A 3 | A 4 | A 5 | A 6 | A 7 | A 8 |
| **3 Osc B** | B 1 | B 2 | B 3 | B 4 | B 5 | B 6 | B 7 | B 8 |
| **4 Double corps** | Résonance | Brillance | Position | Accord 1 | Réson. 2 | Accord 2 | Balance | Mix DC |
| **5 Granulaire** | Grain | Densité | Recul | Dispersion | Hauteur | Douceur | Mode | Mix Gran |
| **6 Env & Vie** | Attaque | Decay | Sustain | Relâchement | Glisse | Vie | Dérive | Transpo |
| **7 Mélange** | Octave A | Octave B | Épaisseur | Sync | FM B>A | Anneau | Couleur du bruit | Octave du sub |
| **8 Sortie** | Sortie | ZCR (preset) | Voix | DC on | Gran on | Bend | Vitesse de la vie | Vitesse de la dérive |

**Pages Osc A et Osc B** : leurs 8 potards sont les 8 premiers réglages du **type** choisi en page 1. Quand tu changes
de type, les potards pilotent les réglages du nouveau type, et l'écran de la Maschine affiche leur nom avant la valeur
(par exemple « Couleur 42 % »). Le type **Historique** n'a pas de réglages de type : ses potards affichent « - ».

**ZCR** : le potard Source passe sur **ZCR** ; le potard **ZCR (preset)** de la page 8 choisit un des 200 presets
de la banque sombre.

## Ce qu'il n'y a pas sur la Maschine+

- Pas de fenêtre ni d'écrans MODULAR (la Maschine+ ne les ouvre pas).
- Pas de WAV importé, pas de bibliothèque, pas de boucles ni de séquenceur Kinétakt : ce sont des fonctions de la
  fenêtre.
- Pas de presets dans le navigateur de la Maschine : **enregistre ton réglage comme son Maschine** (la Maschine garde
  tout l'état du plugin dans le son).
- Seuls les 8 premiers réglages de chaque type d'oscillateur sont sur les potards.

## Ce qui a été vérifié

- Compilé sous Linux x86-64 (Ubuntu 22.04, glibc 2.35), **sans instructions AVX** (le processeur Atom de la
  Maschine+ ne les a pas), bibliothèque C++ incluse dans le plugin.
- Le plugin ne demande que des bibliothèques présentes dans la Maschine+ (freetype, fontconfig et la base du système).
- Il passe **pluginval** (outil de contrôle des plugins), niveau 5, et ses propres tests (64 potards, son de départ,
  potards qui pilotent le son, changement de type, sauvegarde et rechargement, son à la note).
- Il n'a **pas encore été essayé sur une vraie Maschine+** : c'est une première version expérimentale. Si LIST
  affiche une erreur, note la raison donnée.

## Charge du processeur

La Maschine+ est bien moins puissante qu'un PC. Le Double corps et le Granulaire sont des modules gourmands. Si le son
craque, baisse le nombre de **Voix** (page 8), coupe un des deux modules (**DC on** / **Gran on**), ou baisse **Vie**.
