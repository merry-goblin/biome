---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-15
---
# CMake et CTest : cibles attendues en échec (référence d'outil pour T0.4)

Fiche demandée par le point ouvert QO1 de [[T0.4 - Géométrie, unités, identifiants]] (interface N, points N1 à N8). Elle porte sur des outils : CMake et CTest, Ninja, Clang, MSVC et MSBuild. Toutes les pages ont été consultées le **2026-12-15**.

**Versions couvertes.**
- CMake 3.25 et plus (minimum du projet ; Ubuntu 24.04 fournit 3.28). Documentation lue en version 3.25 quand la page a pu être lue, sinon en version 4.4 (la dernière) ; les écarts entre versions sont signalés. Code source lu à l'étiquette v3.28.5, et sur `master` pour un point.
- Ninja : manuel v1.13.1. La version installée en CI par `apt-get install ninja-build` n'a pas été vérifiée.
- Clang : manuel de la branche 18.x.
- MSVC 19.4x et MSBuild 17 (Visual Studio 2022) : pages Microsoft Learn, avec leur date de mise à jour.

**Ce que le projet utilise réellement** (lu dans `CMakePresets.json`, `.github/workflows/ci.yml`, `cmake/AlifeOptions.cmake`, `cmake/AlifeBrick.cmake`, `tools/tests/`) :
- Linux : générateur Ninja, une seule configuration. `CMAKE_BUILD_TYPE` est posé par chaque preset : `Debug`, `Release`, ou `RelWithDebInfo` pour `asan` et `tsan`. CI : presets `asan`, `tsan`, `release`.
- Windows : générateur `Visual Studio 17 2022`, x64, plusieurs configurations. Les presets de construction et de test fixent la configuration (`Debug` ou `Release`), donc `ctest -C`. CI : `win-release`, runner `windows-2022`.
- `ctest --preset <x>` sans `-j` : ni le CI ni les presets de test (leur bloc `execution` ne contient que `noTestsAction`) ne lancent les tests en parallèle. Le parallélisme ne vient que d'un `-j` local ou de `CTEST_PARALLEL_LEVEL`. *Depuis T0.17 (2026-12-23), ce n'est plus vrai : les presets de test lancent quatre tests à la fois (`jobs`).*
- Couleurs : ni les presets ni le CI ne définissent `CMAKE_COLOR_DIAGNOSTICS` ou `CLICOLOR_FORCE`.
- Options : posées par `add_compile_options` au dossier racine, donc reçues aussi par les cibles créées dans `libs/core`. `-Werror` (Clang) ou `/WX` (MSVC) par défaut (`BIOME_WERROR`).
- Précédent : les tests des garde-fous de T0.3 (`tools/tests/commun.py`, `test_isolement.py`) lancent déjà, depuis ctest, `cmake --build <dossier> --config <conf> [--target <cible>]`, sous Ninja comme sous Visual Studio, sorties capturées, et attendent un échec de compilation. Ils construisent dans leurs propres dossiers (`tools/tests/travail`), pas dans le dossier principal. Ils passent en CI, dont les jobs sont des contrôles obligatoires de `main`.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | CMake, propriété de cible `EXCLUDE_FROM_ALL` (page 4.4) | documentation officielle | https://cmake.org/cmake/help/v4.4/_sources/prop_tgt/EXCLUDE_FROM_ALL.rst.txt |
| S2 | CMake, propriété de cible `EXCLUDE_FROM_DEFAULT_BUILD` (pages 3.25 et 4.4) | documentation officielle | https://cmake.org/cmake/help/v3.25/prop_tgt/EXCLUDE_FROM_DEFAULT_BUILD.html ; https://cmake.org/cmake/help/v4.4/_sources/prop_tgt/EXCLUDE_FROM_DEFAULT_BUILD.rst.txt |
| S3 | `cmake(1)` 3.25.1, sections *Build a Project* et *Run a Script* (manuel de CMake, copie Debian) | documentation officielle | https://manpages.debian.org/bookworm/cmake/cmake.1.en.html |
| S4 | `target_link_libraries` 3.25, dont *Linking Object Libraries* | documentation officielle | https://cmake.org/cmake/help/v3.25/command/target_link_libraries.html |
| S5 | Notes de version de CMake 3.9, générateur Ninja | journal officiel des versions | https://cmake.org/cmake/help/v4.4/_sources/release/3.9.rst.txt |
| S6 | `file(GLOB)` 3.25, option `CONFIGURE_DEPENDS` (source de la documentation, étiquette v3.25.0) | documentation officielle | https://raw.githubusercontent.com/Kitware/CMake/v3.25.0/Help/command/file.rst |
| S7 | `add_test` 3.25 | documentation officielle | https://raw.githubusercontent.com/Kitware/CMake/v3.25.0/Help/command/add_test.rst |
| S8 | `cmake-generator-expressions(7)` 3.25, `$<CONFIG>` | documentation officielle | https://raw.githubusercontent.com/Kitware/CMake/v3.25.0/Help/manual/cmake-generator-expressions.7.rst |
| S9 | `cmake-buildsystem(7)` 3.25, *Build Configurations* | documentation officielle | https://raw.githubusercontent.com/Kitware/CMake/v3.25.0/Help/manual/cmake-buildsystem.7.rst |
| S10 | Variable `CMAKE_BUILD_TYPE` 3.25 | documentation officielle | https://raw.githubusercontent.com/Kitware/CMake/v3.25.0/Help/variable/CMAKE_BUILD_TYPE.rst |
| S11 | Variable `CMAKE_COLOR_DIAGNOSTICS` 3.25 | documentation officielle | https://cmake.org/cmake/help/v3.25/variable/CMAKE_COLOR_DIAGNOSTICS.html |
| S12 | `execute_process` 3.25 | documentation officielle | https://raw.githubusercontent.com/Kitware/CMake/v3.25.0/Help/command/execute_process.rst |
| S13 | Politique CMP0176 (page 4.4) | documentation officielle | https://cmake.org/cmake/help/v4.4/_sources/policy/CMP0176.rst.txt |
| S14 | Propriété de test `RESOURCE_LOCK` (pages 3.25 et 4.4) | documentation officielle | https://cmake.org/cmake/help/v3.25/prop_test/RESOURCE_LOCK.html ; https://cmake.org/cmake/help/v4.4/_sources/prop_test/RESOURCE_LOCK.rst.txt |
| S15 | Propriété de test `TIMEOUT` 3.25 | documentation officielle | https://raw.githubusercontent.com/Kitware/CMake/v3.25.0/Help/prop_test/TIMEOUT.rst |
| S16 | Propriété de test `WILL_FAIL` (pages 3.25, 3.28.5 et 4.4) | documentation officielle | https://cmake.org/cmake/help/v3.25/prop_test/WILL_FAIL.html ; https://raw.githubusercontent.com/Kitware/CMake/v3.28.5/Help/prop_test/WILL_FAIL.rst ; https://cmake.org/cmake/help/v4.4/_sources/prop_test/WILL_FAIL.rst.txt |
| S17 | `ctest(1)` 3.25 (`-C`, `-j`, `-R`, `-L`, `-LE`) | documentation officielle | https://raw.githubusercontent.com/Kitware/CMake/v3.25.0/Help/manual/ctest.1.rst |
| S18 | Code de CMake v3.28.5 : `cmGlobalVisualStudio10Generator.cxx` (`GenerateBuildCommand`), `cmGlobalVisualStudio7Generator.cxx` (`IsPartOfDefaultBuild`), `cmVisualStudio10TargetGenerator.cxx` (`WriteProjectReferences`, type de projet) | code source de l'outil, hors documentation | https://raw.githubusercontent.com/Kitware/CMake/v3.28.5/Source/cmGlobalVisualStudio10Generator.cxx (et fichiers voisins) |
| S19 | Code de CMake : `cmake.cxx` et `cmGlobalGenerator.cxx` (`Build`, v3.28.5 et `master`), `cmGlobalNinjaGenerator.cxx` (v3.28.5) | code source de l'outil, hors documentation | https://raw.githubusercontent.com/Kitware/CMake/v3.28.5/Source/cmGlobalGenerator.cxx (et fichiers voisins) |
| S20 | Code de CTest et kwsys v3.28.5 : `CTest/cmCTestRunTest.cxx` (`EndTest`), `CTest/cmProcess.cxx` (`OnTimeout`), `kwsys/ProcessUNIX.c`, `kwsys/ProcessWin32.c` | code source de l'outil, hors documentation | https://raw.githubusercontent.com/Kitware/CMake/v3.28.5/Source/CTest/cmCTestRunTest.cxx (et fichiers voisins) |
| S21 | Manuel de Ninja v1.13.1 (`.ninja_log`, `.ninja_deps`, sortie des commandes) | documentation officielle | https://ninja-build.org/manual.html |
| S22 | Wiki de Ninja, FAQ, sortie en couleur | **non officiel** (wiki du projet) | https://github.com/ninja-build/ninja/wiki/FAQ |
| S23 | Code de Ninja, `src/line_printer.cc` (branche principale, miroir Fuchsia) | **non officiel** (code source, miroir) | https://fuchsia.googlesource.com/third_party/ninja/+/refs/heads/main/src/line_printer.cc |
| S24 | Liste ninja-build, « Failures when running ninja in parallel » (réponses d'E. Martin et N. Weber, mars 2015) | **non officiel** (forum, mainteneurs) | https://groups.google.com/g/ninja-build/c/4VP7whvWSH8 |
| S25 | Discourse CMake, « How to avoid race for two `cmake --build` in parallel? » (réponse de B. Boeckel, Kitware, 2023-11-19) | **non officiel** (forum) | https://discourse.cmake.org/t/how-to-avoid-race-for-two-cmake-build-in-parallel/9431 |
| S26 | Discourse CMake, « [Suggestion] Alert single-config generator users when they use --config » (réponse de B. King, 2021-03-29) | **non officiel** (forum) | https://discourse.cmake.org/t/suggestion-alert-single-config-generator-users-when-they-use-config/3036 |
| S27 | Clang, *Clang Compiler User's Manual*, branche 18.x, *Formatting of Diagnostics* | documentation officielle | https://github.com/llvm/llvm-project/blob/release/18.x/clang/docs/UsersManual.rst |
| S28 | Clang, test `test/Sema/warn-unused-variables-werror.c` | code source (suite de tests officielle) | https://llvm.googlesource.com/llvm-project/clang/+/refs/heads/main/test/Sema/warn-unused-variables-werror.c |
| S29 | MSVC, option `/diagnostics` (mise à jour 2021-08-03) | documentation officielle | https://learn.microsoft.com/cpp/build/reference/diagnostics-compiler-diagnostic-options |
| S30 | MSVC, option `/FC` (mise à jour 2021-10-29) | documentation officielle | https://learn.microsoft.com/en-us/cpp/build/reference/fc-full-path-of-source-code-file-in-diagnostics |
| S31 | Blog de l'équipe C++ de Microsoft, « C++ compiler diagnostics improvements in VS "15" RC » (2016) | **non officiel** (article de l'éditeur, pas une documentation) | https://devblogs.microsoft.com/cppblog/c-compiler-diagnostics-improvements-in-vs-15-rc/ |
| S32 | MSVC, erreur C2220 (mise à jour 2025-08-22) | documentation officielle | https://learn.microsoft.com/en-us/cpp/error-messages/compiler-errors-1/compiler-error-c2220?view=msvc-170 |
| S33 | MSBuild, « MSBuild and Visual Studio format for diagnostic messages » (Visual Studio 2022 et plus, mise à jour 2024-07-04) | documentation officielle | https://learn.microsoft.com/visualstudio/msbuild/msbuild-diagnostic-format-for-tasks |
| S34 | MSBuild, référence de la ligne de commande (`-maxCpuCount`, `-nodeReuse`, `-terminalLogger` ; mise à jour 2026-05-12) | documentation officielle | https://learn.microsoft.com/visualstudio/msbuild/msbuild-command-line-reference |
| S35 | MSBuild, « Incremental builds » (mise à jour 2026-04-17) | documentation officielle | https://learn.microsoft.com/visualstudio/msbuild/incremental-builds |
| S36 | Code de MSBuild : `ParallelConsoleLogger.cs`, `BaseConsoleLogger.cs` | code source de l'outil, hors documentation | https://source.dot.net/Microsoft.Build/Logging/BaseConsoleLogger.cs.html |
| S37 | Forum developpez.net, « identificateur non déclaré » (2014), sortie d'un Visual Studio en français | **non officiel** (forum) | https://www.developpez.net/forums/d1447171/c-cpp/cpp/identificateur-non-declare/ |

