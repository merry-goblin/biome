---
tags: [adr]
statut: acceptée
date: 2026-12-21
---
# ADR-0044 Changements de documentation hors tranche

Complète [[ADR-0009 Dépôt GitHub et licence MIT]], [[ADR-0026 Méthode révisée après audit]] et la préparation d'une tranche (`.claude/skills/tranche/SKILL.md`, étape 0). Décisions d'Alexandre du 2026-12-21 (points 1 à 5) et du 2026-12-22 (points 5 à 9 complétés ou ajoutés), à la suite de [[Audit 2026-12-21 - clarté du vault]] et de [[Audit 2026-12-21 - documentation hors tranche]]. Procédure pas à pas : [[Méthode de développement]], « Travail hors tranche ».

## Contexte
La méthode ne connaissait que deux sortes de branches : une branche par tranche (`tranche/T<palier>.<n>-<nom>`) et une branche par exploration (`exploration/E<n>-<nom>`). Le vault n'était mis à jour qu'à la clôture d'une tranche. Rien ne disait comment appliquer des corrections de documentation sans tranche en cours, ni qui les valide. Le job `integrite` de la CI juge déjà « sans objet » une branche qui n'est pas une branche de tranche : rien ne vérifie donc le périmètre gelé sur une telle branche.

Le second audit a montré deux autres trous. Le mot « décision » n'était pas défini, alors que le journal consignait des « décisions » sans ADR. Et le vault ne permettait pas de savoir si une tranche « livrée » avait été fusionnée : sa porte 3 n'était notée qu'à l'ouverture de la tranche suivante.

Options envisagées : (A) une branche de documentation, une PR et une entrée de journal ; (B) faire passer toute correction par une tranche d'outillage, ce qui est lourd pour des corrections de texte.

## Décision
Option A.
1. **Branche et PR.** Un changement de documentation fait hors d'une tranche passe par une branche `docs/<nom>`, puis une PR vers `main`. Comme pour une tranche, Claude crée la branche et committe ; Alexandre pousse la branche, ouvre la PR et la fusionne. Pas de fiche de tranche, pas de porte : la fusion par Alexandre vaut validation. La PR attend les six contrôles obligatoires de `main` ; le contrôle `integrite` y répond « sans objet ».
2. **Journal.** Chaque branche `docs/` ajoute une entrée datée à [[Journal de conception]] : ce qui change, et pourquoi.
3. **Ce qu'une branche `docs/` peut toucher** : le vault `conception/` ; `CLAUDE.md` et `libs/*/CLAUDE.md` ; `README.md` à la racine et `libs/*/README.md` ; le corps (le texte sous l'en-tête) des consignes d'agents, `.claude/agents/*.md` et `.claude/skills/tranche/SKILL.md`, quand il les aligne sur une décision ou un choix de pilotage déjà pris. Les fichiers de `.claude/` restent déposés par Alexandre (règle 7 de `CLAUDE.md`). Un changement du corps seul ne touche pas aux blocages : il ne demande pas d'essai à blanc.
4. **Tout le reste est interdit sur une branche `docs/`**, en particulier le code, les tests, les scénarios, les fichiers CMake, `tools/`, `.github/`, et l'en-tête YAML entier des définitions d'agents et de `SKILL.md` (`name`, `description`, `tools`, `disallowedTools`, `model`, blocages…). Ces changements passent par une tranche.
5. **Décision ou choix de pilotage.** Une branche `docs/` corrige, précise ou aligne un texte ; elle ne change pas une décision.
   - Une **décision** fixe une règle durable : architecture, modèle, règle de méthode, périmètre. Elle a toujours un ADR, décidé par Alexandre, qui peut être porté par une branche `docs/`.
   - Un **choix de pilotage** organise le travail : ordre et moment des tranches, statuts, passage d'une phase à l'autre, destinations de dette. Alexandre le fait ; il est consigné dans le journal et dans la note du palier, sans ADR.
   - En cas de doute, demander à Alexandre.
6. **Point de départ.** Toute branche, de tranche ou `docs/`, part de `main` récupéré sur GitHub : `git fetch origin`, puis `main` avancé sur `origin/main`. En conversation, ce `fetch` se fait sur le PC d'Alexandre avant tout paquet git.
7. **Porte 3.** Une tranche « livrée » peut déjà être fusionnée : l'historique de `main` sur GitHub fait foi, pas le vault. La première branche ouverte après la fusion, de tranche ou `docs/`, inscrit la porte 3 : dans la fiche (champs `statut`, `pr` et `porte3`), dans la note du palier (« terminée ») et dans le journal. La confirmation des destinations de dette reste un choix d'Alexandre.
8. **Tranche ouverte.** Pendant une tranche ouverte, une branche `docs/` ne touche ni la fiche de cette tranche, ni sa rubrique dans la note du palier ; son entrée de journal s'ajoute en fin de fichier.
9. **ADR accepté.** Le texte d'un ADR accepté ne se réécrit pas. Quand un autre ADR le complète ou le modifie, on ajoute en tête un encadré qui renvoie à cet ADR, et on le signale dans sa ligne de [[Décisions]].

## Conséquences
- (+) Les corrections de documentation ne bloquent pas, et ne se mêlent pas, au travail d'une tranche.
- (+) Chaque correction laisse une trace : PR et journal.
- (+) L'état d'une tranche se vérifie toujours au même endroit : l'historique de `main`.
- (−) Sur une branche `docs/`, le périmètre gelé n'est vérifié par aucun contrôle automatique : la règle tient par la consigne et par la relecture de la PR par Alexandre.
- (−) La première branche ouverte après une fusion a une tâche de plus : inscrire la porte 3.

## Liens
[[Méthode de développement]], [[Agents et orchestration]], [[Décisions]], [[Glossaire]].
