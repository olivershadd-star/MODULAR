# Audit du granulaire Modular 1.7.0

Audit en lecture seule du moteur livré, 3 décembre 2026. Aucune modification du DSP de production. Les diagnostics ont été compilés depuis une copie instrumentée de `Engine.h` et `RackDsp.h`, dans le sous-dossier `granular/` de cet audit ; ils n'altèrent ni les calculs ni les paramètres. Ce rapport distingue les observations numériques des choix de conception à écouter.

## Conclusion

Le granulaire est fonctionnel et borné, mais sa variété est limitée par son modèle de lecture, pas seulement par ses potards. Il découpe des fragments d'un historique causal, les répète au besoin jusqu'à la durée du grain, puis moyenne les grains superposés. Les deux canaux exécutent la même planification aléatoire. Il n'existe ni balayage indépendant de la mémoire, ni gel, ni lecture inversée, ni véritable distribution spatiale des grains.

La priorité est un **Granulaire V2 conservant l'ancien moteur pour les projets existants**. Ajouter des paramètres à l'algorithme actuel sans revoir les captures courtes et la position de lecture ne résoudrait pas les principales limites.

Le microbanc global du parent indique environ **57,49 µs par bloc de 128 échantillons, 48 kHz, huit états stéréo, réglages fixes**, et **81,47 µs en balayage**. La FM, le freeze, le shifter et le semi-modulaire coûtent davantage dans ce protocole. Le granulaire ne doit donc pas être présenté comme le principal gouffre CPU de Modular. Les chiffres proviennent du Cloud, pas du PC i5 utilisateur.

## Constats vérifiés dans le code et par diagnostic

### 1. Les attaques imposent une boucle très courte

`src/RackDsp.h:121–131` lance le premier grain dès cinq millisecondes d'enregistrement et fixe immédiatement son fragment disponible. Le grain demandé peut pourtant durer 80 ms par défaut. `:139–141` le fait ensuite boucler dans ce fragment.

Diagnostic à 48 kHz, grain 80 ms, recul 300 ms, dispersion nulle :

| Naissance du grain | Durée du grain | Fragment disponible | Période de boucle | Durée lue / période |
|---|---:|---:|---:|---:|
| 5 ms | 80 ms | 4,979 ms | 3,734 ms | 21,42 |
| 55 ms | 80 ms | 54,979 ms | 52,979 ms | 1,51 |
| 105 ms | 80 ms | 80 ms | 78 ms | 1,026 |

Le premier grain parcourt donc environ vingt et une périodes très courtes, même sans transposition. Une coloration de type bourdonnement/répétition est une conséquence plausible ; son caractère gênant dépend du matériau et doit être écouté. Les tests actuels vérifient que l'attaque existe et ne clique pas trop, pas qu'elle conserve le caractère de la source.

Chaque note MIDI réinitialise ces historiques (`src/Engine.h:75`), donc ce démarrage se répète à chaque note. Un simple maintien plus long du buffer changerait le modèle polyphonique et ne doit pas être introduit silencieusement.

**Priorité V2 :** lecture causale dans la mémoire vive avec bornes sûres, sans microboucle obligatoire au démarrage. À vitesse de lecture ≤1, un grain peut continuer à lire le matériau enregistré pendant sa vie : il n'a pas besoin de geler sa borne finale dès sa naissance. À vitesse >1, il faut du recul supplémentaire, un grain temporairement plus court avec fondu, ou une attente déclarée. La physique ne permet pas de lire un futur inexistant. La répétition d'un fragment court peut rester un mode créatif explicite.

### 2. À hauteur neutre et dispersion nulle, les grains tendent à lire le même son retardé

La position de départ est `naissance − recul − durée × vitesse`; la lecture avance ensuite de `vitesse`. À vitesse 1, la dépendance à la naissance s'annule : hors couture de boucle, chaque grain lit `instant présent − recul − durée`.

