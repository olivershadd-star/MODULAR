# Lot 5B — copie ciblee d'une piste audio (1.17.3)

Suite bornee des variantes 5A : aucun nouvel arrangeur, aucun changement DSP,
aucun parametre VST ajoute ou renomme, aucun changement de format de projet.

## Contrat

- Source : une des autres variantes sauvegardees en memoire ; audio 1 a 15 uniquement.
- Destination : meme numero de piste dans la variante actuellement ouverte.
- Le fichier, ses mesures/decalage, le controle Play et le mode de lecture sont copies.
- La construction de bounce est une copie privee, conservant son origine Live A ou B.
- La piste 1 garde aussi son rack aval ; aucun rack aval nouveau n'est cree ailleurs.
- Seule la ligne du pattern source selectionne est copiee dans le pattern destination
  selectionne, avec ses reglages de sample et les verrous de scene propres a cette ligne.
- Les autres pistes/patterns, les racks Live et leurs sources/macros restent en place.
- Console et mastering, tempo, swing, choix de scenes, fill et mute/solo de sequenceur
  restent ceux de la destination. Une copie ne promet pas un son identique si ces
  reglages globaux different entre les deux variantes.
- Refus si la source sequencee imposerait d'activer Kinetakt globalement. Une boucle
  source libre reste Continue a destination, sans recuperer des trigs inactifs.
- Copie a l'arret de la ligne et de l'hote, hors bounce et hors reprise de cette piste.
- Confirmation dans l'interface avant remplacement d'un fichier audio existant.

## Implementation et validation

`VariantTrackSequence.h` ne copie que des donnees de sequence. Les scenes sont
preparees avant affectation ; si les verrous depassent la capacite, rien ne change.
Les indices sont bornes et la piste synthe reservee est exclue.

`VariantTrackIO.h` reutilise le decodeur audio et le rappel Kinetakt existants.
Fichier, construction, region temporelle et parametres de lecture/insert sont
valides avant installation. Un seul lecteur de fichier est remplace ; les fichiers
retires sont detruits apres liberation du verrou audio. Aucun rechargement du
projet entier ou clonage d'un moteur audio n'est necessaire.

Le test natif Kinetakt est etendu : micro-timing, region, autres pistes et patterns,
verrous de scenes, saturation de capacite, absence d'application partielle et modes.
Les tests du plug-in couvrent copie WAV/bounce, racks Live inchanges, console commune,
rack aval, reprise/rebounce audible, original intact puis sauvegarde/reouverture,
lecture/capture/reprise protegees et rejection d'audio ou de parametres invalides.
Les tests historiques restent actifs.

## Limites de ce volet

Pas de changement de numero de piste, pas de copie du synthe reserve, pas de rappel
en lecture, pas d'occurrences liees ou d'arrangeur. Les scenes sont copiees par leur
numero, sans changer les selections globales. La validation d'ecoute sur le PC du
studio reste a effectuer ; aucun gain CPU chiffre n'est revendique.
