# MODULAR sur la Maschine+

Trois VST pour la **Maschine+** de Native Instruments, système **2.4.0** ou plus récent :

| VST | Ce que c'est | Où il se place |
|---|---|---|
| **MODULAR OSC** | les oscillateurs A et B de MODULAR, 14 types, 16 réglages chacun | instrument, premier emplacement d'un son |
| **MODULAR ZCR** | le moteur complet de la RMC7 : 328 sons, 4 couches, 29 effets | instrument, premier emplacement d'un son |
| **MODULAR BRIQUE** | les 23 briques de MODULAR, au choix, dans un seul effet | derrière n'importe quel son, autant de fois que tu veux |

Exemple : **MODULAR OSC**, puis **BRIQUE** sur Filtre, puis **BRIQUE** sur Granulaire, puis **BRIQUE** sur Bande. Ou
Massive à la place d'OSC. Ou un de tes WAV dans le Sampler de la Maschine.

## Installer

1. Télécharge `MODULAR-MaschinePlus-Linux-x64.zip` dans la page **Releases** de MODULAR, puis extrais-le.
2. Éteins la Maschine+ et mets sa carte SD dans l'ordinateur.
3. Sur la carte, ouvre `Native Instruments`, puis `VST` (crée `VST` s'il n'existe pas).
4. Si tu les avais, enlève les anciens : le dossier `MODULAR-Briques` et `MODULAR-MPlus.vst3`. Un projet Maschine qui
   utilisait MODULAR M+ ne le retrouvera plus : garde-le si c'est ton cas.
5. Copie dans `VST` le dossier **`MODULAR`** tel quel. Ne copie pas le grand dossier extrait du ZIP : la Maschine ne
   chercherait pas aussi loin.
6. Remets la carte et rallume la Maschine+.
7. **SETTINGS → SYSTEM → ADVANCED** (bouton 2). La première fois, appuie sur **UNLOCK** : c'est définitif.
8. Choisis **Custom VSTs** avec l'encodeur 4D, mets-le sur **ON** (bouton 5), puis **RESCAN** (bouton 6).
9. **LIST** (bouton 7) montre ce qui a été trouvé. On ne charge rien depuis cette page.

**Attention** : n'enlève jamais la carte SD pendant qu'un son utilise un de ces plugins. La Maschine+ planterait.

**Dans LIST mais pas dans le menu ?** Fais **RESCAN** encore une fois. Si ça ne suffit pas, éteins et rallume la
Maschine+. C'est ce que conseille Native Instruments.

## Les charger : SHIFT + BROWSER

Le bouton BROWSER seul ne montre pas les plugins.

- **OSC ou ZCR** : dans un son vide, **SHIFT + BROWSER**, type **Instrument**, vendeur **ANKS Labs**.
- **BRIQUE** : sur le son, appuie sur **PLUG-IN**, puis va à droite avec l'encodeur 4D jusqu'à l'emplacement vide
  (**EMPTY**). **SHIFT + BROWSER**, vendeur **ANKS Labs**, **MODULAR BRIQUE**, **bouton 8** (LOAD).
- **Déplacer** : choisis la brique, puis **SHIFT + bouton 5** ou **6**. Elle garde ses réglages.
- **Couper** : **SHIFT + bouton 7**. **Enlever** : **SHIFT + bouton 8**.

Le bouton INSERT de la Maschine passe par les presets : MODULAR BRIQUE n'y est pas.

## Des potards qui changent de rôle

La Maschine retient le nom des potards une fois pour toutes. Quand un potard peut changer de rôle, il garde donc un nom
neutre (« Reglage 1 », « A 1 », « FX 1 », « Source 1 »), et son vrai nom s'affiche devant la valeur : « Grain 80ms ».
Un tiret veut dire que ce potard ne sert pas dans ce cas.

## MODULAR BRIQUE

**Page 1** : Brique, cinq réglages, Mélange, Sortie. **Pages suivantes** : le reste des réglages de la brique. Chaque
brique garde ses réglages quand tu en essaies une autre.

| Famille | Briques, dans l'ordre du potard |
|---|---|
| Filtres | Filtre (et EQ 4 bandes), Semi-modulaire, Porte LPG |
| Saturations | Saturation, Saturation à mémoire, Waveshaper, Bitcrusher, Texture, Bande |
| Grains et temps | Granulaire, Gel spectral, Délai |
| Résonances | Double corps, Peigne, Combulator |
| Mouvement | Chorus, Phaser, Rotary |
| Métal et hauteur | Ring mod, Décalage de fréquence, Treemonster, FM, Table d'onde |