Citations brèves : une par source au plus, le reste est reformulé. Le code source sert pour les points que la documentation ne couvre pas : une réponse qui ne s'appuie que sur lui est au mieux « partiellement vérifiée ». La page 3.25 de `EXCLUDE_FROM_ALL` n'a pas pu être relue (limite du service de lecture, pas du site) : la page 4.4 la remplace.

## 1. Exclusion de la construction par défaut, construction ciblée, dépendance vers `alife_core`

**Réponse.**
- `EXCLUDE_FROM_ALL` retire la cible de la cible « all » de son dossier et de ses ancêtres. S1 : « If excluded, running e.g. make in the containing directory or its ancestors will not build the target by default. » La valeur est la même pour toutes les configurations, sauf avec Ninja Multi-Config (S1).
- **Ninja.** `cmake --build --preset <x>` sans `--target` lance Ninja sans cible. CMake écrit `all` comme cible par défaut du `build.ninja` (S19, commentaire « Make the all target the default. »). La cible exclue n'est pas construite.
- **Visual Studio.** Sans `--target`, `cmake --build` construit le projet `ALL_BUILD.vcxproj`, et non la solution (S18 : `realTargetNames = { "ALL_BUILD" };`). `ALL_BUILD` ne dépend pas des cibles exclues de « all ». La cible n'est pas construite non plus. En CI (`cmake --build --preset win-release`), `EXCLUDE_FROM_ALL` suffit donc.
- **`EXCLUDE_FROM_DEFAULT_BUILD`** ne sert qu'aux générateurs Visual Studio : la cible est retirée de la commande « Build Solution » (« Générer la solution ») (S2).
  - La case « Générer » de la solution ne dépend que de cette propriété, jamais de `EXCLUDE_FROM_ALL` (S18, `IsPartOfDefaultBuild`). Sans elle, générer la solution dans l'IDE, ou lancer MSBuild sur `biome.sln`, compilerait les variantes interdites et échouerait. Elle est donc utile, pour l'IDE.
  - La page 4.4 ajoute que les configurations de solution ignorent les dépendances entre projets (S2 : « Solution build configurations do not take project dependencies into account. »). La page 3.25 ne le dit pas.
  - Avec Ninja, la propriété est sans effet.
