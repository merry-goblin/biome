---
tags: [adr]
statut: acceptée
date: 2026-12-21
---
# ADR-0044 Changements de documentation hors tranche

Complète [[ADR-0009 Dépôt GitHub et licence MIT]] et [[ADR-0026 Méthode révisée après audit]]. Décision d'Alexandre du 2026-12-21, à la suite de l'audit de clarté du vault du même jour.

## Contexte
La méthode ne connaissait que deux sortes de branches : une branche par tranche (`tranche/T<palier>.<n>-<nom>`) et une branche par exploration (`exploration/E<n>-<nom>`). Le vault n'était mis à jour qu'à la clôture d'une tranche. Rien ne disait comment appliquer des corrections de documentation sans tranche en cours, ni qui les valide. Le job `integrite` de la CI juge déjà « sans objet » une branche qui n'est pas une branche de tranche : rien ne vérifie donc le périmètre gelé sur une telle branche.

Options envisagées : (A) une branche de documentation, une PR et une entrée de journal ; (B) faire passer toute correction par une tranche d'outillage, ce qui est lourd pour des corrections de texte.

## Décision
Option A.
1. **Branche et PR.** Un changement de documentation fait hors d'une tranche passe par une branche `docs/<nom>`, puis une PR vers `main`. Comme pour une tranche, Claude crée la branche et committe ; Alexandre pousse la branche, ouvre la PR et la fusionne. Pas de fiche de tranche, pas de porte : la fusion par Alexandre vaut validation.
2. **Journal.** Chaque branche `docs/` ajoute une entrée datée à [[Journal de conception]] : ce qui change, et pourquoi.
3. **Ce qu'une branche `docs/` peut toucher** : le vault `conception/`, `CLAUDE.md` et `libs/*/CLAUDE.md`, et le texte des consignes d'agents (`.claude/agents/*.md`, `.claude/skills/tranche/SKILL.md`) quand il applique une décision déjà prise. Les fichiers de `.claude/` restent déposés par Alexandre (règle 7 de `CLAUDE.md`).
4. **Ce qu'elle ne touche jamais** : le code, les tests, les scénarios, les fichiers CMake, `tools/`, `.github/`, et l'en-tête des définitions d'agents (outils, modèle, blocages). Ces changements passent par une tranche.
5. **Pas de décision cachée.** Une branche `docs/` corrige, précise ou aligne un texte. Elle ne change pas une décision : un changement de décision passe par un ADR, décidé par Alexandre, qui peut être porté par une branche `docs/`.

## Conséquences
- (+) Les corrections de documentation ne bloquent pas, et ne se mêlent pas, au travail d'une tranche.
- (+) Chaque correction laisse une trace : PR et journal.
- (−) Sur une branche `docs/`, le périmètre gelé n'est vérifié par aucun contrôle automatique : la règle tient par la consigne et par la relecture de la PR par Alexandre.

## Liens
[[Méthode de développement]], [[Agents et orchestration]], [[Décisions]].