- **Double corps, FM et Table d'onde** : un effet ne sait pas quelle note tu joues. Le potard **Note** les accorde.
- **Semi-modulaire et Porte LPG** attendent une frappe. Ici, elles suivent les attaques du son qui arrive.
- **Gel spectral** ne fait rien tant que **Geler** est sur Non.
- Dans MODULAR, le rack travaille note par note. Ici, la brique traite le son entier : sur un accord, le résultat
  n'est pas le même.
- Une brique dort après 3 secondes de silence et ne coûte presque plus rien.

## MODULAR OSC

| Page | Potards |
|---|---|
| **1 Sources** | Type A, Type B, Niveau A, Niveau B, Accord A, Accord B, Bruit, Sub |
| **2 et 3** | les 16 réglages de l'oscillateur A, selon son type |
| **4 et 5** | les 16 réglages de l'oscillateur B, selon son type |
| **6 Mélange** | Octave A, Octave B, Épaisseur, Sync, FM B>A, Anneau, Couleur du bruit, Octave du sub |
| **7 Enveloppe** | Attaque, Déclin, Maintien, Relâche, Glisse, Transpo, Molette, Forme du sub |
| **8 Vie et sortie** | **Vie** (un seul potard, voir plus bas), Accord fin A, Départ A, Départ B, Enveloppe vers hauteur, Accord fin B, Voix, Sortie |

Au départ, l'oscillateur B, le bruit et le sub sont coupés : monte leur niveau en page 1.

**Vie (1.18.0, page 8, premier potard).** Il rend le circuit des oscillateurs imparfait : défauts propres à chaque voix,
chaleur lente, alimentation qui fléchit, mélange et ampli qui résistent, souffle très bas. À 0, le moteur est propre.
Un nouveau son part à 35 %. Un son de la 1.17 dont la Vie était sur Oui reprend à 35 %. Les quatre potards à sa droite
ne règlent plus l'ancienne vie : ils servent maintenant à l'accord fin, au départ des oscillateurs et à l'enveloppe de
hauteur. Les BRIQUES placées derrière ne sont jamais déplacées par la Vie.

## MODULAR ZCR

| Page | Potards |
|---|---|
| **1 Le son** | Famille, Son, Niveau, Octave, Mono/Poly, Unisson, Désaccord, Glisse |
| **2 Façonner** | Filtre, Résonance, Attaque, Déclin, Maintien, Relâche, Drive, Couleur (sur les 4 couches à la fois) |
| **3 et 4 Multi-FX** | l'effet et ses 10 réglages, puis enveloppe du filtre et LFO pour tout le son |
| **5 Liaisons** | liens entre les couches 1-2 et 3-4 (sync, ring, xmod), largeur, analogique |
| **6 à 8 Couche** | la couche choisie (1 à 4) : allumée, source, niveau, hauteur, réglages de la source, filtre, saturation |
| **9 à 12** | enveloppes du volume, du filtre et de la hauteur, EQ |
| **13 et 14** | LFO 1 et LFO 2 |
| **15 à 17** | les deux LFO à pas |
| **18 à 20** | modulations (vélocité, molette…), zones de clavier |

- Dès la page 6, tout agit sur la **couche choisie**. Changer de couche ne change pas le son.
- Changer de son remplace tes réglages. Enregistre d'abord ton travail comme **son Maschine** : la Maschine garde tout.
- La source « sample » de la RMC7 n'est pas proposée : il n'y a pas de fenêtre pour choisir un fichier.

## Ce qui a été vérifié

- Compilé sous Linux x86-64 (glibc 2.35 au plus), **sans instructions AVX** (le processeur de la Maschine+ ne les a pas).
- Les trois passent **pluginval** (outil de contrôle des plugins), niveau 8, et leurs propres tests : les 23 briques, les
  14 types d'oscillateurs et les 328 sons ont été joués ; potards, sauvegarde et rechargement, réglages à fond.
- Ils n'ont **pas encore été essayés sur une vraie Maschine+**.

## Si le son craque

Dans OSC, baisse **Voix** (page 8). Dans ZCR, baisse l'**Unisson** (page 1) ou éteins une couche. Dans une chaîne, les
briques les plus lourdes sont Combulator, Gel spectral, FM, Décalage de fréquence et Semi-modulaire.