À 80 ms/grain et densité suffisante pour couvrir le temps, les grains ne représentent donc pas des gestes de lecture indépendants. La normalisation par la somme des fenêtres (`src/RackDsp.h:134–144`) restitue presque le même signal retardé.

Sur un sinus stationnaire 377 Hz d'amplitude 0,1, régime établi, densités 20/32/48/64 donnent toutes un RMS proche de **0,07070**. À densité 1, le RMS vaut 0,01793 et environ 92 % des échantillons sont quasi silencieux ; à densité 8, RMS 0,05072 et environ 36 % sont quasi silencieux.

Ce comportement est cohérent pour un mode transparent/ponctuel ; il ne constitue pas un bug mathématique. Il explique toutefois qu'une grande partie de la densité puisse produire peu de différence sur certains signaux. Le moteur n'a pas de vitesse de balayage indépendante permettant d'explorer réellement une autre évolution temporelle.

**Priorité V2 :** distinguer clairement un mode Live transparent et un mode Nuage avec positions/événements réellement distribués, éventuellement un mode synchronisé. La densité peut devenir une texture/occupation plutôt qu'un simple nombre de naissances par seconde.

### 3. La dispersion ne crée aucun espace stéréo depuis une source mono

Les canaux gauche et droit possèdent des historiques indépendants, ce qui préserve une entrée déjà stéréo (`src/RackDsp.h:176–184`). Mais les deux modules redémarrent avec la même graine aléatoire (`:41`, `:170`), le même compteur et les mêmes paramètres. Le paramètre `scatter` ne modifie que le recul temporel (`:126`).

Diagnostic : deux secondes de sinus mono envoyé aux deux canaux, dispersion 100 %, différence gauche/droite maximale = **0 exactement**.

Ce n'est pas un défaut de préservation stéréo : c'est l'absence de spatialisation. Il faut distinguer « conserve une stéréo existante » et « disperse les grains dans l'espace ».

**Priorité V2 :** un ordonnanceur stéréo partagé par grain, avec position/fenêtre communes et pan ou largeur contrôlés. Éviter deux ordonnanceurs indépendants qui détruiraient l'image stéréo d'origine. Une paire de grains peut partager sa lecture tout en recevant des gains de panoramique calculés à sa naissance.

### 4. Les commandes sont couplées et appliquées surtout aux nouveaux grains

- La taille change également le retard de lecture effectif. Un recul affiché de 300 ms associé à un grain de 80 ms produit environ 380 ms de recul à hauteur neutre, hors jitter et couture.
- La dispersion est un intervalle absolu de ±250 ms à fond, quelle que soit la durée des grains (`:126`). Pour un faible recul, les demandes trop récentes sont rabattues vers la limite des données enregistrées. Cela réduit le fragment puis favorise sa répétition : le potard mélange dispersion et couleur de bouclage.
- Durée/densité/recul/dispersion sont lissés à fréquence de contrôle (`:116`), mais un grain actif garde sa lecture, sa durée, sa transposition et son enveloppe initiales (`:124–131`). À faible densité, un mouvement peut attendre le prochain grain avant d'être audible. Cela peut être musical, mais doit être compréhensible.
- La transposition est un pas positif `exp2(pitch/12)`, sans direction inversée ni aléa de hauteur.

**Priorité V2 :** commandes plus orthogonales, unités explicites et distribution bornée selon le matériau réellement disponible. Ne pas présenter « dispersion » comme une macro de largeur stéréo dans la version actuelle.

### 5. Les courbes fines de l'interface ne correspondent pas aux courbes hôte

`plugin/RackEditor.h:25–28` utilise un skew GUI de 0,4 sur taille/recul, 0,5 sur densité/dispersion et 500 pixels de sensibilité. Les paramètres APVTS correspondants restent linéaires (`src/RackSchema.h:47–51`) pour conserver les anciennes automations. Le test `tests/test_plugin.cpp:132` exige explicitement cette différence.

