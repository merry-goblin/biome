# Biome — Artificial Life

Simulation d'un biome en 2D continu, puis en 3D : une flore plastique et une faune dont le corps et le comportement émergent à la fois de l'**évolution** et d'un **apprentissage neurophysiologique** au cours de la vie (vésicules synaptiques, récepteurs, calcium, neuromodulateurs, astrocytes).

> **Statut : palier 0 (fondations) en cours.** Feuille de route : `conception/05 Paliers/Feuille de route.md`. Toute la conception est dans le dossier [`conception/`](conception/), un vault [Obsidian](https://obsidian.md) : commencer par `00 Accueil.md`.

## Principes
- **C++20**, bibliothèques indépendantes en couches (`libs/`), noyau de simulation sans dépendance graphique.
- **Déterministe** : sur une même machine, même graine aléatoire et même scénario donnent le même résultat, quel que soit le nombre de threads.
- **Tests écrits avant le code**, par un agent distinct de celui qui implémente ; tests de code et tests de simulation (scénarios sur plusieurs graines aléatoires).
- **Progression par paliers**, chacun validé par des critères écrits à l'avance.

## Compiler

### Prérequis
- CMake ≥ 3.25
- **Python ≥ 3.10** (bibliothèque standard seulement) : nécessaire pour configurer le projet avec ses tests, car les tests des garde-fous (`tools/tests/`) sont lancés par ctest avec tous les autres, et pour les scripts de contrôle de `tools/`. Sous Windows, la commande `python` doit fonctionner dans PowerShell et dans Git Bash (installateur python.org, option « Add python.exe to PATH »).
- **Windows** : Visual Studio 2022 (charge de travail « Développement Desktop en C++ »).
- **Linux** : Clang ≥ 17, Ninja, et pour les sanitizers les bibliothèques d'exécution de Clang (`libclang-rt-<version>-dev` sous Ubuntu).
- [vcpkg](https://learn.microsoft.com/vcpkg/), et la variable d'environnement `VCPKG_ROOT` qui pointe vers son dossier :
  ```sh
  git clone https://github.com/microsoft/vcpkg
  ./vcpkg/bootstrap-vcpkg.sh      # ou .\vcpkg\bootstrap-vcpkg.bat sous Windows
  ```
  Les dépendances (Catch2, RapidCheck, toml++) sont installées automatiquement à la première configuration, aux versions fixées par `vcpkg.json`.

### Commandes
| | Windows (MSVC) | Linux (Clang) |
|---|---|---|
| Tout en une fois | `cmake --workflow --preset win-debug` | `cmake --workflow --preset debug` |
| Configurer | `cmake --preset win-debug` | `cmake --preset debug` |
| Compiler | `cmake --build --preset win-debug` | `cmake --build --preset debug` |
| Tester | `ctest --preset win-debug` | `ctest --preset debug` |

Autres configurations : `win-release` ; sous Linux `release`, `asan` (AddressSanitizer + UndefinedBehaviorSanitizer), `tsan` (ThreadSanitizer), `bench` (benchmarks).

Les tests des garde-fous (règles d'architecture, blocages des agents, contrôle de la porte) s'appellent `outils:<nom>` : `ctest --preset debug -R "^outils:"` pour eux seuls, `ctest --preset debug -LE outils` (`win-debug` sous Windows) pour tout le reste, au quotidien. Voir [`tools/README.md`](tools/README.md).

### Lancer un scénario
Un scénario est une expérience écrite dans un fichier. Après compilation (`win-release` sous Windows, `release` sous Linux) :
```sh
build\win-release\apps\headless\Release\biome-headless run scenarios\temoins\reussi.toml   # Windows
build/release/apps/headless/biome-headless run scenarios/temoins/reussi.toml                 # Linux
```
Les résultats vont dans `runs/`. Format : [`scenarios/README.md`](scenarios/README.md) ; options et codes de sortie : [`apps/headless/README.md`](apps/headless/README.md).

## Organisation
| Dossier | Contenu |
|---|---|
| `conception/` | vault de conception (vision, architecture, modèles, méthode, décisions) |
| `libs/` | briques, une bibliothèque par dossier (`include/` public, `src/` privé, `tests/`, `bench/`) |
| `apps/` | applications (exécution sans interface, visualiseur, labo neuro) |
| `scenarios/` | scénarios TOML et critères d'acceptation des paliers |
| `tools/` | scripts de contrôle (règles d'architecture, garde-fous) |
| `cmake/` | modules CMake : options communes, déclaration des briques |

## Licence
MIT, voir [`LICENSE`](LICENSE).
