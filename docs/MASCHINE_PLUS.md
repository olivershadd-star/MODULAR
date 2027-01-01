# MODULAR sur la Maschine+

Le ZIP contient deux choses, pour la **Maschine+** en système **2.4.0** ou plus récent :

- **Les briques** (dossier `MODULAR-Briques`) : cinq modules de MODULAR, chacun en **effet séparé**. Tu les poses
  derrière n'importe quel son de la Maschine, dans l'ordre que tu veux.
- **MODULAR M+** (`MODULAR-MPlus.vst3`) : un instrument complet, avec un rack fixe (Double corps puis Granulaire).

La Maschine+ n'ouvre jamais la fenêtre d'un plugin : elle montre ses réglages sur ses 8 potards, page par page.

## Installer

1. Télécharge `MODULAR-MaschinePlus-Linux-x64.zip` dans la page **Releases** de MODULAR, puis extrais-le.
2. Éteins la Maschine+ et mets sa carte SD dans l'ordinateur.
3. Sur la carte, ouvre `Native Instruments`, puis `VST` (crée `VST` s'il n'existe pas).
4. Copie dedans le dossier **`MODULAR-Briques`** tel quel. Pour l'instrument, copie aussi **`MODULAR-MPlus.vst3`**.
   Ne copie pas le grand dossier extrait du ZIP : la Maschine ne chercherait pas aussi loin.
5. Remets la carte et rallume la Maschine+.
6. **SETTINGS → SYSTEM → ADVANCED** (bouton 2). La première fois, appuie sur **UNLOCK** : c'est définitif.
7. Choisis **Custom VSTs** avec l'encodeur 4D, mets-le sur **ON** (bouton 5), puis **RESCAN** (bouton 6).
8. **LIST** (bouton 7) montre ce qui a été trouvé. On ne charge rien depuis cette page.

**Attention** : n'enlève jamais la carte SD pendant qu'un son utilise un de ces plugins. La Maschine+ planterait.

## Les trouver : SHIFT + BROWSER

Le bouton BROWSER seul ne montre pas les plugins. Il faut **SHIFT + BROWSER**.

- **Une brique** : charge d'abord ton son (Massive, un sample, un kick…). Appuie sur **PLUG-IN**, puis va vers la
  droite avec l'encodeur 4D jusqu'à l'emplacement vide (**EMPTY**). **SHIFT + BROWSER**, vendeur **ANKS Labs**, choisis
  la brique, charge avec le **bouton 8** (LOAD).
- **MODULAR M+** : dans un son vide, **SHIFT + BROWSER**, type **Instrument**, vendeur **ANKS Labs**.
- **Déplacer une brique** : choisis-la, puis **SHIFT + bouton 5** ou **6**. Elle garde ses réglages.
- **La couper** : **SHIFT + bouton 7**. **L'enlever** : **SHIFT + bouton 8**.

Le bouton INSERT de la Maschine passe par les presets : les briques n'y sont pas.

**Dans LIST mais pas dans le menu ?** Fais **RESCAN** encore une fois. Si ça ne suffit pas, éteins et rallume la
Maschine+. C'est ce que conseille Native Instruments.

## Les briques

| Brique | Page 1 | Pages suivantes |
|---|---|---|
| **Double corps** | Note, Reson. 1, Reson. 2, Accord 2, Brill. 1, Balance, Mélange, Sortie | Accord 1, Brill. 2, positions, niveaux, Impair, Corps 1 et 2 |
| **Granulaire** | Grain, Densité, Recul, Dispersion, Hauteur, Geler, Mélange, Sortie | Mode, Parcours, Largeur, Douceur, Fenêtre, Envers |
| **Filtre** | Mode, Fréquence, Résonance, LFO dose, LFO vitesse, Suivi, Mélange, Sortie | Morph, LFO, puis l'EQ 4 bandes (actif quand Mode = EQ 4 bandes) |
| **Saturation** | Type, Drive, Couleur, Coupe-bas, Biais, Asymétrie, Mélange, Sortie | |
| **Bitcrusher** | Bits, Réduction, Entrée, Couleur, Instable, Dither, Mélange, Sortie | |

- **Mélange** et **Sortie** sont toujours les deux derniers potards de la page 1.
- **Double corps** : un effet ne sait pas quelle note tu joues. Le potard **Note** accorde les corps à la main.
- Dans MODULAR, le rack travaille note par note. Ici, la brique traite le son entier : sur un accord, le résultat
  n'est pas le même.
- Une brique dort après 3 secondes de silence et ne coûte presque plus rien.
- Les plus lourdes à l'usage devraient être le Double corps et le Granulaire.

---

# MODULAR M+, l'instrument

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

- Compilé sous Linux x86-64 (glibc 2.35 au plus), **sans instructions AVX** (le processeur de la Maschine+ ne les a pas).
- Les plugins ne demandent que des bibliothèques présentes dans la Maschine+.
- Ils passent **pluginval** (outil de contrôle des plugins) et leurs propres tests : potards, sauvegarde et
  rechargement, son, niveau de départ, réglages poussés à fond.
- **MODULAR M+** : trouvé et affiché dans le menu d'une vraie Maschine+ le 1er janvier 2027.
- **Les briques** n'ont **pas encore été essayées sur une vraie Maschine+**.

## Charge du processeur

La Maschine+ est bien moins puissante qu'un PC. Le Double corps et le Granulaire sont des modules gourmands. Si le son
craque, baisse le nombre de **Voix** (page 8), coupe un des deux modules (**DC on** / **Gran on**), ou baisse **Vie**.