La souris est donc plus fine dans les basses valeurs, mais une commande normalisée via l'hôte ne reproduit pas cette courbe. Un contrôleur MIDI absolu sur 128 positions ne reçoit pas automatiquement la précision ajoutée à la souris. La hauteur actuelle, ±24 demi-tons, est aussi grossière avec une commande CC absolue directe.

**Priorité V2 :** table commune de correspondance GUI/MPK/modulation, en gardant les conversions anciennes intactes pour la lecture des projets. Le mode relatif et une sensibilité fine sont pertinents ; modifier la courbe normalisée d'un ancien paramètre casserait les automations.

### 6. Le calcul est borné, avec des optimisations disponibles

La durée maximale (250 ms), la densité maximale (64/s) et le pool de seize grains (`src/RackDsp.h:168`) limitent l'occupation. Les naissances restent régulières, avec un grain à la fois ; le jitter n'affecte que la position de lecture, pas la répartition des événements. Tous les états ayant la même graine et le même départ se synchronisent entre voix/modules. Ce point crée des rafales de travail possibles, mais aucune mesure ici ne permet de l'accuser comme cause dominante des anciens craquements.

Pistes peu coûteuses à mesurer avant/après :

1. Unifier la planification et le calcul des fenêtres des deux canaux, tout en gardant deux flux audio.
2. Mettre en cache le ratio de hauteur tant que le paramètre ne change pas : `exp2` est actuellement recalculé à chaque naissance, séparément par canal.
3. Stocker les inverses des dénominateurs d'attaque/relâchement à la naissance plutôt que diviser pour chaque grain, canal et échantillon (`:136`).
4. Utiliser une table de fenêtres construite hors audio si plusieurs fenêtres sont ajoutées ; ne pas introduire des `sin`, `cos` ou `pow` par grain et par échantillon.
5. Retirer un grain terminé par index/pool plutôt que déplacer tous les suivants (`:142`). Gain attendu secondaire ; profiler avant de complexifier.
6. Décaler/décorréler les planifications entre voix de manière musicale et déterministe plutôt que copier le même nuage partout. Ne pas confondre cela avec une réduction garantie de charge moyenne.

Les buffers ne peuvent pas être globalement partagés entre toutes les voix sans changer le son : les traitements en amont et les notes peuvent leur fournir des signaux différents. Une nouvelle architecture stéréo partagée à l'intérieur d'une voix est bien plus sûre qu'un historique unique pour tout le synthé.

## Proposition Granulaire V2 — huit commandes

| Position | Commande | Fonction proposée |
|---|---|---|
| 1 | Taille | Durée du grain, courbe fine dans la zone utile ; bornes selon qualité explicite. |
| 2 | Densité | Fréquence/recouvrement lisible, courbe fine et occupation indiquée ; pas de hausse cachée du plafond. |
| 3 | Position | Position/recul dans la mémoire, avec comportement causal documenté et balayage en options. |
| 4 | Dispersion temporelle | Étendue temporelle du nuage, indépendante de la largeur. |
| 5 | Hauteur | Transposition des grains, geste relatif fin ; quantification et variance facultatives en options. |
| 6 | Largeur | Pan/dispersion spatiale des grains, tout en préservant une entrée stéréo. |
| 7 | Mix | Original / traité, identique au reste du rack. |
| 8 | Sortie | Niveau, identique au reste du rack. |

Les modes **Live / Nuage / Synchronisé**, le **Gel** et la **Direction avant/inverse** sont des boutons ou menus, sans ajouter de potards à la grille. Le contour/douceur reste disponible en détails avec des choix de fenêtre, sans supprimer son ancien paramètre. Les réglages secondaires — vitesse de balayage, jitter temporel distinct du pan, aléa de hauteur, symétrie de fenêtre, seed — utilisent le panneau de détails existant. Ne pas surcharger une macro pour cacher plusieurs effets impossibles à régler indépendamment.

