# Lot 4 — contrôles, banques et mémoires de module

## Contrat

- Dix identités d'instances par rack Live. La position graphique ne définit aucune cible.
- Sélecteurs de type observés par des compteurs atomiques, sans allocation dans leur
  notification. Un aller-retour de types entre deux rafraîchissements invalide aussi
  les anciennes liaisons. Les algorithmes internes restent la même instance.
- Suite : catalogue des détails partagé et complément des identifiants réellement
  affichés sur l'original. Mode Écran historique conservé. Pages vides explicites.
- Les 32 macros se calculent indépendamment du menu affiché. Les 24 nouvelles macros
  sont neutres par défaut. Le contrôle MIDI de huit potards suit la banque choisie,
  avec rattrapage de valeur après changement de banque.
- Une destination par macro. Un conflit entre nouvelles écritures absolues est signalé,
  avec priorité au routage antérieur. Les conflits historiques de la banque A conservent
  leur ordre pour ne pas transformer les morceaux existants.
- A/B de module : deux listes de valeurs, un seul DSP. L'ordre, les sources, les autres
  modules et leurs voix ne sont pas rechargés lors d'une comparaison. Les modulations
  restent actives et les valeurs comparées sont les valeurs de base.

## Stockage et compatibilité

`macro1`…`macro8` et tous les paramètres de 1.17.0 restent à leur place. `macro9`…
`macro32`, ainsi que leurs homologues `live_b_`, sont ajoutés à la fin. Les huit
nœuds MACRO historiques restent dans PERFORMANCE. Une extension MACRO_BANKS version 1
porte les 24 suivants, les noms et la banque affichée. En son absence, ces banques
sont non assignées. Les noms sont limités et les indices/versions/doublons vérifiés.

Les cibles de macros portent aussi l'UUID d'instance ; la migration des fichiers
anciens conserve leurs destinations numériques. Les compteurs d'événements restent
des données de fonctionnement, pas des identifiants sérialisés.

MODULE_AB version 1 est optionnel, valide les champs et les plages avant chargement,
et utilise les mêmes identités. Les recettes de module remappent la copie sur sa
nouvelle identité ; les recettes de chaîne gardent leurs liens internes. Projets,
presets instruments et constructions de bounce conservent ces informations. Les
comparaisons sont propres à chacun des deux racks Live.

## Vérifications prévues dans la suite complète

- Native : quatre banques, franchissement du rattrapage MIDI, remplacement au même type,
  destinations cachées du grain et du deuxième corps ; tests historiques de performance.
- Plug-in : indices VST historiques et unicité des identifiants hôte ; 32 valeurs par rack.
- Banques cachées simultanées, menu neutre, conflit affiché, reprise MIDI sans saut,
  dessin de la macro 9 sans écrire dans la macro 1.
- Suite sur chaque famille de modules, sans répéter les commandes principales.
- Déplacement et aller-retour de type automatisé ; cible orpheline puis reliaison explicite.
- Mémoires A/B séparées, copie, projet, duplication de module et reprise de bounce.
- Fichiers anciens : banques nouvelles inactives et mode Écran conservé.

Le callback ne parcourt ni UUID ni ValueTree. Les destinations effectives sont
vérifiées par compteur atomique et utilisent les champs numériques déjà présents.
Le banc et la validation d'écoute du PC du studio restent nécessaires ; aucune
capacité CPU universelle n'est annoncée. Les routages multicibles, les additions
relatives et la page arrangeur ne font pas partie de ce lot de contrôles.
