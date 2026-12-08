# Licences et crédits

Modular intégrant les traitements de Surge est distribué depuis la version 1.9 sous GNU Affero GPL version 3 ou ultérieure. Le texte complet figure dans LICENSE. Les sources correspondant aux versions distribuées sont disponibles dans les tags du dépôt https://github.com/olivershadd-star/MODULAR et dans les archives Source code de chaque release. Les scripts de compilation et les versions exactes des dépendances y sont inclus.

- Surge Synth Team et contributeurs, Vember Audio / Claes Johanson : DSP de Surge XT et bibliothèques SST. GPL-3.0-or-later. Sources, versions, modifications et licences dans third_party/surge/.
- fmt, Victor Zverovich et contributeurs : formatage utilisé par les métadonnées SST. Licence dans third_party/surge/licenses/fmt.txt.
- JUCE 8.0.6, Raw Material Software / JUCE et contributeurs : interface audio et graphique. Utilisation sous AGPLv3 ; sources officielles à https://github.com/juce-framework/JUCE/tree/51a8a6d7aeae7326956d747737ccf1575e61e209 . Le script Construire_Windows.ps1 télécharge cette révision. Avis et licences propres à JUCE dans cette distribution source.

Les adaptations et réglages de Modular ne sont pas validés ni soutenus par les auteurs de ces projets.

## Sequencer integration — Modular 1.9

KINETAKT TRIG timing/condition semantics adapted for one MIDI line, from
Aniki Shad / ANKS Labs, commit c6cc6903a2018aeece4c55e0fb92da176384021a.
Source: https://github.com/olivershadd-star/KINETAKT
AGPL-3.0-or-later. The combined Modular 1.9 distribution uses AGPL-3.0-or-later;
existing third-party components keep their own licences.

MLG Alpha generation engine and engine tests by Aniki Shad / ANKS Labs,
commit eb5c15fc56c5c3755487d8ccfc2ac83db41ea669, reused for this author's integration.
Source: https://github.com/olivershadd-star/MLG-Alpha
Files under third_party/mlg retain the original generator implementation.
The large MIDI library, dictionary, Max device and Live clip writer are not included.

## RMC7 TONE integration — Modular 1.10

Aniki Shad / ANKS Labs, RMC7 commit 0d897157fe6123ecb15bae1a7b186b71beb07bb8.
https://github.com/olivershadd-star/RMC7 — AGPL-3.0-or-later.
Native TONE DSP, parameter model and six adapted preset recipes. Modifications
and source mapping in third_party/rmc/README.md. Full licence in LICENSE.
This independent engine is not proprietary Roland ZEN-Core.