- **Construction seule.** `--target <cible>` construit la cible nommée au lieu de la cible par défaut (S3). L'exclusion de « all » ne l'empêche pas.
  - Sous Visual Studio, CMake construit directement le `.vcxproj` de la cible, retrouvé dans la `.sln`, avec `/p:Configuration=<conf>`, `/p:Platform=<plateforme>`, `/p:VisualStudioVersion=…` et `/v:m` (S18). La configuration de la solution, donc `EXCLUDE_FROM_DEFAULT_BUILD`, n'intervient pas.
  - Sans `--config`, la configuration construite vaut `Debug` (S18).
- **Bibliothèque `OBJECT` liée à `alife::core`.** Permis depuis CMake 3.12 : la bibliothèque objet reçoit les exigences d'usage de `alife_core` (dossiers d'en-têtes, C++20) (S4). CMake ajoute une dépendance d'ordre vers la cible liée (S4 : « an ordering dependency will automatically be added in the build system »).
  - Ninja : depuis CMake 3.9, la compilation des objets ne dépend que des commandes et cibles personnalisées des bibliothèques liées, pas de leur édition de liens (S5 : « has loosened the dependencies of object compilation »). L'archive `alife_core` n'est pas nécessaire pour compiler le cas. Ninja ne refait que ce qui est périmé (S21).
  - Visual Studio : chaque dépendance directe devient une `ProjectReference` du projet, le projet de contrôle du système de construction en tête (S18, `WriteProjectReferences` ; son nom `ZERO_CHECK` est une connaissance générale). MSBuild construit ces projets d'abord, en mode incrémental : une cible dont les sorties sont à jour n'est pas exécutée (S35). `alife_core` est donc **vérifiée**, et reconstruite seulement si elle est périmée (sources modifiées sans reconstruction).
  - Une bibliothèque `OBJECT` devient un projet de type `StaticLibrary` sous Visual Studio (S18) ; sans effet ici.
