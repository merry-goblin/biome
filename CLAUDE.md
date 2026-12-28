# Biome — instructions pour Claude

Simulation d'un biome (flore plastique, faune à comportement émergent), en C++20. Toute la conception est dans `conception/`, un vault Obsidian : point d'entrée `conception/00 Accueil.md`. En cas de doute, la conception fait foi ; si elle est muette ou contradictoire, demander plutôt que deviner.

## Règles non négociables
1. **Spécifier, tester, puis coder.** Pas de code de production sans spécification ni tests validés par Alexandre. Celui qui écrit les tests n'écrit pas le code. Le prototypage se fait dans `sandbox/` (voie d'exploration), jamais dans `libs/`.
2. **Ne jamais modifier un fichier du périmètre gelé après le commit de la porte** (inscrit dans la fiche de tranche ; la CI le vérifie avec `tools/check_porte2.py`, ADR-0041). Périmètre gelé : tests et benchmarks, `scenarios/` (sauf `scenarios/rapports/`), `tools/`, `cmake/`, tout `CMakeLists.txt` et `*.cmake`, `CMakePresets.json`, `vcpkg.json`, `vcpkg-configuration.json`, `.clang-format`, `.clang-tidy`, `.github/`, `.claude/`. Aucun test ne doit disparaître (noms comparés en CI). Seule exception : une tranche d'outillage peut déclarer à la porte, dans `porte2_exceptions` de sa fiche, les fichiers gelés (jamais un test) qu'elle doit modifier. Après la porte, ne pas fusionner `main` dans la branche. Si un test semble faux, le signaler ; la correction repasse par le rédacteur de tests et une nouvelle validation.
3. **Déterminisme sur une même machine** (ADR-0025) :
   - aléatoire uniquement via `alife::core` (générateur à compteur), jamais `<random>` ;
   - jamais de « fast math », jamais de contraction FMA (Debug et Release doivent donner les mêmes résultats ; seule exception, sous Windows : les fonctions mathématiques de la bibliothèque standard, ADR-0043) ;
   - résultat identique quel que soit le nombre de threads ;
   - le temps de simulation est un entier 64 bits de microsecondes ;
   - aucun parcours de conteneur non ordonné qui influence un résultat.
4. **Briques** : une brique n'inclut que les en-têtes publics des autres (`#include "alife/<brique>/..."`), jamais leur `src/`. Une brique ne dépend que de couches inférieures ou égales, déclarées avant elle dans `libs/CMakeLists.txt` (CMake refuse le reste à la configuration, message `ALIFE-…`).
5. **Pas d'état global mutable, pas de singleton.** RAII, pas de `new`/`delete` nus.
6. **Langue** (ADR-0054) : **noms en anglais** dans le code (types, fonctions, variables, fichiers, cibles CMake) et dans les formats (clés des scénarios, colonnes des CSV, métriques, options de commande) ; `PascalCase` pour les types, `snake_case` pour le reste, orthographe américaine. **Textes en français** : commentaires, documentation, messages et rapports affichés, phrases qui nomment les tests, commits. Le C++ et les formats sont en anglais (T0.18) ; `tools/` et CMake attendent T0.19. D'ici là, leurs noms ne changent pas hors de cette tranche, et un nom nouveau est en anglais. Vocabulaire : le Glossaire du vault. Chaque fichier source commence par `// SPDX-License-Identifier: MIT`.
7. **Les modifications de `.github/` et de `.claude/` sont préparées par les agents mais appliquées par Alexandre.**

