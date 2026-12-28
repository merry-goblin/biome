# scenario

**Couche 3.** Une expérience écrite d'avance dans un fichier : la lire, la simuler avec une graine, juger ses critères.

Dépend de `core`, `spatial`, `metrics`, `world` et `command`. La bibliothèque toml++ est privée : aucun en-tête d'ici ne l'inclut.

État : implémenté (tranche T0.12).

En-têtes publics (`include/alife/scenario/`) :
- `scenario.hpp` : `Scenario`, `Criterion`, `Condition`, `Event`. De simples données.
- `parsing.hpp` : `read_scenario` (un fichier), `parse_scenario` (un texte), `ScenarioRejected` et ses `Error`, avec leur ligne.
- `execution.hpp` : `run_seed` (une simulation), `evaluate` (un critère, sur les fenêtres d'une série), `summarize` (toutes les graines).

Le format des fichiers, clé par clé : `scenarios/README.md`.

Règles d'emploi :
- **Un scénario lu est juste.** Ce qui se sait d'avance est refusé à la lecture. Il ne reste au monde à refuser que ce qui dépend de son état : une particule déjà retirée, un réservoir trop pauvre. Ces refus sont dans `SeedResult::rejections`, et font échouer le bilan.
- **L'état final est mesuré.** Le hash est celui de l'instant `end` ; la dernière mesure décrit ce même état.
- **Un critère sans mesure, ou qui rencontre un NaN, échoue.**
- **Un registre neuf par graine.** Des graines différentes peuvent tourner en même temps, chacune dans un thread.
- Ni fichier de sortie, ni affichage, ni date réelle ici : c'est le travail de `apps/headless`.

Contrat détaillé : les en-têtes, `conception/06 Décisions/ADR-0051 Format des scénarios et des verdicts.md` et `conception/07 Tranches/T0.12 - Scénarios et app-headless.md`.
