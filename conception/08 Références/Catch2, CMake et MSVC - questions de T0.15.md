---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-16
---
# Catch2, CMake et MSVC (référence d'outil pour T0.15)

Fiche demandée par la rubrique « Pour le chercheur » de [[T0.15 - Dette des garde-fous]] : questions **RC1** (graine de Catch2), **RC3** (fonctions mathématiques vectorisées de MSVC) et **RC4** (`CMAKE_MSVC_RUNTIME_LIBRARY` hors de MSVC). Elle porte sur des outils, pas sur un modèle scientifique. Toutes les sources ont été consultées le **2026-12-16** ; l'outil de consultation a servi certaines pages de Microsoft depuis une copie en cache (datée de novembre et décembre 2026). Les fichiers de Catch2, de CMake et de vcpkg sont lus à des étiquettes ou à un commit précis : ils sont figés.

**RC2 n'est pas traitée** : elle ne sert que si Alexandre ne suit pas la recommandation C de la question Q1 (fiche de tranche, « Questions ouvertes »). Elle reste à faire dans ce cas, avant les tests.

**Versions**
- **Catch2 3.16.1** : version de la ligne de base vcpkg du projet (`builtin-baseline` `cdf9806d2285c3a1894247ee2f53172f75f315e8`, sans surcharge) : `versions/baseline.json` à ce commit donne `catch2` 3.16.1, port-version 0 (S8). Le port récupère l'étiquette `v3.16.1` ; son seul correctif (`fix-install-path.patch`) touche l'installation (dossiers, `Catch2WithMain` sous `manual-link`), pas le code ni `Catch.cmake`. Sous Windows, le port n'autorise que la bibliothèque statique (S8).
- **Catch2 3.4.0** : version du paquet Ubuntu du clone de travail Linux. Comparée à l'étiquette amont `v3.4.0` (S7) ; les correctifs éventuels du paquet Ubuntu n'ont pas été lus.
- **CMake** : sources lues aux étiquettes `v3.28.3` (version du clone de travail, Ubuntu 24.04) et `v4.2.0`. Le comportement décrit est le même aux deux.
- **MSVC** : Visual Studio 2022 (générateur `Visual Studio 17 2022` de la CI), x64. La seule source sur la vectorisation des fonctions mathématiques date de Visual Studio 2012 (voir RC3).

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | Catch2 v3.16.1, `docs/command-line.md`, section *Specify a seed for the Random Number Generator* | documentation officielle | https://github.com/catchorg/Catch2/blob/v3.16.1/docs/command-line.md#rng-seed |
| S2 | Catch2 v3.16.1, code : `src/catch2/internal/catch_commandline.cpp` (`setRngSeed`), `catch_parse_numbers.cpp` (`parseUInt`), `catch2/catch_config.hpp` et `.cpp` (`rngSeed`), `catch_random_seed_generation.cpp`, `catch_random_number_generator.cpp` (`SimplePcg32::seed`), `catch_run_context.cpp` et `catch2/catch_session.cpp` (`seedRng`), `generators/catch_generators_random.hpp` et `.cpp` | code source officiel | https://github.com/catchorg/Catch2/tree/v3.16.1/src/catch2 |
| S3 | Catch2 v3.16.1, `src/catch2/reporters/catch_reporter_console.cpp`, `ConsoleReporter::testRunStarting` | code source officiel | https://github.com/catchorg/Catch2/blob/v3.16.1/src/catch2/reporters/catch_reporter_console.cpp |
| S4 | Catch2 v3.16.1, `extras/Catch.cmake`, documentation de `catch_discover_tests` (bloc de commentaire en tête du module) | documentation officielle | https://github.com/catchorg/Catch2/blob/v3.16.1/extras/Catch.cmake |
| S5 | Catch2 v3.16.1, `extras/CatchAddTests.cmake` (commande de découverte, commande de chaque test) | code source officiel | https://github.com/catchorg/Catch2/blob/v3.16.1/extras/CatchAddTests.cmake |
| S6 | Catch2 v3.16.1, `docs/release-notes.md`, sections 3.5.0, 3.9.0, 3.11.0, 3.12.0, 3.16.1 | journal officiel des versions | https://github.com/catchorg/Catch2/blob/v3.16.1/docs/release-notes.md |
| S7 | Catch2 v3.4.0 : mêmes fichiers que S1 à S5 | documentation et code source officiels | https://github.com/catchorg/Catch2/tree/v3.4.0 |
| S8 | vcpkg au commit `cdf9806…` : `versions/baseline.json`, `ports/catch2/vcpkg.json`, `ports/catch2/portfile.cmake`, `ports/catch2/fix-install-path.patch`, `triplets/x64-windows.cmake`, `scripts/buildsystems/vcpkg.cmake` | code source officiel | https://github.com/microsoft/vcpkg/tree/cdf9806d2285c3a1894247ee2f53172f75f315e8 |
| S9 | cppreference, « std::strtoul, std::strtoull » (utilisé par `std::stoull`), règle de la base 0 | **non officiel** (référence communautaire) | https://en.cppreference.com/w/cpp/string/byte/strtoul |
| S10 | CMake, variable `CMAKE_MSVC_RUNTIME_LIBRARY` (`Help/variable/…rst`, v3.28.3 et v4.2.0) | documentation officielle | https://github.com/Kitware/CMake/blob/v3.28.3/Help/variable/CMAKE_MSVC_RUNTIME_LIBRARY.rst (page publiée : https://cmake.org/cmake/help/v3.28/variable/CMAKE_MSVC_RUNTIME_LIBRARY.html) |
| S11 | CMake, propriété `MSVC_RUNTIME_LIBRARY` et liste de ses valeurs (`Help/prop_tgt/MSVC_RUNTIME_LIBRARY.rst`, `MSVC_RUNTIME_LIBRARY-VALUES.txt`, v3.28.3 ; même texte en v4.2.0) | documentation officielle | https://github.com/Kitware/CMake/blob/v3.28.3/Help/prop_tgt/MSVC_RUNTIME_LIBRARY-VALUES.txt |
| S12 | CMake, politique CMP0091 (v3.28.3 et v4.2.0) | documentation officielle | https://github.com/Kitware/CMake/blob/v3.28.3/Help/policy/CMP0091.rst |
| S13 | CMake, `cmake_minimum_required`, section *Policy Settings* (v3.28.3) | documentation officielle | https://github.com/Kitware/CMake/blob/v3.28.3/Help/command/cmake_minimum_required.rst |
| S14 | CMake, `cmake-language(7)`, section *Variables* (recherche d'une variable, puis du cache) (v3.28.3) | documentation officielle | https://github.com/Kitware/CMake/blob/v3.28.3/Help/manual/cmake-language.7.rst |
| S15 | CMake, `Source/cmTarget.cxx` : table des propriétés initialisées (`MSVC_RUNTIME_LIBRARY`, condition `CanCompileSources`), constructeur de `cmTarget`, `cmTarget::CanCompileSources` (v3.28.3 et v4.2.0) | code source officiel | https://github.com/Kitware/CMake/blob/v3.28.3/Source/cmTarget.cxx |
| S16 | CMake, `Modules/Platform/Windows-MSVC.cmake` : options par défaut de Debug et de Release (v3.28.3) | code source officiel | https://github.com/Kitware/CMake/blob/v3.28.3/Modules/Platform/Windows-MSVC.cmake |
| S17 | Microsoft, blog *Parallel Programming in Native Code* (archivé sur Microsoft Learn), « Auto-Vectorizer in Visual Studio 2012 – Rules for Loop Body », 2012-05-08, exemple 3, et ses commentaires des 8 et 9 mai 2012 | article : blog officiel de l'éditeur ; commentaires : réponse de l'auteur (Microsoft) et mesure d'un lecteur, **non officielle** | https://learn.microsoft.com/en-us/archive/blogs/nativeconcurrency/auto-vectorizer-in-visual-studio-2012-rules-for-loop-body |
| S18 | Microsoft Learn, « /O1, /O2 (Minimize Size, Maximize Speed) » (mise à jour du 2021-08-03) | documentation officielle | https://learn.microsoft.com/en-us/cpp/build/reference/o1-o2-minimize-size-maximize-speed |
| S19 | Microsoft Learn, « intrinsic pragma » (mise à jour du 2022-08-24) | documentation officielle | https://learn.microsoft.com/en-us/cpp/preprocessor/intrinsic |
| S20 | Microsoft Learn, « /Oi (Generate Intrinsic Functions) », *x86-specific remarks* (mise à jour du 2025-07-30) | documentation officielle | https://learn.microsoft.com/en-us/cpp/build/reference/oi-generate-intrinsic-functions |
| S21 | Microsoft Learn, « /fp (Specify floating-point behavior) » (mise à jour du 2021-11-22) | documentation officielle | https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior |
| S22 | Microsoft Learn, « Vectorizer and parallelizer messages » (mise à jour du 2025-11-25) | documentation officielle | https://learn.microsoft.com/en-us/cpp/error-messages/tool-errors/vectorizer-and-parallelizer-messages |

Non consultés : la norme C (N1570, 7.22.1.4, règle de la base 0 de `strtoul`) : site refusé par le réseau de la session, d'où S9 ; les correctifs du paquet Catch2 d'Ubuntu ; toute documentation de Visual Studio 2022 sur la vectorisation des fonctions mathématiques (aucune trouvée, voir RC3).

Citations brèves : une par source au plus, le reste est reformulé.

## RC1. Catch2 3.16.1 : graine

### RC1 a. Valeur par défaut de `--rng-seed`
**Réponse.** Sans `--rng-seed`, Catch2 tire une graine nouvelle à chaque exécution, avec `std::random_device`. S1 : « Catch2 uses `std::random_device` by default. » Code (S2) : la valeur initiale de `rngSeed` dans la configuration est `generateRandomSeed(GenerateFrom::Default)`, qui lit `std::random_device` (32 bits). Les mots-clés `time` et `random-device` donnent aussi une graine tirée, marquée « non fixée ».

**3.4.0** : même valeur par défaut (S7).

**Statut : vérifié** (S1, S2, S7).

### RC1 b. Type et bornes ; `0` est-il une graine ordinaire ?
**Réponse.**
- **Type** : entier non signé de 32 bits (`uint32_t rngSeed`, S2). La documentation ne dit que « number » (S1) ; les bornes viennent du code.
- **Lecture** (S2, `setRngSeed` puis `parseUInt(seed, 0)`) : espaces de bord retirés ; refus si la chaîne est vide ou commence par `-` ; lecture par `std::stoull` **en base 0** ; refus si tout n'est pas consommé ou si la valeur dépasse `UINT_MAX`. Un refus arrête l'exécutable avec l'erreur « Could not parse '<valeur>' as seed ».
- **Bornes acceptées** : de **0 à 4 294 967 295** (2³² − 1) ; 4 294 967 296 est refusé. Les bornes de l'interface A3 et du critère C9 sont donc justes.
- **`0` est une graine ordinaire** : aucun traitement particulier dans le code lu. `0` est accepté et marqué comme graine fixée ; `SimplePcg32::seed` ajoute la graine à l'état après une étape fixe, sans cas particulier pour 0 (S2). La borne basse reste 0.
- **Base 0 : zéros de tête et préfixe `0x`.** En base 0, `strtoull` lit un nombre qui commence par `0` comme un nombre **octal**, et `0x` comme un nombre hexadécimal (S9 : « if the prefix is `0`, the base is octal »). Conséquences, déduites du code de S2 et de la règle de S9 :
  - `--rng-seed 0020261209` est **refusé** (le chiffre 9 n'est pas octal : la lecture s'arrête avant la fin) ; l'exécutable de tests échoue ;
  - `--rng-seed 012345` est **accepté comme octal**, soit 5349 ; la ligne affichée est alors `Randomness seeded to: 5349` ;
  - `--rng-seed 0x10` est accepté (16).
  La spécification admet les zéros de tête pour `BIOME_GRAINE_CATCH2` (A3, C9 : `0020261209` accepté) : cela n'est juste **que si le module transmet à Catch2 la valeur décimale sans ses zéros de tête** (voir « Conséquences »).

**3.4.0** : lecture identique (même `setRngSeed`, même `parseUInt` en base 0, S7).

**Statut : vérifié** pour le type, les bornes, `0` ordinaire (code S2) ; **partiellement vérifié** pour l'effet des zéros de tête et de `0x` : code de Catch2 lu, règle de la base 0 prise d'une source non officielle (S9), pas d'essai.

### RC1 c. La ligne `Randomness seeded to: <graine>` est-elle écrite quand le test réussit ?
**Réponse.** Oui. Le rapporteur console (rapporteur par défaut) l'écrit dans `testRunStarting`, au début de l'exécution, avant tout test, donc **quel que soit le résultat** ; la ligne `Filters: …` la précède quand un filtre est donné, ce qui est le cas sous ctest (nom du cas). S3 : `m_stream << "Randomness seeded to: " << getSeed() << '\n'`. La graine est écrite en décimal (entier de 32 bits), c'est-à-dire la valeur lue, pas la chaîne écrite (voir RC1 b pour `012345`). Elle part sur le flux du rapporteur, la sortie standard par défaut. Depuis 3.9.0, les rapporteurs vident leur tampon après cette ligne (S6).

Sous ctest, cette sortie n'est **visible** qu'avec `ctest -V` (ou `--verbose`, `--output-log`), ou avec `--output-on-failure` quand le test échoue ; les presets du projet n'ont que `outputOnFailure` (`CMakePresets.json`). Un test qui doit lire la ligne pour un cas qui réussit doit donc lancer ctest en mode bavard, ou lire le journal de ctest (connaissance générale de ctest, non sourcée ici).

**3.4.0** : même ligne, au même endroit, sans le vidage explicite (S7).

**Statut : vérifié** (S3, S6, S7).

### RC1 d. `EXTRA_ARGS` de `catch_discover_tests` : exécution seulement, ou découverte aussi ?
**Réponse.** **Exécution seulement**, dans les deux modes (`POST_BUILD` et `PRE_TEST`).
- Documentation (S4) : « Any extra arguments to pass on the command line to each test case. » Pour la découverte, c'est `TEST_SPEC` qui sert (S4).
- Code (S5) : la découverte lance l'exécutable avec `TEST_SPEC`, `--list-tests`, `--reporter json…`, `--out …` et `--order lex`, **sans** `EXTRA_ARGS`. Chaque test enregistré a pour commande : l'exécutable, le nom du cas, `EXTRA_ARGS`, le rapporteur éventuel, puis `--order decl` (ajouté depuis 3.16.1, S6).
- En mode `PRE_TEST`, les `EXTRA_ARGS` sont écrits à la configuration dans le fichier inclus par ctest (S4, S5) : une nouvelle valeur de `BIOME_GRAINE_CATCH2` demande une reconfiguration, que `-D…` provoque de toute façon.
- La graine ne change donc **ni la découverte ni les noms de tests** (`<brique>:<cas>`, par `TEST_PREFIX`).
- `PROPERTIES ENVIRONMENT "RC_PARAMS=…"` (graine de RapidCheck) est indépendant de `EXTRA_ARGS` : les deux se cumulent.

**3.4.0** : même partage (la découverte n'utilise que `${spec}` avec `--list-tests --verbosity quiet` ; `${extra_args}` n'apparaît que dans `add_test`, S7). `DISCOVERY_MODE` existe depuis 3.4.0 ; le mode `PRE_TEST` ne gère les générateurs multi-configurations (Visual Studio) que depuis 3.5.0 (S6) : sans effet sous Linux (Ninja).

**Statut : vérifié** (S4, S5, S6, S7).

### RC1 e. Écarts entre Catch2 3.4 (Linux, clone de travail) et 3.16.1 (vcpkg) sur ces points
- **Graine** (valeur par défaut, lecture, bornes, `0`, base 0) : **aucun écart** (S2, S7).
- **Ligne `Randomness seeded to:`** : même texte ; vidage explicite seulement en 3.16.1 (sans effet sur le contenu).
- **`EXTRA_ARGS`** : aucun écart sur le partage découverte / exécution ; 3.16.1 ajoute `--order decl` à chaque test.
- **Valeurs des générateurs aléatoires** : depuis 3.5.0, `random(a, b)` donne les mêmes valeurs sur toutes les plateformes pour une même graine (S6 : « `random` Generators for integral types are now reproducible across different platforms »). En 3.4, ce n'est pas promis. Les valeurs tirées avec une même graine **diffèrent donc probablement entre 3.4 et 3.16.1**, et en 3.4 entre plateformes. Le critère C7 (deux exécutions identiques) et C8 (autre graine, autres valeurs) restent justes ; un test ne doit pas figer de valeurs tirées.
- **Ordre par défaut des cas** : `decl` en 3.4, `rand` depuis 3.9.0 (S6). Sans effet sous ctest (un cas par exécution, et 3.16.1 impose `--order decl`).
- **Réinitialisation** : dans les deux versions, le générateur partagé est réinitialisé avec la graine au début de la session et **au début de chaque cas** (S2, S7) : les valeurs d'un cas ne dépendent que de la graine et du cas.
- **Variable `TEST_RANDOM_SEED`** (support de Bazel, depuis 3.11.0, S6) : en 3.16.1, si `BAZEL_TEST` est défini dans l'environnement, `TEST_RANDOM_SEED` remplace la graine de la ligne de commande (lue à la construction de la configuration, S2). Absent de 3.4. Sans effet dans la CI du projet, cité pour mémoire.

**Statut : vérifié** (S2, S6, S7), sauf les valeurs exactes tirées par 3.4 et 3.16.1 (non comparées).

## RC3. MSVC : fonctions mathématiques remplacées en Release
**Question.** En Release (`/O2`, `/fp:precise`), Visual Studio 2022 remplace-t-il des appels de `sin`, `cos`, `exp`… par ses propres routines vectorisées (noms `__vdecl_*`), dont les résultats peuvent différer de ceux de la bibliothèque C ?

**Réponse.**
- **Options de compilation.** CMake compile la Release avec `/O2 /Ob2` et la Debug avec `/Od /Ob0` (S16). `/O2` comprend `/Oi`, fonctions intrinsèques (S18). La Debug n'optimise ni ne vectorise.
- **Vectorisation des fonctions mathématiques : documentée par Microsoft, mais pour Visual Studio 2012.** Le vectoriseur de MSVC vectorise une boucle qui appelle `sin`, avec une bibliothèque de vecteurs qui calcule plusieurs sinus par appel. S17 : « The auto-vectorizer includes vectorized versions of all the math functions defined in "math.h". » L'exemple est compilé en `/fp:precise`.
- **Résultats différents admis par Microsoft.** Dans les commentaires de S17, un lecteur (mesure **non officielle**, Visual Studio 2012 bêta, noms à trois soulignés, donc sans doute x86) constate que la boucle vectorisée appelle `___vdecl_sin2` et la boucle non vectorisée `__libm_sse2_sin_precise`, et que les résultats diffèrent souvent sur le dernier bit. L'auteur de l'article (Microsoft) répond que ce n'est pas un défaut : en `/fp:precise`, il exige seulement que les deux versions soient « aussi précises » l'une que l'autre, pas identiques au bit près. Microsoft ne promet donc pas l'identité entre version vectorisée et version scalaire en `/fp:precise`.
- **Visual Studio 2022 : non documenté.** Ni la page `/fp` (S21), ni celle des messages du vectoriseur (S22) ne parlent des fonctions mathématiques vectorisées ; aucune page actuelle de Microsoft trouvée ne le fait. Aucune source n'indique que ce comportement ait été retiré.
- **Formes intrinsèques scalaires.** S19 donne à `atan`, `atan2`, `cos`, `exp`, `log`, `log10`, `sin`, `sqrt` et `tan` des « true intrinsic forms » avec `/Oi` et `/fp:fast` « (or any option that includes /Oi: /Ox, /O1, and /O2) » : la phrase est **ambiguë** (`/fp:fast` est-il exigé avec `/O2` ?). Les mises en garde sur les intrinsèques (domaine restreint, conditions aux bornes différentes de la bibliothèque) sont données pour x86 seulement (S20). Pour x64 en `/fp:precise`, la fonction effectivement appelée par un appel scalaire de `sin` en Release n'est pas documentée.
- **Ce qui en découle pour Debug et Release** (déduction, non mesurée) : en Debug, `sin` est toujours la fonction de la bibliothèque C (`ucrtbased.dll`) ; en Release, une boucle qui appelle `sin` peut l'être par une routine vectorisée du compilateur, et un appel scalaire peut l'être par une forme que le compilateur choisit. **Même avec la même bibliothèque C dans les deux configurations (option A de Q1), l'égalité Debug = Release des fonctions mathématiques ne serait donc pas garantie sous MSVC.**

**Statut : partiellement vérifié.** Vérifié : `/O2` comprend `/Oi` ; options Debug et Release de CMake ; existence de versions vectorisées des fonctions de `math.h` et position de Microsoft en `/fp:precise` (S17, Visual Studio 2012). **À vérifier** : le même comportement avec Visual Studio 2022 en x64 ; la fonction appelée par un appel scalaire en Release ; la valeur exacte des versions vectorisées en ±0.

## RC4. CMake : `CMAKE_MSVC_RUNTIME_LIBRARY` hors de MSVC
**Réponse.**
- **Oui, la variable initialise la propriété quel que soit le compilateur.** S10 : la variable sert à initialiser la propriété `MSVC_RUNTIME_LIBRARY` « on all targets as they are created ». Code (S15, v3.28.3 et v4.2.0) : la propriété est dans la table des propriétés initialisées depuis la variable `CMAKE_<propriété>`, avec la seule condition `CanCompileSources` : cible non importée de type exécutable, bibliothèque statique, partagée, module ou objet. Le code ne teste ni le compilateur ni la politique CMP0091 à cette étape. Les bibliothèques `INTERFACE` et les cibles importées ne la reçoivent pas.
- **Hors de MSVC, la valeur est ignorée** à la compilation, et une valeur non admise n'est refusée qu'avec un compilateur de l'ABI MSVC (S11 : « The value is ignored on compilers not targeting the MSVC ABI »). `MultiThreaded$<$<CONFIG:Debug>:Debug>DLL` est la valeur par défaut que CMake applique quand rien n'est posé (S10, S11, S12).
- **Valeur lue.** Le code range la valeur telle quelle (`SetProperty`, S15) : `get_target_property` rend la chaîne avec son expression génératrice non évaluée (lecture du code, sans essai).
- **CMP0091.** Introduite en 3.15 (S12). `cmake_minimum_required(VERSION 3.25)` met à `NEW` toutes les politiques introduites jusqu'à 3.25 (S13), donc CMP0091 est `NEW`. La politique doit l'être **avant le premier `project()`** qui active un langage de l'ABI MSVC (S10, S12) : c'est le cas du `CMakeLists.txt` racine (ligne 2, puis `project` ligne 4) et des projets de test existants de `tools/tests/projets/`. La politique ne joue que sur l'**effet** de la propriété sous MSVC, pas sur son initialisation.
- **Variable ordinaire contre `-D…`.** Une variable ordinaire l'emporte sur l'entrée de cache de même nom (S14 : CMake ne cherche le cache que si aucune liaison n'existe dans la portée). Après `include(AlifeOptions)`, les cibles créées reçoivent donc la valeur du module, même si la configuration a reçu `-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded`. Restent soumises à la valeur du cache : les cibles créées **avant** l'inclusion, et les essais de compilation (`try_compile`) de `project()`, à qui la variable est aussi transmise (S10).
- **vcpkg.** Le fichier de chaîne de vcpkg (`scripts/buildsystems/vcpkg.cmake`) ne pose pas `CMAKE_MSVC_RUNTIME_LIBRARY` ; le triplet `x64-windows` lie la bibliothèque C dynamiquement (`VCPKG_CRT_LINKAGE dynamic`) et ne restreint pas les configurations construites (S8). La valeur de l'interface B2 est donc celle des dépendances vcpkg dans les deux configurations.

**Statut : vérifié** (S10 à S15, S8). Valeur non évaluée rendue par `get_target_property` : lecture du code, sans essai.

## VO1 et Q3 : durée du job `windows` (donnée de l'orchestrateur)
Donnée fournie, **pas une mesure d'un job vert** : sur un passage récent de la branche de T0.4, le job a échoué à la compilation au bout de 3 min 46 s (configuration et dépendances vcpkg en cache) ; les tests Windows de T0.4 ont pris 127 s, dont 119 s pour les tests `outils:`. Estimation (non mesurée) d'un job complet Release puis Debug : environ deux fois la compilation et les tests, plus une seconde configuration qui restaure les paquets vcpkg dans `build/win-debug/vcpkg_installed` (dossier par défaut du mode manifeste, S8) depuis le cache, sans les recompiler (le triplet construit déjà Debug et Release). Le total devrait rester bien sous 25 minutes, et loin du délai de 60 minutes. À confirmer sur le premier passage vert de la PR de T0.15.

## Points incertains (récapitulatif)
1. **Zéros de tête de la graine passés à Catch2** (RC1 b) : effet déduit du code et d'une source non officielle (S9). Essai : lancer un exécutable de tests Catch2 3.16.1 avec `--rng-seed 0020261209` (erreur attendue), `--rng-seed 012345` (ligne attendue `Randomness seeded to: 5349`) et `--rng-seed 20261209`.
2. **Valeurs tirées par 3.4 et 3.16.1** pour une même graine : non comparées. Sans effet sur les critères tels qu'ils sont écrits (comparaisons entre exécutions d'une même construction).
3. **Vectorisation des fonctions mathématiques par Visual Studio 2022, x64** (RC3) : documentée seulement pour Visual Studio 2012. Essai : compiler en `win-release` une boucle `a[i] = std::sin(b[i])` sur un tableau, avec `/Qvec-report:2` (rapport du vectoriseur) et `/FAs` (listing assembleur) ou `dumpbin /disasm`, et chercher les appels `__vdecl_*` ; faire de même pour un appel scalaire isolé (comme dans `rotation_z`) et noter la fonction appelée. Le test D (bloc 2, nombre d'écarts écrit sans échec sous MSVC) donne en plus une mesure de l'écart.
4. **Valeur des versions vectorisées en ±0** : inconnue. Essai : le même programme, avec `sin` et `cos` de ±0 calculés dans une boucle vectorisée, en Release.
5. **Valeur rendue par `get_target_property`** (chaîne non évaluée) : lecture du code. L'essai est le critère C10 lui-même.
6. **Durée du job `windows`** en Release puis Debug : estimation seulement (point 4 de VO1).

## Conséquences pour la fiche T0.15
Sans modifier la fiche ; à reprendre par l'architecte avant la porte (RC1 avant la rédaction des tests).

**Infirmé ou à préciser**
- **A3 et C9, zéros de tête (infirme une hypothèse implicite).** Catch2 lit `--rng-seed` en base 0 : `0020261209` passé tel quel fait échouer chaque test (« Could not parse … as seed ») et `012345` serait lu en octal (5349), sans erreur. Si les zéros de tête restent admis pour `BIOME_GRAINE_CATCH2`, A3 doit dire que le module passe à `--rng-seed` la **forme décimale sans zéros de tête** (comme le fait déjà le module pour borner `BIOME_GRAINE_RAPIDCHECK`, variable `_alife_graine_chiffres`). Un cas de test utile : configurer avec `0020261209`, puis vérifier que la sortie contient `Randomness seeded to: 20261209` et que les valeurs sont celles de C7. Autre voie, à décider : refuser les zéros de tête (C9 change).
- **Q4, justification de A** : « la valeur affichée par Catch2 est celle qu'on a écrite » ne vaut qu'au zéro de tête près (Catch2 affiche la valeur lue, en décimal).
- **RC3 et ADR-0043, point 2** : la formulation « et les versions que le compilateur leur substitue » est **justifiée** (vectorisation des fonctions de `math.h` documentée par Microsoft, résultats non identiques admis en `/fp:precise`), sous réserve de l'essai 3 pour Visual Studio 2022. La Debug ne vectorisant pas, cet effet s'ajoute à l'écart entre `ucrtbased.dll` et `ucrtbase.dll`. **Cela affaiblit encore l'option A de Q1** : même bibliothèque C dans les deux configurations ne suffirait pas à tenir la règle pour les fonctions mathématiques. Le contexte de l'ADR-0043 (option A, « point non vérifié, question pour le chercheur ») peut citer cette fiche.
- **Interface D, bloc 3 et C13** : si le programme calcule `sin(±0)` et `cos(±0)` dans une boucle, la Release de MSVC peut appeler une version vectorisée, dont la valeur en ±0 n'est pas documentée (point 4). Pour que C13 vérifie ce dont dépend le critère C2 de T0.4, préciser que le bloc 3 est calculé par **des appels scalaires isolés**, comme dans `rotation_z` (éventuellement aussi dans une boucle, à titre d'information). Si C13 échoue en Release seulement, la vectorisation est un suspect à ajouter à VO4.

**Confirmé**
- **A3 et C9, bornes** : de 0 à 4 294 967 295 ; **`0` est une graine ordinaire** : la borne basse reste 0, C9 n'a pas à changer sur ce point.
- **A3, `EXTRA_ARGS`** : agit seulement sur l'exécution, pas sur la découverte (`PRE_TEST` comme `POST_BUILD`, 3.4 comme 3.16.1). Les noms découverts (C7) ne changent pas ; `RC_PARAMS` reste en `PROPERTIES ENVIRONMENT`.
- **C7 et C8, ligne `Randomness seeded to:`** : écrite même quand le cas réussit. Le test doit la lire en lançant ctest en mode bavard (`-V`) ou dans le journal de ctest, car les presets ne montrent la sortie qu'en cas d'échec. Les valeurs tirées doivent être comparées entre deux exécutions, jamais figées (elles diffèrent entre Catch2 3.4 et 3.16.1).
- **B2 et C10 (RC4)** : la propriété `MSVC_RUNTIME_LIBRARY` est initialisée sur toutes les plateformes pour un exécutable et une bibliothèque statique créés après `include(AlifeOptions)`, y compris avec `-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded` ; CMP0091 est `NEW` par `cmake_minimum_required(VERSION 3.25)`. **C10 peut rester tel quel** ; le repli prévu (vérifier la variable hors de MSVC) est inutile. Pour l'implémenteur : poser la variable avant toute création de cible ; les cibles `INTERFACE` ne portent pas la propriété (sans effet sur C10).
- **Q3** : d'après la donnée partielle de VO1, le job `windows` en Release puis Debug devrait rester loin de 60 minutes ; la recommandation A tient, à confirmer par la durée du premier passage vert (C16).

**Non traité** : RC2 (seulement si Q1 ≠ C).
