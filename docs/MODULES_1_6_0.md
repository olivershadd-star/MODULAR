# Modular 1.6.1 — première étape du nouveau rack

Huit emplacements libres, deux colonnes et quatre rangées sur une page, cadres et cellules de potards identiques. La page entière s’adapte à la fenêtre. Les emplacements vides sont transparents. Tout type peut être répété et déplacé. Huit emplacements ne constituent pas une garantie de huit traitements lourds simultanés sur tout ordinateur. Huit voix restent la valeur initiale, les projets sauvegardés gardent leur budget.

## Entrée et rôles automatiques

Le menu d’entrée propose WAV/excitation, onde simple, impact ou « Aucune : source dans le rack ». Un module FM ou Wavetable sans générateur actif ni source externe en amont génère du son. Sinon il utilise le signal entrant comme modulation de phase. L’indication Source/Traitement se met à jour avec le routage. Une entrée WAV silencieuse, une fin de fichier ou un silence entre notes ne transforme jamais un traitement en source. Un module OFF est transparent et ne crée pas une source. Les traitements ordinaires précédant le premier générateur ne créent pas une connexion de source à eux seuls.

En mode traitement, l’oscillateur interne est piloté par l’entrée et son amplitude suit celle-ci : il n’est pas ajouté en couche autonome. Une petite traîne de suivi d’amplitude peut subsister après le signal. Le potard Mix permet explicitement de mélanger original et résultat. Un oscillateur interne reste nécessaire à la modulation FM/PM ; ce n’est pas un filtre transparent du WAV.

Exemples :

- Aucune entrée → FM → Granulaire → Double corps → Saturation.
- WAV → Saturation → Granulaire → FM → Chorus.
- Aucune entrée → Wavetable → Peigne → Delay.

## Huit commandes

| Module | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| FM | Rapport | Intensité | Feedback | Accord | Déclin modulation | Maintien modulation | Mix | Sortie |
| Wavetable | Position table | Accord | Courbe / modulation d’entrée | Vitesse mouvement | Profondeur mouvement | Couleur | Mix | Sortie |

Le changement de source, d’ordre ou d’activation d’un générateur passe par un fondu de routage. Le mode source calcule une seule onde mono, distribuée aux deux canaux ; les traitements conservent deux états indépendants.

La FM réutilise notre moteur à deux opérateurs, à double fréquence avec filtre de décimation. En traitement, le signal entrant remplace le modulateur interne ; rapport/feedback agissent donc principalement en mode source. L’enveloppe de modulation reste active. L’enveloppe globale attaque/relâchement et la vélocité gouvernent les sources du rack.

La wavetable est une première banque native à quatre positions sinus/triangle/dent de scie/carré avec interpolation entre formes et tables à limites harmoniques par octave. Le troisième contrôle courbe la phase en mode source, ou dose la modulation par l’entrée en mode traitement. Le mouvement interne parcourt les formes. Les tables sont construites une seule fois hors du rendu audio. Pas encore d’import de wavetable externe. La modulation de phase forte peut ajouter des composantes et de l’aliasing : cette première version reste expérimentale, notamment dans l’aigu.

## Compatibilité

Les 720 anciens ordres à six emplacements sont conservés à l’identique, avec G/H ajoutés en fin. Les 24 ordres historiques à quatre modules restent en tête. Les anciennes plages normalisées de `rack_order` et `mN_type` ainsi que les indices existants sont conservés. Les nouveaux types utilisent `mN_kind`, et les nouveaux ordres `rack_order8`; ces paramètres sont ajoutés après tous les précédents. Les nouvelles commandes disposent d’identifiants stables par instance.

Les recettes sont au schéma 6, avec lecture des schémas 1–5 et initialisation des nouvelles commandes et des emplacements G/H. Les projets antérieurs gardent leur source FM globale : une entrée historique et son panneau apparaissent pour ces projets, sans migration destructive ni remplacement d’un module occupé. Pour les nouvelles créations, utiliser le module FM.

## Périmètre

Cette livraison concerne le rack à huit emplacements et les modules FM/Wavetable. Les effets Surge/Airwindows/DaisySP, le pilotage MPK dynamique, les modules LFO/automation et le séquenceur dédié constituent des étapes suivantes ; ils ne sont pas inclus.

## Vérifications

Tests moteur existants, permutations et préservation des 720 ordres, modes générateur/traitement aux fréquences 44,1/48/96 kHz, entrée silencieuse, canaux stéréo indépendants, bypass, réordonnancement et extinction de huit voix. Tests JUCE des sauvegardes/recettes, emplacements G/H, sélection de type, rôle automatique et disposition à plusieurs tailles d’écran. Le comportement physique dans Ableton sur le PC de référence reste à écouter et mesurer.
