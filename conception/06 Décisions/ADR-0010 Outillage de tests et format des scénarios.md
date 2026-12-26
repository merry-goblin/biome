---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0010 Outillage de tests et format des scénarios

> [!note] Précisée par [[ADR-0051 Format des scénarios et des verdicts]]
> Le format des scénarios et des verdicts y est fixé ([[T0.12 - Scénarios et app-headless]], porte du 2026-12-25). Et toml++ n'est pas employée « en en-têtes seuls » : vcpkg la construit en bibliothèque compilée, une DLL sous Windows. La décision ne change pas.

## Contexte
Alexandre n'a pas de préférence entre Catch2 et GoogleTest. Il connaît YAML et laisse le choix du format de scénario.

## Décision
- **Catch2 v3** pour les tests N1 à N3, **RapidCheck** pour les propriétés (N2), micro-benchmarks Catch2, et Google Benchmark seulement si nécessaire.
- **TOML** pour les scénarios et les jeux de paramètres, lu avec **toml++** (bibliothèque C++ en en-têtes seuls). Les génomes structurés (règles de développement du cerveau, graphes de morphologie) auront un format adapté aux structures imbriquées (JSON ou binaire versionné), à choisir au palier 6 ([[Audit 2026-12-10]], A25).
- **Graine fixe** pour RapidCheck, posée pour tous les tests (T0.3).

## Pourquoi Catch2 plutôt que GoogleTest
- Les sections et la syntaxe BDD se lisent comme une spécification, ce qui sert directement le rédacteur de tests.
- Générateurs et micro-benchmarks intégrés.
- GoogleTest apporte surtout gMock (les doublures d'objets). L'architecture orientée données en a peu besoin : les briques échangent des structures, pas des objets à simuler.

## Pourquoi TOML plutôt que YAML
- **Pas de pièges d'indentation** : en YAML, un espace en trop change le sens sans erreur.
- **Typage sans surprise** : en YAML 1.1, `no`, `off` ou `NO` (code pays de la Norvège) deviennent des booléens ; `1.10` devient le nombre 1.1.
- Spécification courte, analyseurs simples et fiables.
- La syntaxe ressemble à un fichier INI : quelques minutes suffisent pour la prendre en main.
- Limite : TOML est moins confortable pour les structures très imbriquées. Les scénarios restent plats (sections, listes d'événements et de critères), ce qui convient.

## Conséquences
- Dépendances vcpkg : `catch2`, `rapidcheck`, `tomlplusplus`.
- Le format est documenté dans [[Stratégie de tests]] ; un exemple sert de gabarit.
