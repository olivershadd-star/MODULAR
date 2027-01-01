# Lot 6A — page de montage des blocs (1.17.5)

Premier volet du lot 6 : édition et sauvegarde. La lecture enchaînée et les
transitions entre moteurs restent un chantier séparé. Aucun bouton Play factice
n'est ajouté. Aucun fichier DSP, identifiant VST ou moteur audio n'est modifié.
Les briques Maschine+ de 1.17.4 et leur compilation restent conservées.

## Données et liens

- 128 occurrences au maximum ; identité propre, référence variante/pattern,
  longueur de 1 à 1024 pas, 1 à 64 répétitions, nom de 40 caractères, huit couleurs.
- Un pas représente 1/16 de mesure en 4/4 ; les positions utilisent des entiers
  64 bits. Une phrase de cinq mesures reste exactement 80 pas.
- Réutiliser crée une occurrence liée. Créer variation copie les données de source
  dans un emplacement libre de variante sans charger ce moteur. La variante en cours
  exige les mêmes conditions d'arrêt que la copie 5A.
- Les ressources restent présentes après suppression/annulation. L'annulation
  porte sur le montage, pas sur les changements sonores effectués dans un rack.
- Song est lu depuis la variante sélectionnée et converti dans une nouvelle liste.
  Son ordre, ses répétitions, sa lecture et son mode restent inchangés.
- Déplacements, édition, réutilisation, détachement, suppression et import font
  partie d'un historique de 32 modifications. Il est réinitialisé au rechargement.

## Stockage

ARRANGER version 1 est optionnel, au niveau du projet. Les blocs ne contiennent
aucun audio ou DSP, seulement des références. Le montage n'est pas recopié dans
les instantanés de variantes, les presets instruments ou les bounces.
Un rappel de variante/instrument conserve le montage global.

Indices, longueurs, répétitions, identités uniques et références à des variantes
existantes sont vérifiés avant application. Une ancienne session sans ce bloc
reste un projet sans montage. Le format VARIANTS version 1 reste inchangé.

## Vérification

Le test natif `variants` couvre les positions exactes, liens/identités, déplacements,
XML, annulation/refaire et rejets d'identités dupliquées. Les tests du plug-in
couvrent sauvegarde/réouverture, projet sans banque préalable, détachement puis
édition indépendante, absence de récursion dans les variantes, import Song conservant
l'original, données invalides, export d'instrument et ouverture/retour de la page.
La capture `Modular-preview-arranger.png` documente la disposition.
La suite existante reste active. Aucun gain CPU ou test matériel n'est revendiqué.

## Suite

Le prochain volet doit préparer les constructions hors du calcul audio et organiser
les transitions à la frontière musicale. Il ne doit pas appeler le chargement complet
d'un projet dans le callback. La vue pistes dépliées et les longues automations
restent des étapes ultérieures du plan.
