# Biome — instructions pour Claude

Simulation d'un biome (flore plastique, faune à comportement émergent), en C++20. Toute la conception est dans `conception/`, un vault Obsidian : point d'entrée `conception/00 Accueil.md`. En cas de doute, la conception fait foi ; si elle est muette ou contradictoire, demander plutôt que deviner.

## Règles non négociables
1. **Spécifier, tester, puis coder.** Pas de code sans spécification validée (porte 1) ni tests validés (porte 2). Celui qui écrit les tests n'écrit pas le code.
2. **Ne jamais modifier un test après le tag `porte2/<tranche>`.** Si un test semble faux, le signaler ; la correction repasse par le rédacteur de tests et la porte 2.
3. **Déterminisme** (ADR-0007) :
   - aléatoire uniquement via `alife::core` (générateur à compteur), jamais `<random>` ;
   - fonctions transcendantes de `alife::core`, jamais `std::sin`, `std::exp`… dans le code de simulation ;
   - jamais de « fast math », jamais de contraction FMA ;
   - le temps de simulation est un entier 64 bits de microsecondes ;
   - aucun parcours de conteneur non ordonné qui influence un résultat.
4. **Briques** : une brique n'inclut que les en-têtes publics des autres (`#include "alife/<brique>/..."`), jamais leur `src/`. Une brique ne dépend que de couches inférieures ou égales, déclarées avant elle dans `libs/CMakeLists.txt`.
5. **Pas d'état global mutable, pas de singleton.** RAII, pas de `new`/`delete` nus.
6. **Langue** : commentaires et documentation en français ; identifiants en français **sans accents** (`Quantite`, `energie`). Chaque fichier source commence par `// SPDX-License-Identifier: MIT`.
7. **Les modifications de `.github/` et de `.claude/` sont préparées par les agents mais appliquées par Alexandre.**

## Commandes
| Action | Linux (Clang) | Windows (MSVC) |
|---|---|---|
| Tout (configurer, compiler, tester) | `cmake --workflow --preset debug` | `cmake --workflow --preset win-debug` |
| Compiler | `cmake --build --preset debug` | `cmake --build --preset win-debug` |
| Tests d'une brique | `ctest --preset debug -R "^core:"` | `ctest --preset win-debug -R "^core:"` |
| Sanitizers | presets `asan`, `tsan` | — |
| Formatage | `clang-format -i <fichiers>` | idem |
| Analyse statique | `clang-tidy -p build/debug <fichiers>` | — |

`VCPKG_ROOT` doit pointer vers une installation de vcpkg.

## Organisation
- `libs/<brique>/` : `include/alife/<brique>/` (public), `src/` (privé), `tests/`, `bench/`, `README.md`, `CLAUDE.md`. Déclaration : `alife_add_brick(<nom> COUCHE <n> DEPENDS ...)`.
- `apps/` : applications. `scenarios/` : scénarios TOML. `tools/` : scripts de contrôle.
- Catalogue des briques et couches : `conception/02 Architecture/Catalogue des briques.md`.
- Palier en cours et ses tranches : `conception/05 Paliers/`.
- Fiches de tranche (spécification, plan de tests, revue…) : `conception/07 Tranches/`.

## Procédure de travail
Une tranche se produit avec le skill `/tranche <identifiant>` (par exemple `/tranche T0.3`), qui enchaîne les agents de `.claude/agents/` :
`architecte` → **porte 1** → `redacteur-tests` → **porte 2** → `implementeur` → `relecteur` → `validateur` (si la tranche change un comportement simulé) → `greffier` → **porte 3**.
Les portes sont des validations d'Alexandre. Aucune ne se saute.

**À chaque porte, et chaque fois qu'Alexandre doit lire quelque chose**, lui donner la liste des fichiers à lire avec leur **chemin exact depuis `biome\`** (par exemple `biome\.claude\agents\architecte.md`). Pour une note du vault, préciser aussi son dossier et son titre tels qu'ils apparaissent dans Obsidian (par exemple `07 Tranches` › `T0.3 - Garde-fous`).

## Git
- Une branche **locale** par tranche : `tranche/T<palier>.<n>-<nom>`. Seule `main` est poussée, et seulement par Alexandre.
- Tag local `porte2/T<palier>.<n>` posé sur le commit des tests quand Alexandre les valide.
- Commits conventionnels en français (`feat(core): …`, `test(spatial): …`, `docs(conception): …`), au nom d'Alexandre (`keller.alexandre0@gmail.com`), avec les lignes de co-auteur Claude.
- Fusion dans `main` en avance rapide après la porte 3, puis suppression de la branche.
- **Ne jamais pousser.**