## Commandes
| Action | Linux (Clang) | Windows (MSVC) |
|---|---|---|
| Tout (configurer, compiler, tester) | `cmake --workflow --preset debug` | `cmake --workflow --preset win-debug` |
| Compiler | `cmake --build --preset debug` | `cmake --build --preset win-debug` |
| Tests d'une brique | `ctest --preset debug -R "^core:"` | `ctest --preset win-debug -R "^core:"` |
| Sanitizers | presets `asan`, `tsan` | — |
| Tests de tous les jours (sans les garde-fous) | `ctest --preset debug -LE outils` | `ctest --preset win-debug -LE outils` |
| Tests des garde-fous seuls | `ctest --preset debug -R "^outils:"` | `ctest --preset win-debug -R "^outils:"` |
| Formatage (corriger) | `clang-format -i <fichiers>` | idem |
| Formatage (vérifier, comme la CI) | `python tools/verifier_style.py format --outil clang-format-18` | — |
| Inclusions interdites | `python tools/verifier_style.py inclusions` | idem |
| Analyse statique | `python tools/verifier_style.py tidy --build build/debug --outil clang-tidy-18` | — |
| Fichiers gelés depuis la porte | `python tools/check_porte2.py fichiers` | idem |
| Campagne sur un ordinateur (ADR-0052, mode d'emploi : `tools/README.md`) | `python tools/campagne.py` | `python tools/campagne.py` |
| Lancer un scénario (après compilation en Release) | `build/release/apps/headless/biome-headless run <scénario.toml>` | `build\win-release\apps\headless\Release\biome-headless run <scénario.toml>` |

Lancer les garde-fous une fois, dans une seule configuration, avant de rendre un travail qui touche `tools/`, `cmake/`, un `CMakeLists.txt`, `CMakePresets.json`, `.github/`, `.claude/` ou `conception/_gabarits/`, et avant chaque porte et chaque PR.

`VCPKG_ROOT` doit pointer vers une installation de vcpkg. Python 3.10 ou plus est nécessaire pour configurer le projet avec ses tests (`BIOME_BUILD_TESTS`). Détail des scripts : `tools/README.md`.

## Organisation
- `libs/<brique>/` : `include/alife/<brique>/` (public), `src/` (privé), `tests/`, `bench/`, `README.md`, `CLAUDE.md`. Déclaration : `alife_add_brick(<nom> COUCHE <n> [DELAI_TESTS <secondes>] DEPENDS ...)` (60 s par test par défaut, ADR-0045).
- `apps/` : applications (`apps/headless` : `biome-headless`, mode d'emploi dans son `README.md`). `scenarios/` : scénarios TOML (format : `scenarios/README.md`). `tools/` : scripts de contrôle.
- Catalogue des briques et couches : `conception/02 Architecture/Catalogue des briques.md`.
- Palier en cours et ses tranches : `conception/05 Paliers/`.
- Fiches de tranche (spécification, plan de tests, revue…) : `conception/07 Tranches/`.

## Procédure de travail
Une tranche se produit avec le skill `/tranche <identifiant>` (par exemple `/tranche T0.3`), qui enchaîne les agents de `.claude/agents/` :
`architecte` → **porte 1** → `redacteur-tests` → **porte 2** → `implementeur` → `relecteur` → `validateur` (si la tranche change un comportement simulé) → `greffier` → **porte 3**.
Les portes sont des validations d'Alexandre. Aucune ne se saute. Leur nombre dépend de la **nature** de la tranche (ADR-0026) : **outillage et fondations**, une seule porte avant l'implémentation (spécification et tests ensemble), puis fusion de la PR ; **modèle**, trois portes ; **exploration**, aucune porte pendant le travail et une décision à la fin, sur une fiche d'expérience (`conception/10 Expériences/`). Alexandre peut répondre aux questions fermées avant la rédaction des tests (« réponses anticipées », notées dans la fiche, sans valeur de porte, confirmées à la porte). Toute consigne transmise à un agent après la spécification est d'abord écrite dans la fiche (rubrique « Consignes transmises »), puis transmise par renvoi.

**Ce qu'on présente à Alexandre est en français, et assez technique pour un développeur** (ADR-0053) : une page de synthèse avec 3 à 5 questions fermées ; si la tranche ajoute ou change un comportement simulé ou un algorithme, la rubrique « Comment ça marche » (pourquoi, règles avec formules et exemple chiffré, ce que le contrôle ne prouve pas, choix faits sans le lui demander, repères dans le code) ; à la porte 2 d'une tranche de modèle, un tableau « critère → ce que vérifie le test ». Lire le code reste facultatif : rien de ce qu'il doit valider ne se trouve seulement dans le code.

**À chaque porte, et chaque fois qu'Alexandre doit lire quelque chose**, lui donner la liste des fichiers à lire avec leur **chemin exact depuis `biome\`** (par exemple `biome\.claude\agents\architecte.md`). Pour une note du vault, préciser aussi son dossier et son titre tels qu'ils apparaissent dans Obsidian (par exemple `07 Tranches` › `T0.3 - Garde-fous`).

## Git
- Une branche par tranche : `tranche/T<palier>.<n>-<nom>` (exploration : `exploration/E<n>-<nom>` ; documentation hors tranche : `docs/<nom>`). `main` est protégée.
- **Toute branche part de `main` récupéré sur GitHub** (`git fetch origin`, puis `main` avancé sur `origin/main`). Une tranche « livrée » peut déjà être fusionnée : l'historique de `main` fait foi, et la première branche ouverte après la fusion inscrit sa porte 3.
- Branche `docs/<nom>` : PR et entrée de journal ; seulement le vault, les `CLAUDE.md`, les `README.md` et le corps des consignes d'agents ; jamais de décision sans ADR. Règles : `conception/06 Décisions/ADR-0044 Changements de documentation hors tranche.md`.
- Le commit des tests validés est inscrit dans la fiche de tranche (`porte2_commit`).
- Commits conventionnels en français (`feat(core): …`, `test(spatial): …`, `docs(conception): …`), au nom d'Alexandre avec son adresse `noreply` GitHub (`git -c user.name=Alexandre -c user.email=merry-goblin@users.noreply.github.com commit …`), avec les lignes de co-auteur Claude.
- **Alexandre pousse la branche, ouvre la PR et la fusionne** : la fusion d'une PR de tranche vaut porte 3. Les agents ne fusionnent jamais dans `main`.
- Les agents ne modifient ni l'index ni l'historique git (pas de `add`, `commit`, `stash`, `checkout`, `switch`, `restore`, `reset`, `rebase`, `merge`, `clean`) : seul l'orchestrateur committe. Ils peuvent lire (`status`, `diff`, `log`).
- **Ne jamais pousser.**
