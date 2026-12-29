# MODULAR 1.16.13 — lot 1B, raccords du sampler

## Référence et défaut confirmé

Référence : 1.16.12, commit GitHub `6fdb3f83ffa8641dea07eee3057a20fbb871d3ff`.
Le test de continuité échoue sur cette référence : le redéclenchement mélangeait
la nouvelle lecture avec un seul échantillon de l'ancienne sortie, tenu pendant
2 ms. Il ne poursuivait pas la lecture sortante. Les verrous de région appliqués
avant la nouvelle note avaient en outre déjà modifié son état de lecture.

Cette reproduction est synthétique. Elle ne prouve pas l'origine du défaut
historique H → I à 61,44 s dans 6.anksres.

## Correction dans `src/LoopSync.h`

- Séparer l'état de lecture copiable du mixeur/EQ. Une piste garde son lecteur
  principal et un seul état sortant préalloué ; la copie est trivialement copiable.
- Capturer cet état avant la première modification de paramètres d'un même pas,
  ou avant le trig quand aucun paramètre ne change. Conserver région, curseur,
  hauteur, vitesse, état WSOLA, vélocité et enveloppe sortants.
- Faire avancer les deux lectures pendant le fondu linéaire de 2 ms. Une région
  entrante plus courte ne coupe pas prématurément la sortie précédente.
- En cas de chevauchement de transitions, conserver la lecture dominante encore
  active et faire disparaître le résidu du mélange précédent sur la durée bornée
  du fondu. Le premier essai, qui recopiait toujours la nouvelle lecture faible,
  échouait au test de retriggers extrêmes à +24 demi-tons : il accumulait un décalage.
- Effacer les transitions au reset, à l'arrêt du séquenceur, au changement de
  source et au changement de mode concerné. Le mixeur et l'EQ ne sont pas dupliqués.
- Ne pas calculer l'alignement d'un futur grain WSOLA si le lecteur sortant
  expirera avant de l'utiliser. Le lecteur principal conserve son comportement.

Aucun paramètre VST, identifiant de module ou format de projet n'est modifié.
Le mode Auto historique n'active pas ces transitions. La polyphonie du synthé
ne change pas ; ces lecteurs concernent les pistes audio du sampler.

## Vérifications reproductibles

`test_sampler_transitions` vérifie, avec des signaux de test stéréo :

| Cas | Vérification |
|---|---|
| Redéclenchement simple et changement de région | Mélange attendu de l'ancienne lecture en mouvement et de la nouvelle |
| 44,1 / 48 / 96 kHz, Sync et one-shot | Durée du fondu en échantillons et conservation stéréo |
| Région, hauteur et note changées avant le trig | La première sortie poursuit l'ancien état |
| Trig tous les sept échantillons | Sortie finie, continuité et zéro allocation dans le traitement |
| Triggers répétés à +24 demi-tons pendant deux secondes | Absence d'accumulation du résidu |
| Destruction de l'ancien sample après remplacement | Aucune lecture d'une source libérée |
| Reset et région plus courte que le fondu | Extinction bornée et absence de sortie résiduelle |
| 100 / 125 / 160 BPM à 44,1 et 48 kHz | Même phase native avec blocs de 64 et 1024 échantillons |
| Horizon WSOLA borné, plusieurs phases et frontières de grains | Audio identique au lecteur complet sur toute la durée encore utile |

Les suites existantes `loop_sync`, `kinetakt_loops`, `performance`, `mixer`,
`realtime` et les tests du plug-in restent actives. Ces derniers vérifient
notamment les modes Auto / Continue / Redéclenchement / Tenue et les sauvegardes.

Commande du nouveau test sous Windows après construction :

```text
ctest --test-dir build-win -C Release -R sampler_transitions --output-on-failure
```

La vérification locale AddressSanitizer/UndefinedBehaviorSanitizer couvre les
accès mémoire et comportements indéfinis du nouveau test. LeakSanitizer est désactivé
car l'environnement d'exécution sous ptrace ne le supporte pas. Le compteur
d'allocations du test reste actif sur le traitement audio.

Une comparaison locale avant/après de deux scénarios Auto historiques, avec les
mêmes source, compilateur et options, donne exactement les mêmes empreintes audio :
`16922738930470604919` (one-shot) et `6716385061916036054` (Sync).
Ces empreintes ne sont pas un contrat portable entre compilateurs et plateformes.

## Charge et limites

Un banc local ciblé compare quinze lecteurs à 48 kHz, blocs de 128, 125 BPM,
avec des retriggers simultanés tous les 5760 échantillons, en lecture native puis
en étirement temporel. Il a servi à repérer les préparations inutiles du lecteur
sortant. Les durées varient avec l'ordonnancement du conteneur ; aucun gain de CPU
sur le PC du studio n'est déduit de ces chiffres. Pendant 2 ms, une transition
peut demander deux lectures au lieu d'une ; hors transition, un seul lecteur est rendu.

Restent à vérifier avec les fichiers réels : 6.anksres, V08, leurs WAV, la frontière
H → I et les raccords d'arrangement. Ce lot ne déplace pas toute la préparation
WSOLA hors du callback et ne remplace pas le transport par une horloge entière
absolue. Il ne crée ni rack aval universel, ni deuxième rack Live : ces lots restent
distincts dans le plan.