- Précédent : `test_isolement.py` (T0.3) construit déjà des cibles nommées par `--target` sous les deux générateurs, en CI.

**Statut : vérifié** pour l'exclusion (S1, S2, S18, S19) et la construction ciblée (S3, S18). **Partiellement vérifié** : graphe exact de Ninja pour la cible d'un cas (notes de version S5, graphe non inspecté) ; nom `ZERO_CHECK`.

## 2. Lancer `cmake --build` depuis un test ctest

**Réponse.**
- **Ninja n'a pas de verrou.** Le manuel ne parle ni de verrou ni de plusieurs instances simultanées (S21). Il décrit deux fichiers du dossier de construction, mis à jour à chaque exécution : `.ninja_log` (commande de chaque sortie) et `.ninja_deps` (dépendances).
  - Les mainteneurs ont écrit que plusieurs Ninja dans le même dossier ne sont pas pris en charge (S24 : « As Evan said, this isn't supported. »). Effets décrits : constructions en double, avertissements à la lecture de `.ninja_deps` pendant qu'un autre processus l'écrit. Source non officielle, 2015.
  - CMake ne garantit rien non plus pour deux `cmake --build` simultanés sur le même dossier (S25, Kitware : « there is no guarantee CMake provides itself. »). Source non officielle.
- **`RESOURCE_LOCK` suffit entre ces tests.** S14 : « If multiple tests specify the same resource lock, they are guaranteed not to run concurrently. »
  - Sous `ctest -j`, les tests N passent donc un par un. Les autres tests peuvent tourner en même temps ; aucun ne construit dans le dossier principal (les tests des garde-fous construisent dans leurs propres dossiers).
  - Limite : le verrou ne protège pas d'une construction lancée hors de ctest au même moment (terminal, IDE).
  - En CI, ctest tourne sans `-j` : la question ne s'y pose pas. *Depuis T0.17, ce n'est plus vrai : quatre tests à la fois par les presets ; le verrou est donc nécessaire en CI aussi.*
  - Délai et attente : le délai `TIMEOUT` porte sur le processus du test (S15) ; un test qui attend le verrou n'est pas encore lancé. Déduit, pas écrit dans les pages lues.
- **Recherches `CONFIGURE_DEPENDS`.** CMake ajoute à la cible de contrôle du système de construction une nouvelle exécution des recherches marquées, à chaque construction ; si le résultat change, il régénère (S6 : « there is still a cost to perform the check on every rebuild »). Avec Ninja, c'est l'étape « Re-checking globbed directories... » (S19) ; avec Visual Studio, le projet de contrôle. Pour les tests N :
  - chaque test relance ce contrôle : coût faible, une ligne de plus dans la sortie capturée, sans effet sur N5 ;
  - si un fichier a été ajouté ou retiré sous `src/`, `tests/` ou `bench/`, ou un `CMakeLists.txt` modifié, depuis la dernière configuration, le premier test N relance CMake pendant ctest, qui a déjà lu la liste des tests. Un cas ajouté n'apparaît qu'au lancement suivant. Précaution : construire avant `ctest`, comme le font le workflow `debug` et le CI.
- **Nœuds de MSBuild.**
  - CMake n'ajoute `/m` (plusieurs processus) que si un parallélisme est demandé : `--parallel` ou `-j`, ou la variable d'environnement `CMAKE_BUILD_PARALLEL_LEVEL` (S3, S18).
  - Sans `/m`, MSBuild n'utilise qu'un processus (S34 : valeur par défaut 1).
  - Avec `/m`, la réutilisation des nœuds est active par défaut. S34 : « Nodes remain after the build finishes so that subsequent builds can use them (default). »
  - L'effet de nœuds restants sur un test dont la sortie est capturée (attente de la fin des sorties, puis délai dépassé) n'est documenté nulle part : à vérifier. Le précédent T0.3 (MSBuild sans `/m`, sorties capturées, en CI) n'a pas montré de blocage.
- **Arrêt au délai** : ctest tue toute l'arborescence de processus (section 5), donc aussi Ninja, MSBuild et le compilateur.

**Statut : vérifié** pour `RESOURCE_LOCK` (S14), les recherches `CONFIGURE_DEPENDS` (S6, S19), l'absence de `/m` par défaut (S18, S34), la réutilisation des nœuds (S34). **Partiellement vérifié** : absence de verrou dans Ninja (manuel muet, sources non officielles). **À vérifier** : effet de nœuds MSBuild restants sur la capture.

## 3. `$<CONFIG>` dans `add_test`, `--config` avec Ninja

**Réponse.**
- La commande d'`add_test(NAME …)` accepte les expressions génératrices ; la page en donne l'exemple (S7 : `COMMAND testDriver --config $<CONFIG>`).
- **Ninja (une configuration).**
  - La configuration est fixée à la configuration par `CMAKE_BUILD_TYPE` (S9). Sa valeur par défaut est souvent vide (S10 : « The default value is often an empty string, but this is usually not desirable. »).
  - `$<CONFIG>` donne le nom de la configuration (S8) et en garde la casse (S9 : « The $<CONFIG> generator expression also preserves the casing of the configuration. »).
  - Avec les presets du projet : `Debug`, `Release` ou `RelWithDebInfo`.
  - Arbre configuré sans `CMAKE_BUILD_TYPE` : `$<CONFIG>` vide, donc `-D<variable>=` et une variable vide dans le script. Déduit des pages, pas écrit tel quel : à vérifier par essai. Le précédent T0.3 prévoit déjà ce cas (`BIOME_TEST_CONFIGURATION=$<CONFIG>`, `Debug` si vide).
- **Visual Studio (plusieurs configurations).** `$<CONFIG>` est évaluée pour chaque configuration ; ctest choisit par `-C` (S17 : « Choose configuration to test. »). Les presets de test `win-*` fixent la configuration. Sans `-C`, les tests dont la commande dépend de la configuration ne sont pas disponibles : comportement connu, absent des pages lues.
- **`--config` avec Ninja : ignorée, pas refusée.**
  - La documentation dit seulement que l'option choisit la configuration pour les outils à plusieurs configurations (S3). Elle ne dit rien d'un générateur à une configuration.
  - Le code de CMake (v3.28.5 et `master`) transmet la configuration au générateur sans contrôle ni avertissement (S19, `cmGlobalGenerator::Build`). Le générateur Ninja ne s'en sert que pour choisir le fichier `build-<Config>.ninja` de Ninja Multi-Config (S19, `AppendNinjaFileArgument`).
  - Un développeur de CMake a jugé « reasonable to warn » en cas d'écart avec `CMAKE_BUILD_TYPE` (S26, 2021). Aucun avertissement n'a été trouvé dans le code lu.
  - Précédent : les tests de T0.3 passent `--config` sous Ninja en CI, sans erreur.
- Sous Visual Studio, `--config` est indispensable : sans elle, CMake construit `Debug` (S18).

**Statut : vérifié** pour `add_test`, `$<CONFIG>` et Visual Studio (S7, S8, S9, S17, S18). **Partiellement vérifié** : `--config` ignorée sous Ninja (code source et précédent, documentation muette). **À vérifier** : `$<CONFIG>` vide sans `CMAKE_BUILD_TYPE` ; tests non disponibles sans `-C`.

## 4. Forme des lignes de diagnostic capturées

**Clang 18 par Ninja**
- Format par défaut `clang` : `<fichier>:<ligne>:<colonne>: error: <message>`. La colonne est affichée par défaut (`-fshow-column`) (S27 ; exemple de la page : `t.c:3:11: warning: …`). Les formats `msvc` et `vi` ne sont pas choisis par le projet.
- Le fichier est cité tel qu'il est passé au compilateur. CMake passe un chemin complet pour une source hors du dossier de construction (connaissance générale, non vérifiée ici) : le nom est précédé de `/`. Un chemin relatif le serait aussi.
- Ninja tamponne la sortie de chaque commande ; en cas d'échec, il affiche la ligne de commande complète puis la sortie (S21). Cette ligne cite `<cas>.cpp` suivi d'une espace, et `<cas>.cpp.o` : jamais `<cas>.cpp:<n>:<n>:`. La règle N5 l'écarte bien.
- `-Werror` : un avertissement devient un diagnostic de niveau `error` (S28 : test officiel où `-Wunused-variable -Werror` attend `expected-error{{unused}}`). Forme attendue : `<fichier>:<l>:<c>: error: … [-Werror,-W<nom>]` (le crochet est une connaissance générale, à vérifier). Voir les conséquences.
- `fatal error:` (en-tête introuvable, par exemple) contient aussi `error`.
- Couleurs :
  - Clang ne colore par défaut que s'il détecte un terminal (S27 : « defaults to on when a color-capable terminal is detected »). Sous Ninja, la sortie du compilateur est un tube (S22).
  - CMake : `CMAKE_COLOR_DIAGNOSTICS` (depuis 3.24) n'est pas définie par défaut, sauf si la variable d'environnement du même nom l'est. Non définie, aucun drapeau de couleur n'est ajouté ; `ON` ajoute `-fcolor-diagnostics` pour Clang (S11).
  - Ninja retire les séquences de couleur des commandes quand sa propre sortie n'est pas un terminal (S22 : « Ninja itself will detect if it's writing to a terminal and escape color codes from commands if it isn't. »). Exception : `CLICOLOR_FORCE` définie et différente de `0` (S23 : `supports_color_ = clicolor_force && std::string(clicolor_force) != "0";`). La version de Ninja qui a introduit cette exception n'a pas été vérifiée.
  - Sous `execute_process` avec capture, la sortie de Ninja est un tube. Des couleurs n'apparaissent donc que si `CMAKE_COLOR_DIAGNOSTICS` vaut `ON` à la configuration **et** si `CLICOLOR_FORCE` est posée au moment des tests. Ni le projet ni le CI ne le font. La tolérance de N5 couvre ce cas ; l'emplacement exact des séquences reste à vérifier.

**MSVC 19.4x par MSBuild**
- `cl` utilise par défaut `/diagnostics:classic`, qui ne donne que la ligne (S29 : « The /diagnostics:classic option is the default, which reports only the line number where the issue was found. »). `/diagnostics:column` ajoute la colonne.
- Formes : `<fichier>(<ligne>): error C<n>: …` ou `<fichier>(<ligne>,<colonne>): error C<n>: …` (exemple de S31 : `t.cpp(5,32): error C2660: 'f': function does not take 3 arguments`). La valeur par défaut de la propriété MSBuild « Diagnostics Format » des projets Visual Studio 2022 n'a pas été trouvée : les deux formes sont possibles. N5 accepte les deux.
- Chemin : avec `/FC`, chemin complet, avec la casse du système de fichiers depuis Visual Studio 2019 (S30 : « Starting in Visual Studio 2019, /FC uses the same casing as the file system for full paths. ») ; sans `/FC`, le chemin tel qu'il est passé. Le chemin écrit par CMake dans le `.vcxproj` et la présence de `/FC` par défaut sont à vérifier. Les noms des cas sont en minuscules (N1) : la casse ne gêne pas.
- Format canonique de MSBuild : `Origine : Sous-catégorie Catégorie Code : Texte`. L'origine peut être un fichier suivi de `(ligne)`, `(ligne,col)` ou d'autres formes. La catégorie vaut `error` ou `warning`, sans tenir compte de la casse, et n'est jamais traduite (S33 : « category must not be localized »).
  - Un Visual Studio en français écrit donc `error C2065: … identificateur non déclaré` : message traduit, mot `error` en anglais (exemple non officiel S37).
  - Le format autorise une espace avant `:` (exemple de S33 : `C:\dir1\strings.resx(2) : error BC30188`). Le `cl` récent n'en met pas (S31).
- Sortie de MSBuild :
  - CMake demande la verbosité minimale `/v:m` (S18).
  - Le journal console n'aligne et ne coupe les lignes que si la sortie est un écran (S36 : `runningWithCharacterFileType = NativeMethodsShared.IsWindows && ConsoleConfiguration.OutputIsScreen;`). Pas de coupure quand la sortie est capturée.
  - L'affichage « terminal logger » (MSBuild 17.8 et plus) ne s'active en mode `auto` que si la sortie n'est pas redirigée (S34).
  - Couleurs du journal console quand la sortie est redirigée : non vérifié. La tolérance de N5 suffit.
- `/WX` : erreur C2220, « warning treated as error - no object file generated » (S32). Fichier et ligne cités par la ligne C2220 : à vérifier. Voir les conséquences.
- Encodage : sous Windows, `execute_process` décode selon `ENCODING`. `NONE` par défaut d'après la page 3.25 (S12). `UTF-8` par défaut quand la politique CMP0176 vaut `NEW`, à partir de CMake 3.31 (S13 : « The NEW behavior for this policy is to use UTF-8 as the default ENCODING. »). Les accents des messages français peuvent être mal décodés. La règle N5 ne lit que de l'ASCII (nom du cas, chiffres, séparateurs, `error`) : elle n'est pas touchée.

**Capture.** `OUTPUT_VARIABLE` et `ERROR_VARIABLE` de même nom fusionnent les deux flux dans l'ordre (S12 : « If the same variable is named for both pipes their output will be merged in the order produced. »). Ninja et MSBuild écrivent les diagnostics sur leur sortie standard ; les erreurs propres à `cmake --build` (cache introuvable, par exemple) vont sur la sortie d'erreur.

**Statut : vérifié** pour les formats documentés (S27, S29, S33 ; exemple S31), les couleurs avec Clang et Ninja (S11, S22, S23, S27 ; S22 et S23 non officiels), l'absence de coupure de ligne (S36), le mot `error` jamais traduit (S33). **À vérifier** : forme `[-Werror,…]` ; emplacement des séquences de couleur ; chemin, colonne et indentation éventuelle des lignes MSBuild ; ligne citée par C2220.

## 5. `WILL_FAIL` et `TIMEOUT`

**Réponse.**
- **`WILL_FAIL` inverse le verdict, quelle que soit la cause de l'échec.** S16, page 3.25 : « If set to true, this will invert the pass/fail flag of the test. »
  - Le code de CTest l'applique à tout processus terminé normalement : `} else if (success != this->TestProperties->WillFail) {` (S20).
  - Un `cmake --build` qui échoue pour une autre raison (cible inconnue, cache introuvable, outil absent) rend un code non nul : celui de l'outil natif, ou 1 pour une erreur de CMake (S19). Il passerait donc pour un succès.
  - **Confirmé** : le script de verdict est nécessaire.
- Exceptions à l'inversion : un plantage (signal, erreur système) et un délai dépassé restent des échecs, même avec `WILL_FAIL` (S20, branches `Expired` et `Exception` ; S16, page 4.4). La page 3.25 ne le dit pas ; la page 3.28.5 mentionne les plantages.
- **`TIMEOUT`** : nombre de secondes permis. Au-delà, le processus du test est tué et ctest passe au test suivant (S15 : « If it exceeds that the test process will be killed and ctest will move to the next test. »). La propriété l'emporte sur `CTEST_TEST_TIMEOUT` (S15). Le test est marqué `***Timeout` et n'est jamais compté réussi (S20).
- **Ce qui est tué : toute l'arborescence** (S20, `kwsysProcess_KillPID`).
  - Linux : arrêt du processus (`SIGSTOP`), recherche de ses enfants dans `/proc`, arrêt récursif, puis `SIGKILL`.
  - Windows : liste des processus, puis `TerminateProcess` sur le processus et ses descendants. Un descendant dont le parent est déjà terminé n'est pas retrouvé par cette recherche (lecture du code, non essayé).
  - `cmake --build`, Ninja ou MSBuild et le compilateur sont donc arrêtés aussi.
- Sortie perdue : si le script est tué, ce qu'il a capturé n'est pas affiché ; ctest ne montre que `***Timeout`. `execute_process` a son propre `TIMEOUT` : il arrête les processus enfants et met dans `RESULT_VARIABLE` une chaîne qui mentionne « timeout » (S12). Un délai du script plus court que celui du test permet un message clair, avec la sortie partielle.
- `RESULT_VARIABLE` contient un entier, **ou une chaîne** qui décrit une erreur (délai, programme introuvable) (S12).

**Statut : vérifié** (S12, S15, S16, S20). **Partiellement vérifié** : arrêt de l'arborescence sous Windows (code lu, non essayé).

## Points incertains (récapitulatif)
1. **Lignes MSVC sous MSBuild et CMake** : chemin complet ou relatif, colonne présente ou non, indentation éventuelle, suffixe ` [<projet>.vcxproj]`, ligne citée par C2220, mot `error` avec un Visual Studio en français. Essai : sous Windows, après `cmake --build --preset win-debug`, lancer `cmake --build --preset win-debug --target alife_core_nc_energie_plus_longueur` et relever la sortie brute ; si possible sur le PC où Visual Studio est en français.
2. **Clang 18** : forme `[-Werror,-W…]` et place des séquences de couleur. Essai : compiler, avec les options du projet, un fichier qui contient une variable inutilisée ; puis configurer avec `-DCMAKE_COLOR_DIAGNOSTICS=ON`, construire la cible d'un cas avec `CLICOLOR_FORCE=1` et afficher la sortie avec `cat -v`.
3. **`$<CONFIG>` vide** sous Ninja sans `CMAKE_BUILD_TYPE`. Essai : `cmake -S . -B build/essai -G Ninja`, puis lire `build/essai/libs/core/CTestTestfile.cmake` (ou `ctest --test-dir build/essai --show-only=json-v1`).
4. **Graphe Ninja** de la cible d'un cas. Essai : après une construction complète, `cmake --build --preset debug --target alife_core_nc_<cas> -- -n` (simulation) : seuls le contrôle des recherches et l'objet du cas doivent apparaître.
5. **Nœuds MSBuild restants** avec `/m`. Essai : sous Windows, poser `CMAKE_BUILD_PARALLEL_LEVEL=4`, lancer `ctest --preset win-debug -L non_compilation`, mesurer la durée, puis lister les processus `MSBuild.exe` restants. Refaire avec `--parallel 1` dans le script.
6. **Tests sans `-C`** sous Visual Studio : `ctest --test-dir build/win-debug -R non_compilation` devrait les dire non disponibles. Sans effet avec les presets.
7. **Arrêt au délai sous Windows** d'un descendant orphelin : faible enjeu.
8. **`/WX-` après `/WX`** (si le remède 1 ci-dessous est retenu) : vérifier que la dernière option l'emporte, et relever l'éventuel avertissement de ligne de commande D9025.

## Conséquences pour la fiche T0.4
Sans modifier la fiche ; à reprendre par l'architecte ou le rédacteur de tests avant la porte.

**Aucune hypothèse explicite de N1 à N8 n'est infirmée.** Un point contredit pourtant l'intention de N5 ; il vient en premier.

**Trou du verdict N5 : avertissements promus en erreurs**
- Avec `-Werror` ou `/WX`, un **avertissement** situé dans `<cas>.cpp` produit une ligne d'erreur située dans le fichier. Clang lui donne le niveau `error` (S28) ; MSVC ajoute C2220 (S32).
- Une variante interdite qui **compile**, mais avec un avertissement, serait donc jugée « ne compile pas » : faux succès. Exemple : si une conversion implicite était ajoutée un jour à `Quantite`, NC5 ou NC6 pourraient ne lever qu'un avertissement de conversion (`-Wconversion`, `-Wdouble-promotion`, C4244).
- Deux remèdes, au choix du rédacteur :
  1. compiler les cibles `alife_core_nc_<cas>` sans promotion des avertissements : `-Wno-error` (Clang) ou `/WX-` (MSVC), ajoutés par `target_compile_options` après les options du dossier. Seules les vraies erreurs comptent alors. Priorité de `/WX-` à vérifier (point incertain 8).
  2. ignorer dans le verdict les lignes qui contiennent `-Werror` (Clang) ou `C2220` (MSVC).
  Le remède 1 garde un verdict simple, qui ne dépend pas du texte des messages.
- Limite voisine, hors outils : le verdict détecte « une erreur dans le fichier », pas « l'erreur voulue ». Une faute de frappe dans l'expression interdite (nom non déclaré) ferait aussi réussir le test. N2 (une seule expression diffère du témoin) la rend peu probable ; la relecture doit le vérifier.

**Confirmé**
- N4 : `EXCLUDE_FROM_ALL` exclut la cible de `cmake --build --preset <x>` sous les deux générateurs. `EXCLUDE_FROM_DEFAULT_BUILD` sert à « Générer la solution » dans l'IDE (et à MSBuild lancé sur la `.sln`) ; sans effet sous Ninja. Garder les deux.
- N4 : bibliothèque `OBJECT` liée à `alife::core` : permise (CMake 3.12 et plus). `alife_core` est vérifiée et reconstruite seulement si elle est périmée (Visual Studio) ; elle n'est pas nécessaire à la compilation du cas (Ninja).
- N4 : `RESOURCE_LOCK` commun : sérialise bien ces tests sous `ctest -j`. Nuance au texte « une seule construction à la fois dans le dossier » : vrai entre tests ctest seulement, pas contre une construction lancée ailleurs au même moment.
- N4 : `"${CMAKE_COMMAND}" -D… -P` : les `-D` doivent précéder `-P` (S3) ; l'ordre prévu est le bon.
- N4 : `$<CONFIG>` dans la commande du test : valide (S7) ; vide possible sous Ninja sans `CMAKE_BUILD_TYPE` (point incertain 3).
- N4 : pas de `WILL_FAIL` : justifié (section 5).
- N4 : `TIMEOUT 300` : le test échoue en `***Timeout` et toute l'arborescence est tuée.
- N4 : les résultats de `file(GLOB)` sont déjà triés depuis CMake 3.6 (S6) ; un tri explicite est sans effet, et sans danger.
- N5 : `--config` seulement si la configuration n'est pas vide : correct. Sous Ninja, une valeur non vide (`Debug`…) est transmise et ignorée sans erreur. Sous Visual Studio, elle est nécessaire (sinon `Debug`).
- N5 : positions `:<l>:<c>:` (Clang) et `(<l>)` ou `(<l>,<c>)` puis `:` (MSVC) : conformes aux formats documentés. La ligne de commande affichée par Ninja ne satisfait pas la règle.
- N5 : tolérance aux séquences de couleur : suffisante ; en pratique, aucune couleur en CI.
- N8 : `-R "^core:"` et `-LE non_compilation` : conformes à `ctest(1)` (S17). `-LE` prend une expression régulière : tout libellé qui contient `non_compilation` est écarté.

**À compléter dans le script, sans changer le verdict**
- Capturer les deux flux dans la **même** variable (fusion dans l'ordre, S12).
- Traiter un `RESULT_VARIABLE` non entier (délai, programme introuvable) comme un échec du test, avec la sortie, et non comme un « code non nul » à examiner.
- Donner à `execute_process` un `TIMEOUT` plus court que la propriété du test (par exemple 240 s pour 300 s) : message clair et sortie partielle au lieu d'un simple `***Timeout`.
- Tolérer une espace avant `:` après la position MSVC (format canonique, S33), et des espaces en début de ligne avant un nom de fichier nu, tant que le point incertain 1 n'est pas tranché.
- Envisager `--parallel 1` dans la commande `cmake --build` : un seul fichier à compiler. Cela neutralise une variable `CMAKE_BUILD_PARALLEL_LEVEL` du poste, donc `/m` à plusieurs processus et les nœuds MSBuild restants ; sous Ninja, cela donne `-j 1`. À confirmer par l'essai 5. L'option `-nodeReuse:false` serait propre à MSBuild : passée après `--`, Ninja la prendrait pour une cible.
- Construire avant `ctest` (déjà le cas du workflow `debug` et du CI) ; sinon le premier test N peut relancer CMake.