Une page secondaire ne signifie pas plusieurs moteurs en parallèle. L'interface sélectionne les réglages d'un même moteur. Un preset ne doit pas activer spontanément des calculs supplémentaires en changeant de page.

## Budget de calcul proposé

- Un pool préalloué de **16 grains stéréo maximum par voix et emplacement**, identique en capacité au plafond actuel mais avec métadonnées/enveloppes partagées entre canaux.
- La texture normale peut viser 0,5–8 grains moyens simultanés et garder de la marge pour les transitions ; le plafond réel reste explicite. Ce mapping est une proposition à écouter, pas une valeur déjà validée.
- Modes Eco/Normal éventuels (8/16) choisis par l'utilisateur ; aucune baisse cachée de qualité ni de polyphonie dans les projets existants.
- Gel de l'écriture ou capture dans une mémoire déjà réservée, sans grosse allocation/copie dans un callback. La transition de gel doit être fondue.
- Pas de feedback granulaire complexe ni de filtre par grain dans la première V2 : ils multiplieraient le coût et ajouteraient d'autres problèmes avant d'avoir amélioré le noyau.
- Niveau comparé à volume égal. Une compensation RMS complète peut renforcer dangereusement des grains corrélés ; comparer normalisation par poids et compensation bornée/lissée sur sinus, bruit et transitoires avant de choisir.

## Préservation des projets

Option sûre : conserver le moteur historique comme variante **Classique**, et introduire une variante/mode de moteur versionné pour V2. Les anciens états sélectionnent explicitement Classique. Les nouveaux paramètres sont ajoutés en fin de liste et les anciens identifiants/plages normalisées restent inchangés. Conserver une comparaison numérique des rendus de référence Classique, en plus des tests V2.

## Ce que les tests actuels couvrent et ce qu'il manque

Les tests existants sont utiles : vraie entrée de chaîne (`test_rack.cpp:28–29`), présence de l'attaque et des queues, paramètres actifs (`test_effects.cpp:15–17`), coutures et dispersion finies (`test_bypass_clicks.cpp:8–11`), normalisation sans amplification (`test_module_refinement.cpp:17–18`), bornes et absence d'allocation. Ils n'établissent ni qualité musicale, ni variété, ni spatialisation.

Protocole V2 :

1. Sinus, bruit déterministe, impulsion courte, cymbale, voix et accord ; reproduire 10/40/80/250 ms, faible/fort recouvrement, hauteur −24/0/+24, recul nul/faible/long, mono et vraie stéréo.
2. Inspecter le début des 250 premières millisecondes : pas de microboucle imposée en mode Clean, pas d'accès futur, pas de trou caché rattrapé par du signal original.
3. Mesurer corrélation/intercanal et largeur avec une entrée mono ; conserver l'image d'une entrée stéréo en mode lié ; vérifier aussi la compatibilité mono.
4. Balayer les commandes à la souris, en CC dense et par automation. Observer le temps de réponse des paramètres appliqués aux nouveaux grains et la continuité des fenêtres.
5. Mesurer par blocs 64/128/256 à 44,1/48/96 kHz, une et huit voix, un et plusieurs granulaires. Temps CPU moyen + p99/max muraux, grainCount, naissances/refus, noteOn, mémoire et absence d'allocation. Séparer blocages système et travail DSP.
6. Tester dans Ableton sur le vrai i5, projet fixé, même buffer/pilote, Chrome dans un état documenté. Comparer à volume égal et conserver les cas sonores qui plaisent à l'utilisateur ; des mesures stables seules ne prouvent pas un meilleur instrument.

## Artefacts

- `granular_probe.cpp` : diagnostic externe, lecture et télémétrie sans modification du calcul.
- `granular_diagnostics.csv` : tailles de capture, périodes de boucle, identité L/R et RMS selon densité.
- `run_audit.py` crée la copie instrumentée temporaire de `RackDsp.h` (visibilité des champs uniquement). Aucun moteur de production n’est remplacé.
