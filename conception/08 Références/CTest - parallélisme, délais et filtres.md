---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-23
---
# CTest : parallélisme, délais et filtres (référence d'outil pour T0.17)

Fiche demandée pour [[T0.17 - Durée des tests]] (but de la tranche : [[Palier 0 - Fondations#T0.17 Durée des tests]]). Elle porte sur des outils. Pages consultées le **2026-12-23** ; le service de lecture en a servi plusieurs depuis des copies du 9 au 22 décembre 2026.

Déjà établi ailleurs, non repris ici :
- [[CMake et CTest - cibles attendues en échec]] : `RESOURCE_LOCK` entre tests, arrêt de l'arborescence au délai (code lu), `WILL_FAIL`, `/m` absent par défaut avec Visual Studio ;
- [[Catch2, CMake et MSVC - questions de T0.15]] : découverte et `EXTRA_ARGS` de `catch_discover_tests`.

**Versions**
- **Essais** : CMake et CTest 3.28.3, Catch2 3.4.0, Ninja 1.11.1, Clang 18, Linux, **2 processeurs**, 7 Go de mémoire. **Aucun essai sous Windows, ni avec CMake 3.29 ou plus.**
- **CI** : CMake 3.31.6 sur les deux images (question 6), Catch2 3.16.1 (vcpkg).
- **Documentation** : manuels locaux 3.28.3, pages publiées 4.5 ; code lu à l'étiquette `v3.28.3` ou `v3.31.6`.

## L'essentiel
1. Avec le schéma 6, **aucune valeur de `execution.jobs` ne veut dire « autant que de processeurs »**. Un nombre fixe est la seule forme qui agit pareil de CMake 3.25 à aujourd'hui.
2. **Le projet n'a pas de délai par défaut de 1500 s.** Ce délai vient de `include(CTest)`, que le projet n'appelle pas : 164 tests sur 208 n'ont aujourd'hui aucune limite.
3. **Plusieurs `-LE` se combinent en ET.** Si un preset exclut `outils`, ajouter `-LE autre` sur la ligne de commande **fait revenir** les tests `outils`.
4. En local sur 2 processeurs, `-j2` fait passer la suite de 69 s à 34-37 s, sans échec ; sans les tests `outils`, elle dure 4,5 s.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | `ctest(1)`, page 3.28 et page 4.5.2 (`-j`, `--timeout`, `-L`, `-LE`, `--no-tests`, *Label Matching*, réglage `TimeOut`) ; lues en partie, complétées par `cmake --help-manual ctest` 3.28.3 | documentation officielle | https://cmake.org/cmake/help/v3.28/manual/ctest.1.html ; https://cmake.org/cmake/help/latest/manual/ctest.1.html |
| S2 | `cmake-presets(7)` 4.5, *Test Preset* et table des versions du schéma | documentation officielle | https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html |
| S3 | Variable d'environnement `CTEST_PARALLEL_LEVEL` 4.5 | documentation officielle | https://cmake.org/cmake/help/latest/envvar/CTEST_PARALLEL_LEVEL.html |
| S4 | Propriétés `COST`, `PROCESSORS`, `RUN_SERIAL`, `RESOURCE_LOCK`, `TIMEOUT`, `TIMEOUT_SIGNAL_NAME`, `TIMEOUT_SIGNAL_GRACE_PERIOD`, variable `CTEST_TEST_TIMEOUT` : `cmake --help-property` et `--help-variable` 3.28.3 ; page `TIMEOUT` 4.5 | documentation officielle | https://cmake.org/cmake/help/latest/prop_test/TIMEOUT.html |
| S5 | `Modules/CTest.cmake` et `DartConfiguration.tcl.in` installés avec CMake 3.28.3 (`DART_TESTING_TIMEOUT`) | code source officiel | fichiers de `/usr/share/cmake-3.28/Modules/` |
| S6 | `Source/cmCTest.cxx` v3.28.3 (lecture des options et du preset) | code source officiel | https://raw.githubusercontent.com/Kitware/CMake/v3.28.3/Source/cmCTest.cxx |
| S7 | `Source/CTest/cmCTestMultiProcessHandler.cxx` v3.31.6 (niveau par défaut, ordre, verrous) | code source officiel | https://raw.githubusercontent.com/Kitware/CMake/v3.31.6/Source/CTest/cmCTestMultiProcessHandler.cxx |
| S8 | `Source/CTest/cmCTestRunTest.cxx` v3.31.6 (calcul du délai) | code source officiel | https://raw.githubusercontent.com/Kitware/CMake/v3.31.6/Source/CTest/cmCTestRunTest.cxx |
| S9 | Catch2 v3.16.1, `extras/Catch.cmake` et `extras/CatchAddTests.cmake` ; Catch2 3.4.0 installé | code source officiel | https://github.com/catchorg/Catch2/tree/v3.16.1/extras |
| S10 | GitHub Docs, *GitHub-hosted runners* | documentation officielle | https://docs.github.com/en/actions/reference/runners/github-hosted-runners |
| S11 | `actions/runner-images`, logiciels des images Ubuntu 24.04 (20261129.29.1) et Windows 2022 (20261129.381.1) ; branche `main`, donc non figée | documentation officielle | https://github.com/actions/runner-images/tree/main/images |
| S12 | Microsoft Learn, « Fix intermittent build failures » (mise à jour 2024-03-11) | documentation officielle | https://learn.microsoft.com/en-us/visualstudio/msbuild/fix-intermittent-build-failures?view=vs-2022 |
| S13 | Microsoft Learn, option `/FS` (mise à jour 2021-08-03) | documentation officielle | https://learn.microsoft.com/en-us/cpp/build/reference/fs-force-synchronous-pdb-writes |
| S14 | Blog MSBuild, « Node reuse in MultiProc MSBuild » (2007-04-16) | article de l'éditeur, ancien | https://learn.microsoft.com/en-nz/archive/blogs/msbuild/node-reuse-in-multiproc-msbuild |
| S15 | Jenkins, JENKINS-9104 (`mspdbsrv.exe` arrêté, erreur C1090) | **non officiel** (rapport d'utilisateur) | https://issues.jenkins.io/browse/JENKINS-9104 |
| S16 | Clang, *ThreadSanitizer* et *AddressSanitizer* (version en développement) | documentation officielle | https://clang.llvm.org/docs/ThreadSanitizer.html ; https://clang.llvm.org/docs/AddressSanitizer.html |

**Non lus** : la page en ligne de `COST` (service de lecture limité ; texte local 3.28.3 utilisé) ; `cmProcess.cxx` 3.31.6 ; toute page de Microsoft sur le partage de `mspdbsrv.exe` entre constructions. La page de MSBuild Server a été lue : elle ne concerne que la commande `dotnet`.

## 1. Parallélisme : formes et priorités
**Formes**

| Forme | CMake 3.25 à 3.28 | CMake 3.29 et plus |
|---|---|---|
| rien | 1 | 1 |
| `-j N`, `CTEST_PARALLEL_LEVEL=N` | N | N |
| `-j` sans nombre | accepté, **vaut 1** (essai 3.28.3) | nombre de processeurs, au moins 2 (S1, S7) |
| `CTEST_PARALLEL_LEVEL` définie mais vide | 1 (S3, essai) | valeur par défaut choisie par CTest (S3) |
| `-j 0`, `CTEST_PARALLEL_LEVEL=0` | 1 (S3, essai) | **sans limite** (S1, S3) |
| preset, `execution.jobs: N` | N | N |
| preset, `execution.jobs: 0` | 1 (essai) | **sans limite** (S2) |
| preset, `execution.jobs: ""` | refusé (schéma 11) | CMake 4.3 et schéma 11 : comme `-j` sans nombre (S2) |

- `execution.jobs` est un entier facultatif ; absent, il ne change rien : la variable s'applique, sinon 1 (S2, essai).
- **Priorité** : ligne de commande, puis `execution.jobs`, puis `CTEST_PARALLEL_LEVEL`, puis 1 (S3, S6). Essais : preset 3 et `-j 2` donnent 2 ; preset 3 et variable 5 donnent 3 ; variable 4 et `-j 2` donnent 2.
- `cmake --workflow` suit `execution.jobs` du preset de test (essai : 3 tests simultanés).

**« Autant que de processeurs » avec le schéma 6** : trois voies, aucune parfaite.
- **Nombre fixe** (`"execution": {"jobs": 4}`) : même effet partout, `-j` reste prioritaire. Sur une machine à 2 processeurs, aucun surcoût net mesuré (question 2).
- **Variable vide dans le preset** (`"environment": {"CTEST_PARALLEL_LEVEL": ""}`) : autant que de processeurs à partir de 3.29 (S3), séquentiel avant. La variable est **héritée par les tests**, donc par les `ctest` que lancent les tests `outils` ; `execution.jobs` et `-j` ne le sont pas (essai).
- **`-j` sans nombre dans `ci.yml`** : autant que de processeurs en CI (3.31.6), sans effet en local avec 3.28.

**Statut : vérifié** (documentation, code, essais 3.28.3). Colonne « 3.29 et plus » : documentation et code, pas d'essai.

## 2. Ordre et poids
- **Ordre en parallèle** : d'abord les tests en échec au passage précédent, puis par coût décroissant (S7).
- **Coût** : propriété `COST` si elle est posée ; sinon moyenne des durées passées, lue dans `Testing/Temporary/CTestCostData.txt` ; sinon 0 (S4, S7). Sans ce fichier, l'ordre est celui de la déclaration : c'est **le cas de chaque passage de CI** (dossier de construction neuf). À `-j1`, le fichier est ignoré, mais `COST` agit encore (essai).
- **`PROCESSORS n`** : le test occupe `n` places. Une valeur supérieure au niveau est ramenée au niveau : le test passe seul, il n'est pas refusé (S7, essai).
- **`RUN_SERIAL`** : attend que rien ne tourne, puis passe seul (S4, essai).
- **`RESOURCE_LOCK`** : ne bloque que les tests qui portent le même verrou ; les autres continuent (S4, essai).

**Mesures** (208 tests, tous réussis à chaque passage)

| Preset | `-j1` | `-j2` | `-j4` | sans `outils`, `-j1` |
|---|---|---|---|---|
| `release` | 68,8 et 69,5 s | 36,8 s ; 33,8 s avec fichier de coût | 39,8 s ; 32,4 à 37,5 s avec fichier de coût (trois passages) | 4,5 s |
| `asan` | 66,0 s | 39,4 s | non mesuré | 8,5 s |
| `tsan` | 66,4 s | 37,8 s | non mesuré | 7,2 s |

- `outils:porte_fichiers` dure 17,6 s sur 63,6 s de tests `outils`, soit 28 %. **À 4 processeurs, il borne à lui seul la durée de la suite.** Estimation pour la CI Linux (33,7 s de tests `outils` en séquence) : pas moins de 9 à 10 s. Durée par test sous Windows : inconnue.
- Les 33 tests `outils` ont aussi passé trois fois de suite à `-j4` (`debug`). Chaque module écrit dans son propre sous-dossier de `travail/`. Seul `outils:porte_tests` touchait alors au dossier principal (`ctest --show-only`). Correction à la clôture de T0.17 : ce n'est pas une simple lecture. `ctest --show-only`, lancé par `outils:porte_tests` et `outils:durees` dans la construction en cours, réécrit `Testing/Temporary/LastTest.log` ; le verdict n'est pas touché, mais ce journal est inutilisable après un passage complet.

**Statut : vérifié** (sous Linux).

## 3. Délais
- **Priorité** : propriété `TIMEOUT`, puis `--timeout`, puis `execution.timeout` du preset (entier, en secondes), puis le réglage `TimeOut` (S1, S2, S6, S8, essais). `--timeout` ne raccourcit donc **pas** un test qui a sa propriété. Essai : propriété 10 et `--timeout 1`, le test de 2 s réussit.
- **`TIMEOUT 0`** : pas de limite, même avec `--timeout` (S4, essai).
- **Valeur par défaut** : le réglage `TimeOut` vaut 1500 s **seulement si le projet appelle `include(CTest)`** (variable de cache `DART_TESTING_TIMEOUT`, S5). Le projet n'appelle que `enable_testing()`. `ctest -V` affiche alors un délai calculé de 10 000 000 s : aucune limite réelle (essai dans `build/release`).
- `CTEST_TEST_TIMEOUT` et `DART_TESTING_TIMEOUT` posées dans l'environnement n'ont aucun effet (essai) : la première est une variable de script `ctest -S` (S4), la seconde une variable de cache.
- **Attente** : le délai ne compte que l'exécution. Essai : `TIMEOUT 1`, trois tests de 0,5 s sous le même verrou ; le troisième démarre après 1,1 s et réussit.
- **Ce qui est tué, Linux** (essai) : le processus et ses descendants, même dans une autre session. **Un descendant orphelin** (parent déjà terminé) **survit**. Un test terminé dont un descendant garde la sortie ouverte est compté `***Timeout`.
- **Windows** : code lu seulement, voir [[CMake et CTest - cibles attendues en échec]], section 5. `TIMEOUT_SIGNAL_NAME` (3.27) n'y existe pas (S4).
- **`catch_discover_tests(... PROPERTIES ... TIMEOUT n)`** avec `PRE_TEST` : la propriété est posée sur chaque cas (S9 ; essai avec Catch2 3.4.0, cas de 3 s arrêté à 1 s). Elle se lit dans `ctest --show-only=json-v1` ; `execution.timeout` n'y figure pas.
- **Pas de délai de découverte** : `catch_discover_tests` n'a pas d'équivalent de `DISCOVERY_TIMEOUT`, et la liste est demandée sans limite de temps, en 3.4.0 comme en 3.16.1 (S9). Essai : une liste qui dure 8 s retient ctest 8 s, malgré `TIMEOUT 1`. Un blocage à cet endroit n'est arrêté que par le délai du job.

**Durées observées, pour choisir les délais** (Linux, 2 processeurs) : cas de `core` 0,32 s au plus ; essais de compilation 0,76 s au plus ; tests `outils` 18,7 s au plus à `-j1`, **37,4 s à `-j4`** (le même test, `outils:porte_fichiers`). Une machine surchargée double donc la durée d'un test : un délai se choisit avec une large marge. Sous Windows, on ne connaît que les totaux de la fiche de palier : 184,7 s pour les 33 tests `outils`.

**Statut : vérifié** pour Linux. **Partiellement vérifié** pour l'arrêt des descendants sous Windows.

## 4. Filtres par étiquette
- `-L` garde, `-LE` retire. Un test sans étiquette n'est jamais gardé par `-L` ni retiré par `-LE` (S1).
- **Plusieurs options du même type se combinent en ET** : un test n'est retiré que si **chaque** expression `-LE` correspond à l'une de ses étiquettes (S1). Pour un OU : `-LE "outils|autre"`.
- `filter.exclude.label` et `filter.include.label` du preset équivalent à `-LE` et `-L` (S2) et **s'ajoutent** à ceux de la ligne de commande, sans être remplacés (S6). Essais, avec un preset qui exclut `outils` :
  - `-LE autre` : seuls les tests portant **les deux** étiquettes sont retirés, les tests `outils` reviennent ;
  - `-L outils` ou `-R` sur un test `outils` : aucun test. L'exclusion du preset ne se lève pas depuis la ligne de commande.
- L'expression n'est pas ancrée (S1) : écrire `^outils$`.
- **`--show-only=json-v1` applique les filtres**, ceux du preset compris (essai).
- **`noTestsAction: error`** : si aucun test ne reste, ctest rend le code 8 (essai) ; `CTEST_NO_TESTS_ACTION` et `--no-tests` l'emportent sur le preset (S2, essai). Avec `-N` ou `--show-only`, le code reste **0** même sans aucun test (essai).

**Statut : vérifié.**

## 5. Découverte `PRE_TEST`
- **Une exécution par construction, pas par appel.** ctest lit les fichiers de tests avant de lancer quoi que ce soit ; il relance l'exécutable pour lister les cas seulement si la liste est absente, ou plus ancienne que l'exécutable ou que le fichier d'inclusion (S9).
- Essai (Catch2 3.4.0) : premier appel après compilation, 1 exécution pour la liste ; appels suivants (`-N`, `-j4`, `--show-only`), 0. Chaque cas est ensuite **une** exécution. Le parallélisme n'y change rien.
- Coût : une exécution par exécutable de tests, négligeable ici.
- Deux `ctest` lancés en même temps juste après une compilation font chacun la découverte (essai, sans erreur) et écrivent le même fichier : à éviter.
- Visual Studio : un fichier de liste par configuration (S9), pas d'essai.

**Statut : vérifié** (3.4.0 par essai, 3.16.1 par le code).

## 6. Machines de la CI
- Dépôt public, `ubuntu-24.04` et `windows-2022` : **4 processeurs, 16 Go** de mémoire, 14 Go de disque. Dépôt privé : 2 processeurs, 8 Go (S10).
- CMake 3.31.6 et Ninja 1.13.2 sur les deux images ; Visual Studio 17.14 sur l'image Windows (S11). La CI du projet n'installe pas CMake : elle prend celui de l'image, qui peut changer.

**Statut : vérifié** (à la date des images).

## 7. Constructions simultanées
**Dossiers distincts : sans conflit connu.** C'est ce que font les tests `outils`.
- **Ninja** : aucune interaction (essai). Mais chaque Ninja lance par défaut plus de tâches que de processeurs (3 pour 2, essai) : avec `ctest -j`, les charges se multiplient. Coût mesuré faible (sur 2 processeurs, 32 à 40 s à `-j4` contre 34 à 37 s à `-j2`). Parade éventuelle : `CMAKE_BUILD_PARALLEL_LEVEL`.
- **MSBuild** : les risques décrits par Microsoft viennent de dossiers intermédiaires ou de sortie **partagés** (S12, S13) ; la parade recommandée est un dossier par construction, ce que fait `commun.py`.
  - Réutilisation des nœuds : elle ne joue qu'avec `/m:2` ou plus (S14, 2007). Ni `commun.py` ni la CI ne demandent de parallélisme : pas de nœud partagé. Ne pas poser `CMAKE_BUILD_PARALLEL_LEVEL` sous Windows sans essai.
  - `mspdbsrv.exe` : d'après S15 (non officiel), un même serveur sert toutes les constructions de la machine, et l'arrêter fait échouer les autres (C1090). Déduction : un test `outils` arrêté par son délai pourrait, par ricochet, en faire échouer un autre. Le passage est déjà rouge dans ce cas : regarder d'abord le test `***Timeout`.

**Même dossier : à proscrire.** Essai avec Ninja, deux `cmake --build` simultanés, trois passages : fichiers compilés deux fois, **un échec d'édition de liens dans deux passages sur trois**, et un avertissement de journal tronqué. L'essai confirme les sources non officielles de la fiche de T0.4. Le verrou `alife_core_non_compilation` reste donc nécessaire, et tout futur test qui construit dans le dossier principal doit le prendre.

**Statut : vérifié** pour Ninja (essais). **Partiellement vérifié** pour Visual Studio.

## 8. Sanitizers
- **Les tests `outils` ne sont pas instrumentés : confirmé.** `tools/tests/CMakeLists.txt` ne transmet pas `BIOME_SANITIZE`, et `ProjetCMake.configurer` (`commun.py`) ne passe que générateur, compilateur, configuration et chemins. Dans `build/asan` et `build/tsan`, 1 projet de test sur 25 contient `-fsanitize` : `options/sanitizers`, qui le demande lui-même **quel que soit le preset**.
- D'un preset Linux à l'autre, seule la configuration des projets de test change (`Release`, ou `RelWithDebInfo` pour `asan` et `tsan`).
- **Parallélisme** : la documentation de Clang ne dit rien de plusieurs processus simultanés (S16). Chaque test est un processus séparé ; aucun faux signalement à `-j2` (essais `asan` et `tsan`, un passage chacun).
- **Coût annoncé** (S16) : ASan, environ 2 fois plus lent ; TSan, 5 à 15 fois plus lent et 5 à 10 fois plus de mémoire. Avec les tests actuels (moins de 0,4 s chacun) et 16 Go, la mémoire n'est pas un frein. À revoir pour de gros tests.

**Statut : vérifié** pour l'instrumentation ; **partiellement vérifié** pour le parallélisme (essais courts, documentation muette).

## Points incertains et essais pour trancher
1. **Windows en parallèle** (MSBuild, `mspdbsrv`, durées) : lancer `ctest --preset win-release -j 4` plusieurs fois, sur le PC ou dans la PR ; relever la durée de chaque test `outils`.
2. **Formes de CMake 3.29 et plus** (`-j` sans nombre, variable vide) : non essayées. En CI, `ctest -V` ou la durée totale le montre.
3. **Arrêt des descendants sous Windows** : test de délai court qui lance `cmake --build`, puis liste des processus.
4. **Gain réel à 4 processeurs** : estimation seulement ; le premier passage de la PR le donnera.

## Conséquences pour la fiche T0.17
Sans modifier la fiche de tranche ; à reprendre par l'architecte.

**Parallélisme**
- `"execution": {"jobs": 4}` dans `test-base` : schéma 6 inchangé, valable en CI, en local et dans `cmake --workflow`. Ne jamais écrire 0.
- Poser `COST` sur les tests longs, d'abord `outils:porte_fichiers` : sans fichier de coût, la CI ne peut pas les lancer en premier.
- Testable : `jobs` lu dans `CMakePresets.json` ; `COST` lu dans le JSON de ctest.

**Tests `outils` une fois par plateforme**
- **Le preset `release` doit garder les tests `outils`** : le job `integrite` compare les listes de `ctest --preset release --show-only=json-v1`. Un filtre dans ce preset ferait « disparaître » 33 tests.
- Exclure par `-LE "^outils$"` dans `ci.yml` (jobs `asan`, `tsan` et étape Debug de Windows) plutôt que dans le preset : un filtre de preset ne se lève pas, il se combine mal avec un autre `-LE`, et il viderait `ctest --preset win-debug -R "^outils:"`, commande donnée dans `CLAUDE.md`.
- **Ce qu'on perd** : les projets de test compilés dans l'autre configuration (`RelWithDebInfo` sous Linux, `Debug` ou `Release` sous Windows). `outils:debug_release` couvre déjà les deux par lui-même. À trancher pour les autres modules qui compilent : `bibliotheque_c`, `couches`, `graine`, `graine_catch2`, `graine_rapidcheck`, `isolement`, `options`, `rapidcheck_catch`. À la porte, dire que l'exclusion porte sur l'exécution : les tests restent enregistrés dans chaque configuration.

**Délais**
- `TIMEOUT` dans les `PROPERTIES` de `catch_discover_tests` (`AlifeBrick.cmake`) : couvre toutes les briques, visible dans le JSON, donc testable (« chaque test a un délai non nul »).
- `execution.timeout` dans `test-base` peut servir de filet pour un test sans propriété ; il n'agit pas avec `ctest --test-dir`.
- Garder un délai de ctest **supérieur** aux délais internes, sinon le message clair est perdu : 240 s pour 300 s dans les essais de compilation ; jusqu'à 900 s dans `commun.py` pour 1200 s. Baisser les 1200 s demande donc de baisser aussi ceux de `commun.py`.
- La demande faite au chercheur supposait un délai par défaut de 1500 s : **infirmé** pour ce projet.
