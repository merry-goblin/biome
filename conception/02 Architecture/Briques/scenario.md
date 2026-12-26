---
tags: [brique]
couche: 3
dépend_de: [core, spatial, metrics, world, command]
statut: en cours
palier: 0
---
# scenario

**But.** Une expérience écrite d'avance dans un fichier : la lire, la simuler avec une graine, juger ses critères.

**Responsabilités**
- Lire un scénario TOML et le refuser en citant toutes ses fautes, avec leurs lignes.
- Simuler une graine, avec ses événements datés ([[command]]).
- Juger chaque critère sur les séries de [[metrics]], puis faire le bilan des graines.

Elle n'écrit aucun fichier, n'affiche rien et ne lit pas la date réelle : c'est le travail d'app-headless ([[Applications]]).

**Invariants** ([[ADR-0051 Format des scénarios et des verdicts]])
- Rien n'est ignoré. Un scénario accepté est exécutable ; il ne reste au monde à refuser que ce qui dépend de son état.
- Un refus du monde, un NaN ou une absence de mesure font échouer.
- L'état final est mesuré. Le hash d'une graine est celui d'une simulation ordinaire avancée jusqu'à la fin.

**Livré au palier 0** ([[T0.12 - Scénarios et app-headless]]) : le seul monde de particules ([[world]]). En-têtes dans `libs/scenario/include/alife/scenario/` :
- `scenario.hpp` : `Scenario`, `Critere`, `Condition`, `Evenement` ;
- `lecture.hpp` : `lire_scenario`, `analyser_scenario`, `ScenarioRefuse`, `Erreur` ;
- `execution.hpp` : `executer_graine`, `juger`, `dresser_bilan`.

Format des fichiers, clé par clé : `scenarios/README.md`. Pièges connus : `libs/scenario/CLAUDE.md`. La bibliothèque toml++ reste privée.

**Spécification détaillée** : tranche T0.12 de [[Palier 0 - Fondations]].

**Tests clés**
- Une faute à la fois, puis plusieurs : la bonne ligne, la bonne clé.
- Fenêtres jugées comme chaque mesure.
- Même hash qu'une simulation sans registre.
