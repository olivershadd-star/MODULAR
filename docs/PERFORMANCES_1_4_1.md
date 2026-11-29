# Modular 1.4.1 — voix et freeze

## Changements

En mode libre, l’identité IFFT(FFT(fenêtre × entrée)) permet de restituer directement le signal fenêtré. Le recouvrement et la fenêtre nécessaires à une prochaine capture sont conservés. Une capture calcule les spectres requis à partir des fenêtres mémorisées. Les transitions libre/maintenu et les recaptures rapides restent couvertes par les tests. Une nouvelle capture peut nécessiter deux analyses et une synthèse ; son coût ponctuel reste élevé.

Les voix utilisent des phases de hop distribuées en ordre binaire inversé : les premières 2, 4, 8 et 16 voix sont réparties sur les 256 échantillons. L’horloge absolue du moteur tient compte des déclenchements décalés ; chaque emplacement a en plus son décalage. Les canaux gauche/droit d’une même instance restent synchronisés et leurs mémoires audio indépendantes. Il n’y a aucun worker concurrent ni allocation dans le rendu.

Ce décalage ne change pas le délai live de 1024 échantillons en régime établi. Il peut modifier le démarrage et l’instant de capture d’au plus un hop ; les captures ne sont donc pas garanties identiques échantillon par échantillon à la version précédente. Le mode libre est comparé à l’ancien algorithme à phase identique : erreur maximale observée 1,7e-16 sur sinus, bruit, impulsions et cycles de maintien/relâchement.

Le paramètre global Polyphonie (1–16) est ajouté après tous les anciens paramètres. Sa valeur initiale et la restauration des anciens états restent à 16. Le compteur UI donne les chaînes de voix effectivement actives, queues incluses. Les chaînes et presets de module conservent le budget courant ; un projet complet le sauvegarde.

À la limite, une voix relâchée est choisie en priorité, puis la plus ancienne. L’ancienne chaîne cesse de calculer ; sa dernière contribution stéréo est reliée à celle de la nouvelle voix par une interpolation de 3 ms. Il s’agit d’une correction de discontinuité, pas de la continuation complète de l’ancienne queue. Les petites contributions de fondu ne sont pas comptées comme chaînes actives. Une baisse de la limite utilise le même fondu vers zéro. CC120 et panic arrêtent également ces contributions.

Aucune détection automatique de silence n’a été ajoutée : un retard ou une capture peut encore produire du son après une entrée silencieuse. Le budget explicite permet de contrôler le cumul sans couper secrètement des queues qui respectent encore la limite.

## Mesures locales

Banc extérieur à l’application : 48 kHz, blocs 128, source sinus de contrôle, trois répétitions, thread CPU séparé du temps écoulé. Chaîne : shifter, double corps, granulaire, semi-modulaire, chorus, freeze. Avant/après, 37 260 relevés par version. Ce n’est ni le PC de l’utilisateur, ni son preset exact, ni le pourcentage CPU global de Live.

Pour huit voix, freeze libre : temps médian par bloc de 1,472 ms à 0,883 ms (environ -40 %). Pour seize voix : 3,215 ms à 1,959 ms. Avec maintien, le coût moyen reste substantiel ; la répartition supprime l’alignement volontaire des horloges mais ne garantit pas l’absence de pointes système. Les quantiles élevés dans la VM restent bruités : pas de promesse de même gain ou d’absence de craquement sur tout PC.

## Validation

Référence numérique conservée dans les tests ; reconstruction, capture, recapture, phases et délai live ; distribution des frames ; limites 1/4/8/16 ; continuité au remplacement et lors d’une baisse de limite ; sustain, note-off, CC120 et panic ; absence d’allocation pendant les changements de budget et le rendu. Les tests du plugin vérifient la sauvegarde, le défaut 16 d’un ancien état, les indices existants et le compteur réel.

Le banc livré ajoute user_six_live et user_six_live_8. Le script Diagnostics permet de mesurer le PC cible. Six emplacements ne constituent pas une garantie de seize voix sur six traitements lourds. Vérifier dans Live avec le même fichier, même fréquence et même buffer ; essayer d’abord une limite de 8, puis 4 si nécessaire.
