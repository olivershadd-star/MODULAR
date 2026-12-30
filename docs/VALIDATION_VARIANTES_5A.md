# Lot 5A — variantes de construction a l'arret (1.17.2)

Premiere etape du lot 5, sans modification de `src/`, du DSP ni des parametres VST.
Les moteurs, le sequenceur, les bounces et leur rappel utilisent leurs chemins existants.

## Comportement

- Seize variantes au maximum, copie independante et nom de 40 caracteres.
- Rappel explicite a l'arret du sequenceur et de l'hote ; refus pendant un bounce.
- Etat complet de construction : sources A/B, modules, identites, comparaisons A/B,
  macros/courbes, sequenceur, regions de boucles, fichiers et constructions de bounce.
- Console et mastering communs au rappel ; traitement du rack et automation locaux.
- Aucun DSP pour les variantes inactives. Les arbres de reglages sont copies ; les
  chaines audio JUCE restent immuables et partagent leurs donnees en memoire.
- Bloc optionnel VARIANTS version 1 : ressources audio uniques entre variantes,
  references numeriques et arbres prives de reglages. La copie historique courante
  du projet reste presente ; il ne s'agit pas d'une deduplication de tout le fichier.
- Les fichiers anciens sans ce bloc ouvrent une construction unique. Les presets
  instruments et les constructions de bounce n'embarquent pas la banque de variantes.
- Lecture des versions/indices/references et rejet des doublons avant remplacement
  de la banque. Un rappel echoue laisse la variante selectionnee et son audio courant.

## Verification

Le test natif `variants` verifie la copie privee, la table de ressources, le changement
d'audio sans ecraser l'original, le passage par XML, les references manquantes, les
indices invalides, la capacite et la migration d'un ancien fichier.

Le test du plug-in verifie les sources WAV, reglages/macros, sequences et regions,
la console commune, le rebounce independant puis la sauvegarde/reouverture, les deux
racks Live, les refus pendant la lecture ou la capture et l'export d'instrument.
La suite existante reste active ; une capture `Modular-preview-variants.png` documente
l'integration du bouton dans la barre existante.

Les mesures et l'ecoute sur le PC du studio restent a effectuer. Aucun gain CPU
chiffre n'est annonce. Le rappel recharge les fichiers et lecteurs ; il n'est pas
une transition musicale en temps reel. La limite historique de projet (320 Mio)
reste appliquee au chargement.

## Suite du plan

Les occurrences liees/detachables, la copie d'une seule piste entre blocs et
l'enchainement a une frontiere musicale restent a construire avec l'arrangeur.
Les lots 6 a 8 ne sont pas annonces comme realises par cette livraison.
