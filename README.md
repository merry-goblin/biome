# Biome — Artificial Life

Simulation d'un biome en 2D continu, puis en 3D : une flore plastique et une faune dont le corps et le comportement émergent à la fois de l'**évolution** et d'un **apprentissage neurophysiologique** au cours de la vie (vésicules synaptiques, récepteurs, calcium, neuromodulateurs, astrocytes).

> **Statut : palier 0 (fondations) accepté.** Avant le palier 1, les noms passent du français à l'anglais : c'est fait pour le C++ et les formats de fichiers, les scripts de `tools/` et CMake restent à faire (commentaires et documentation restent en français). Feuille de route : `conception/05 Paliers/Feuille de route.md`. Toute la conception est dans le dossier [`conception/`](conception/), un vault [Obsidian](https://obsidian.md) : commencer par `00 Accueil.md`.

## Principes
- **C++20**, bibliothèques indépendantes en couches (`libs/`), noyau de simulation sans dépendance graphique.
- **Déterministe** : sur une même machine, même graine aléatoire et même scénario donnent le même résultat, quel que soit le nombre de threads.
- **Tests écrits avant le code**, par un agent distinct de celui qui implémente ; tests de code et tests de simulation (scénarios sur plusieurs graines aléatoires).
- **Progression par paliers**, chacun validé par des critères écrits à l'avance.

## Compiler

### Prérequis
- CMake ≥ 3.25
- **Python ≥ 3.10** (bibliothèque standard seulement) : nécessaire pour configurer le projet avec ses tests, car les tests des garde-fous (`tools/tests/`) sont lancés par ctest avec tous les autres, et pour les scripts de contrôle de `tools/`. Sous Windows, la commande `python` doit fonctionner dans PowerShell et dans Git Bash (installateur python.org, option « Add python.exe to PATH »).
- **Windows** : Visual Studio 2022 ou 2026 (charge de travail « Développement Desktop en C++ »). Pas à pas : « Préparer un ordinateur Windows », plus bas.
- **Linux** : Clang ≥ 17, Ninja, et pour les sanitizers les bibliothèques d'exécution de Clang (`libclang-rt-<version>-dev` sous Ubuntu).
- [vcpkg](https://learn.microsoft.com/vcpkg/), et la variable d'environnement `VCPKG_ROOT` qui pointe vers son dossier :
  ```sh
  git clone https://github.com/microsoft/vcpkg
  ./vcpkg/bootstrap-vcpkg.sh      # ou .\vcpkg\bootstrap-vcpkg.bat sous Windows
  ```
  Un clone entier, sans `--depth`. Les dépendances (Catch2, RapidCheck, toml++) sont installées automatiquement à la première configuration, aux versions fixées par `vcpkg.json`.

### Commandes
| | Windows (MSVC) | Linux (Clang) |
|---|---|---|
| Tout en une fois | `cmake --workflow --preset win-debug` | `cmake --workflow --preset debug` |
| Configurer | `cmake --preset win-debug` | `cmake --preset debug` |
| Compiler | `cmake --build --preset win-debug` | `cmake --build --preset debug` |
| Tester | `ctest --preset win-debug` | `ctest --preset debug` |

Autres configurations : `win-release` ; sous Linux `release`, `asan` (AddressSanitizer + UndefinedBehaviorSanitizer), `tsan` (ThreadSanitizer), `bench` (benchmarks).

Les tests des garde-fous (règles d'architecture, blocages des agents, contrôle de la porte) s'appellent `outils:<nom>` : `ctest --preset debug -R "^outils:"` pour eux seuls, `ctest --preset debug -LE tools` (`win-debug` sous Windows) pour tout le reste, au quotidien. Voir [`tools/README.md`](tools/README.md).

**Avec Visual Studio 2026**, les presets `win-debug` et `win-release`, écrits pour la version 2022 comme la CI, demandent une option de plus à la configuration (CMake 4.2 ou plus) ; compiler et tester ne changent pas :
```sh
cmake --preset win-debug -G "Visual Studio 18 2026" --fresh
```
« Tout en une fois » (`cmake --workflow`) ne marche pas avec la version 2026 : cette commande n'accepte pas l'option. Lancer les trois étapes l'une après l'autre.

### Préparer un ordinateur Windows
Une fois par ordinateur, dans PowerShell ou dans Git Bash : les commandes ci-dessous s'écrivent de la même façon dans les deux. Suivies en entier les 26 et 27 décembre 2026, dans Git Bash, avec Visual Studio 2026 déjà installé ; la ligne qui installe Visual Studio n'a pas encore été essayée.

**Dans Git Bash**, un chemin s'écrit avec des `/` (`C:/dev/vcpkg`) ou entre apostrophes (`'C:\dev\vcpkg'`) : sans cela, les `\` disparaissent.

1. **Vérifier ce qui est déjà là, et n'installer que ce qui manque.**
   ```sh
   git --version
   python --version
   cmake --version
   ```
   Il faut Python 3.10 ou plus, et CMake 3.25 ou plus (4.2 ou plus avec Visual Studio 2026). Pour Visual Studio, ouvrir *Visual Studio Installer* : si la version 2022 ou 2026 y figure, cliquer sur *Modifier* et vérifier que « Développement Desktop en C++ » est coché.

   Lancer **seulement** la ligne de l'outil absent :

   | Outil absent | Commande |
   |---|---|
   | git | `winget install --id Git.Git -e` |
   | Python | `winget install --id Python.Python.3.13 -e` |
   | CMake | `winget install --id Kitware.CMake -e` |
   | Visual Studio, **ni 2022 ni 2026** | `winget install --id Microsoft.VisualStudio.Community -v 18.13.2 -e --override "--passive --wait --norestart --add Microsoft.VisualStudio.Workload.NativeDesktop --includeRecommended"` |

   - Pour un outil déjà installé, `winget install` tente une mise à jour, inutile ici et qui peut échouer.
   - La ligne de Visual Studio installe la version 2026 (18.13.2) avec le C++. Garder le numéro : sans lui, `winget` pourrait un jour installer une version plus récente, que le projet n'a pas essayée.
   - **Ne pas ajouter Visual Studio 2022 à côté de 2026** : vcpkg compilerait les dépendances avec 2026 et le projet serait compilé avec 2022, ce qui peut faire échouer l'édition de liens.

   Après une installation, fermer le terminal et en ouvrir un autre.
2. Dans le dossier `biome`, installer vcpkg à la version que le projet demande :
   ```sh
   git clone https://github.com/microsoft/vcpkg C:/dev/vcpkg
   git -C C:/dev/vcpkg checkout $(python -c "import json; print(json.load(open('vcpkg.json', encoding='utf-8'))['builtin-baseline'], end='')")
   C:/dev/vcpkg/bootstrap-vcpkg.bat -disableMetrics
   setx VCPKG_ROOT 'C:\dev\vcpkg'
   ```
   Fermer le terminal, en ouvrir un autre : `setx` n'agit que dans les fenêtres ouvertes ensuite. Pour le terminal de VS Code, fermer VS Code en entier.
3. Vérifier. D'abord configurer, avec **la ligne de son Visual Studio et elle seule** (la seconde efface ce que la première a préparé). La première fois, vcpkg compile aussi les dépendances, ce qui est bien plus long.

   | Visual Studio | Commande |
   |---|---|
   | 2022 | `cmake --preset win-release` |
   | 2026 | `cmake --preset win-release -G "Visual Studio 18 2026" --fresh` |

   Puis compiler et tester :
   ```sh
   cmake --build --preset win-release
   ctest --preset win-release -LE tools
   ```
   Ensuite, pour mesurer l'ordinateur : `python tools/campaign.py`. Mode d'emploi : « Mesurer un ordinateur », plus bas.

Détails et pièges : `conception/08 Références/Compiler sous Windows avec Visual Studio 2026.md`.

### Lancer un scénario
Un scénario est une expérience écrite dans un fichier. Après compilation (`win-release` sous Windows, `release` sous Linux) :
```sh
build/win-release/apps/headless/Release/biome-headless run scenarios/selfcheck/pass.toml   # Windows
build/release/apps/headless/biome-headless run scenarios/selfcheck/pass.toml               # Linux
```
Les résultats vont dans `runs/`. Format : [`scenarios/README.md`](scenarios/README.md) ; options et codes de sortie : [`apps/headless/README.md`](apps/headless/README.md).

### Regarder un monde
Le visualiseur `biome-viewer` est facultatif et éteint par défaut : il demande SDL3, Dear ImGui et ImPlot, que vcpkg compile la première fois. Il s'allume à la configuration, avec `-DBIOME_BUILD_VIEWER=ON`. Dans Git Bash, avec Visual Studio 2026 :
```sh
cmake --preset win-release -G "Visual Studio 18 2026" --fresh -DBIOME_BUILD_VIEWER=ON
cmake --build --preset win-release
build/win-release/apps/viewer/Release/biome-viewer
```
Avec Visual Studio 2022 : la première ligne sans `-G "Visual Studio 18 2026"`. Le réglage reste dans le dossier de compilation ; `-DBIOME_BUILD_VIEWER=OFF` l'éteint. Sous Linux, le programme se compile et dessine dans un fichier, mais n'ouvre pas de fenêtre.

Commandes au clavier et à la souris, mesure de fluidité, codes de sortie : [`apps/viewer/README.md`](apps/viewer/README.md).

### Mesurer un ordinateur
`python tools/campaign.py` compile, lance tous les scénarios de palier, chronomètre une grosse simulation avec un nombre croissant de threads, et écrit un rapport sous `runs/campaigns/`. Mode d'emploi : [`tools/README.md`](tools/README.md).

Jusqu'à la fin de la campagne, ne pas toucher au dépôt : ni fichier enregistré, ni commit. Lancer une seule campagne à la fois. Un arrêt brutal peut laisser un fichier `history.csv.<date>.tmp` dans `runs/campaigns/` : il peut être supprimé.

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
