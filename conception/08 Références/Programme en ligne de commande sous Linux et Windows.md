---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-25
---
# Programme en ligne de commande sous Linux et Windows (référence d'outil pour T0.12)

Fiche demandée pour [[T0.12 - Scénarios et app-headless]] (but : [[Palier 0 - Fondations#T0.12 Scénarios et app-headless]]) : `biome-headless` est le premier exécutable du projet qui ne soit pas un test. Sources consultées le **2026-12-25**.

Déjà établi ailleurs, non repris ici :
- [[Écrire des fichiers avec la bibliothèque standard]] : écriture atomique d'un fichier, noms permis sous Windows, dossiers de test ;
- [[CTest - parallélisme, délais et filtres]] : délais, étiquettes, `PROCESSORS` ;
- [[CMake et CTest - cibles attendues en échec]] : `WILL_FAIL` ;
- [[Threads standard et ThreadSanitizer]], section 6 : `hardware_concurrency()` ;
- [[TOML - lire un fichier avec tomlplusplus]].

**Versions.** Essais (L1 à L6, liste avant les conséquences) : Ubuntu 24.04, Clang 18.1.3, libstdc++ 13.3, CMake et CTest 3.28.3, Catch2 3.4.0, 2 processeurs. Code de CTest lu à l'étiquette `v3.31.6` (version de la CI), celui de MSVC à `vs-2022-17.14`. **Rien n'a été exécuté sous Windows.**

**Limite de lecture** : la plupart des pages de Microsoft passent par un service qui les résume. « Déduction » et « de mémoire » signalent ce qu'aucune source lue n'énonce.

## L'essentiel
1. **Sous Windows, un `abort` rend le code 3, que CTest prend pour un échec ordinaire.** Un test `WILL_FAIL`, ou jugé sur le texte affiché, peut donc réussir alors que le programme a planté. Vérifier le **code exact**, et ne pas employer 3.
2. **Une assertion ou une exception non attrapée en Debug peut ouvrir une boîte de dialogue** et bloquer le test jusqu'à son délai. Or `add_test` n'a **pas de délai par défaut** dans ce projet.
3. **Le code de sortie est tronqué à 8 bits sous Linux** : 256 critères en échec donneraient 0, donc un succès. Ne jamais rendre un compte.
4. **`std::filesystem::path{argv[i]}`** suffit pour un chemin accentué courant. Ne jamais traiter `argv` comme de l'UTF-8 sous Windows.
5. **Un seul thread écrit sur la sortie**, à la fin, dans l'ordre des graines.
6. **Remplacer un dossier** : renommer l'ancien, renommer le nouveau, puis supprimer l'ancien. Commencer par supprimer peut laisser un dossier à moitié vide.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | Microsoft Learn, « `main` function and command-line arguments » | documentation officielle | https://learn.microsoft.com/en-us/cpp/cpp/main-function-command-line-args?view=msvc-170 |
| S2 | Microsoft Learn, « Console Application Issues » | documentation officielle | https://learn.microsoft.com/en-us/windows/console/console-application-issues |
| S3 | Microsoft, « Use UTF-8 code pages in Windows apps » (2025-07-17) | documentation officielle | https://github.com/MicrosoftDocs/windows-dev-docs/blob/docs/hub/apps/design/globalizing/use-utf8-code-page.md |
| S4 | microsoft/STL, `vs-2022-17.14`, `stl/src/filesystem.cpp`, `stl/inc/filesystem` | code source officiel | https://github.com/microsoft/STL/blob/vs-2022-17.14/stl/src/filesystem.cpp |
| S5 | CMake 3.28.3, manuels locaux : `add_test`, `PASS_REGULAR_EXPRESSION`, `SKIP_RETURN_CODE`, `WILL_FAIL`, `TARGET_RUNTIME_DLLS` | documentation officielle | `cmake --help-property`, `--help-command`, `--help-manual` |
| S6 | CMake `v3.31.6` : `Source/CTest/cmProcess.cxx`, `Source/CTest/cmCTestRunTest.cxx`, `Utilities/cmlibuv/src/win/core.c` | code source officiel | https://github.com/Kitware/CMake/tree/v3.31.6/Source/CTest |
| S7 | Microsoft Learn, `abort`, `_set_abort_behavior`, `assert`, `_CrtSetReportMode` | documentation officielle | https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/abort?view=msvc-170 ; mêmes adresses avec `set-abort-behavior`, `assert-macro-assert-wassert`, `crtsetreportmode` |
| S8 | Microsoft, `SetErrorMode` | documentation officielle | https://github.com/MicrosoftDocs/sdk-api/blob/docs/sdk-api-src/content/errhandlingapi/nf-errhandlingapi-seterrormode.md |
| S9 | A. Freund, liste `pgsql-hackers`, 2021-10-05 : boîtes de dialogue en CI Windows | **non officiel** | https://www.postgresql.org/message-id/20211005193033.tg4pqswgvu3hcolm%40alap3.anarazel.de |
| S10 | Microsoft Learn, `_setmode` ; Microsoft, `SetConsoleOutputCP` | documentation officielle | https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/setmode?view=msvc-170 ; https://github.com/MicrosoftDocs/Console-Docs/blob/main/docs/setconsoleoutputcp.md |
| S11 | actions/runner, `ScriptHandler.cs`, `ProcessInvoker.cs` (branche `main`, non figée) | code source officiel | https://github.com/actions/runner/tree/main/src |
| S12 | Liste `python-list`, novembre 2022 : encodage des images Windows de GitHub | **non officiel** | https://mail.python.org/pipermail/python-list/2022-November/908164.html |
| S13 | C++20, brouillon N4861, [iostream.objects.overview] | brouillon | https://www.ece.uvic.ca/~frodo/cppdraft/n4861/html/iostream.objects.overview |
| S14 | cppreference (copie), prise en charge de C++20 | documentation de référence | https://fi.muni.cz/~xvaclav/cppreference/en/cpp/compiler_support/20.html |
| S15 | Python 3, `subprocess` | documentation officielle | https://docs.python.org/3/library/subprocess.html |
| S16 | microsoft/vcpkg au commit du projet : `scripts/buildsystems/vcpkg.cmake`, triplets, ports `catch2`, `rapidcheck` | code source officiel | https://github.com/microsoft/vcpkg/tree/cdf9806d2285c3a1894247ee2f53172f75f315e8 |
| S17 | Microsoft, `MoveFileExW` ; `CreateFileW` | documentation officielle | https://github.com/MicrosoftDocs/sdk-api/blob/docs/sdk-api-src/content/winbase/nf-winbase-movefileexw.md ; même dossier `fileapi/nf-fileapi-createfilew.md` |
| S18 | Microsoft, [MS-FSA], section *FileRenameInformation* | spécification officielle | https://learn.microsoft.com/de-de/openspecs/windows_protocols/ms-fsa/87f86c9b-6c2a-4803-84b7-131a74a434fa |

**Non lus** : le code d'`abort` dans la bibliothèque C de Windows ; la page de POSIX sur `exit` ; toute source sur les verrous posés par Excel.

## 1. Arguments
**Encodage.** Sous Linux, les octets tapés arrivent tels quels, même invalides en UTF-8 (L5). Sous Windows, `argv` est en page ANSI (S2) : 1252 sur un PC français (de mémoire).

**`std::filesystem::path{argv[i]}` avec MSVC** : le texte est converti depuis la page ANSI, sauf si la « locale » C est en UTF-8 (S4). C'est la page d'`argv` : `C:\Users\Zoé\…` est donc lu correctement (déduction).
- **Limite** : un caractère absent de la page ANSI (cyrillique sur un PC français) est déjà perdu dans `argv`.
- **Ne pas appeler `setlocale` avec UTF-8** avant cette conversion : les deux pages ne seraient plus les mêmes (déduction de S4).

| Solution | Pour | Contre |
|---|---|---|
| `main` et `path{argv[i]}` | C++ standard, rien à ajouter | caractères hors page ANSI |
| manifeste `activeCodePage` UTF-8 (S3) | tout Unicode, sans changer le code | Windows 10 version 1903 au moins ; un fichier de plus |
| `wmain` (S1) | tout Unicode | propre à Microsoft, deux points d'entrée |

**Recommandé : la première.** Le manifeste pourra s'ajouter plus tard sans toucher au code.

**Afficher ou écrire un chemin**
- `string()` rend de l'ANSI sous Windows, et échoue si un caractère n'y existe pas (S4, déduction). Pour un fichier ou un message en UTF-8 : `u8string()`, ou `generic_u8string()`, qui met des `/`.
- `flux << chemin` ajoute des guillemets (L5).

**Jokers** : `*.toml` n'est pas développé par défaut sous Windows (S1) ; sous Linux, c'est le shell qui le fait.

**Statut : vérifié** sous Linux ; **partiellement vérifié** sous Windows (documentation et code).

## 2. Codes de sortie
**Plage** : de 0 à 255 sous Linux, modulo 256 : `256` devient 0 et `-1` devient 255 (L1). Windows garde 32 bits (de mémoire). Codes déjà pris :

| Code | Sens |
|---|---|
| 3 | `abort` sous Windows (S7) |
| 126, 127, 128 + n | shell Linux : non exécutable, introuvable, tué par le signal n (134 pour `abort`, 139 pour une erreur de segmentation, L1) |
| 0xC0000000 et plus | plantage sous Windows (S6) |

Il reste **0, 1, 2 et 4 à 125**. Convention répandue (`grep`, `diff`) : 0 pour oui, 1 pour non, 2 pour une erreur (de mémoire).

**Ce que CTest en fait** (L1 sous Linux, S5, S6)

| Fin du programme | sans propriété | `WILL_FAIL` | `PASS_REGULAR_EXPRESSION`, texte trouvé | `SKIP_RETURN_CODE 77` |
|---|---|---|---|---|
| 0 | réussi | échoué | réussi | réussi |
| 1, 2, 3… | échoué | réussi | **réussi** | échoué |
| 77 | échoué | réussi | réussi | sauté |
| `abort`, Linux | échoué | échoué | échoué | échoué |
| `abort`, **Windows** (code 3) | échoué | **réussi** | **réussi** | échoué |
| accès mémoire interdit | échoué | échoué | échoué | échoué |

- La ligne Windows est déduite du code : CTest n'y voit un plantage que si le code commence par `0xC` (S6).
- Avec `PASS_REGULAR_EXPRESSION`, le code de sortie est ignoré (S5).
- **CTest ne sait pas exiger un code précis.** Il faut un petit programme de test (section 5).

**Statut : vérifié** sous Linux ; **partiellement vérifié** sous Windows (code lu).

## 3. Plantages et boîtes de dialogue sous MSVC
**Ce qui peut s'ouvrir**

| Cause | Debug | Release |
|---|---|---|
| `abort`, exception non attrapée (`std::terminate`) | message, puis boîte *Abort, Retry, Ignore* | rapport d'erreurs de Windows (S7) |
| `assert` en console | texte sur la sortie d'erreur, puis `abort` et sa boîte (S7) | sans effet : `NDEBUG` posé par CMake |
| contrôle de la bibliothèque standard (indice hors d'un `vector`) | fenêtre de débogage, destination par défaut des erreurs (S7 ; lien avec la bibliothèque : de mémoire) | sans contrôle |
| accès mémoire interdit | rapport d'erreurs de Windows | idem |

**Désaccord entre sources** : la page d'`abort` dit qu'en console le message va sur la sortie d'erreur ; celle d'`assert` annonce une boîte, et S9 en a constaté en CI. À traiter comme possible.

**CTest protège en partie.** Au démarrage, il coupe les boîtes d'erreur du **système** (S6), réglage dont héritent les programmes lancés (S8). Mais celles de la **bibliothèque C** s'ouvrent quand même (S9).

**Conséquence en CI** : le programme attend un clic. Avec un délai, le test échoue au bout du délai ; sans délai, c'est le job entier qui attend ses 60 minutes.

**Remède usuel** (S7, S9), au début de `main`, sous `_MSC_VER` :
- `_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT)` ;
- `_CrtSetReportMode` vers un fichier, et `_CrtSetReportFile` vers la sortie d'erreur, pour `_CRT_ASSERT` et `_CRT_ERROR`. Ces deux appels disparaissent en Release.

**Et surtout** : un `try … catch` autour de tout `main`, qui écrit le message et rend un code choisi. Il **n'attrape pas** une exception née dans un autre thread (L6) : le calcul de chaque graine doit attraper les siennes.

**Texte perdu** : `abort` ne vide pas les tampons (S7). Vers un tube, une ligne envoyée à `std::cout` juste avant disparaît, même sous Linux (L6).

**Statut : partiellement vérifié** (documentation, code de CTest ; aucune exécution sous Windows).

## 4. Sortie texte
**Accents**
- **Console Windows** : elle interprète les octets selon sa page de codes de sortie, réglable par `SetConsoleOutputCP` (S10) ; 850 en français (de mémoire). De l'UTF-8 s'y affiche mal sans ce réglage à 65001.
- **Journaux de GitHub Actions** : CTest décode la sortie des tests comme de l'UTF-8 (S6), puis le runner lit selon la page de la console (S11), 65001 sur ces images d'après S12. De l'UTF-8 devrait donc passer (déduction).
- Encodage des littéraux du projet : UTF-8, par `/utf-8`.

**Fins de ligne** : `std::cout` est en mode texte sous Windows, `\n` y devient CRLF (S10). `_setmode` permet le mode binaire ; ses modes Unicode sont incompatibles avec la sortie ordinaire (S10).

**Un test qui compare la sortie**
- En **octets** : CRLF contre LF, donc échec sous Windows.
- En Python, `subprocess.run(…, encoding="utf-8")` ramène CRLF à LF (S15, L4). **Donner l'encodage** : sinon Python prend celui de la machine, 1252 sur ces images (S12).
- Le mieux : comparer les **fichiers** produits, écrits en binaire, et ne chercher dans la sortie qu'un mot en ASCII.

**Plusieurs threads** : `std::cout` partagé ne crée pas d'accès concurrent, mais les caractères peuvent se mêler (S13).

| Façon d'écrire (L2 : 8 threads, 16 000 lignes) | Lignes abîmées |
|---|---|
| `cout << "graine " << k << …` | **2 053** vers un fichier, 712 vers un tube |
| une seule chaîne déjà composée | 0 (constaté, non garanti) |
| `std::osyncstream` | 0 ; disponible depuis libstdc++ 11 et MSVC 16.10 (S14) |

TSan ne signale rien dans les trois cas. Même sans mélange, **l'ordre** des lignes change d'un passage à l'autre.

**Statut : vérifié** sous Linux ; **à vérifier** pour l'affichage sous Windows.

## 5. Lancer l'exécutable depuis un test
**`add_test(NAME … COMMAND biome-headless …)`** : le nom de la cible est remplacé par son chemin, dans la bonne configuration (S5, L3). Dossier de travail par défaut : celui de construction ; donner aux scénarios un **chemin absolu**. Poser `TIMEOUT` à chaque fois.

| Test | Donner le chemin de l'exécutable | Essai (L3) |
|---|---|---|
| module Python `unittest` | propriété `ENVIRONMENT` avec `$<TARGET_FILE:biome-headless>`, comme `tools/tests/CMakeLists.txt` le fait déjà | réussi |
| test Catch2 | définition de compilation `"$<TARGET_FILE:biome-headless>"` et `add_dependencies` | réussi, une ou plusieurs configurations, même si la cible est déclarée plus loin |
| test Catch2 par `ENVIRONMENT` de `catch_discover_tests` | à éviter | **seule la première variable passe** (Catch2 3.4.0) ; `alife_add_brick` l'emploie déjà pour RapidCheck |

`tools/tests/commun.py` a une fonction qui lance un programme et rend code et sorties en octets.

**DLL sous Windows** (S16)
- Triplet de la CI : le générateur Visual Studio en x64 donne **`x64-windows`**, donc des DLL ; Linux emploie `x64-linux`, statique.
- Le fichier d'outils de vcpkg **ajoute à chaque `add_executable` une étape qui copie les DLL** à côté de l'exécutable, prises dans `debug/bin` en Debug. Rien à écrire. Ce n'est plus `applocal.ps1` par défaut, mais la commande `vcpkg z-applocal`.
- `$<TARGET_RUNTIME_DLLS:…>` ne servirait à rien pour toml++, dont la cible est de type `UNKNOWN` (S5).
- Catch2 et RapidCheck sont statiques sous Windows : **toml++ sera la première DLL du projet**. Un exécutable copié ailleurs doit emporter la sienne.

**Statut : vérifié** sous Linux ; **partiellement vérifié** pour les DLL (code lu).

## 6. Remplacer un dossier de résultats

| Opération | Linux (L5) | Windows |
|---|---|---|
| renommer un dossier vers un nom libre | oui | oui |
| … sur un dossier vide | oui | **refusé** (S17, S18) |
| … sur un dossier non vide | refusé | refusé |
| … vers un autre volume | refusé | refusé (S17) |
| … alors qu'un fichier du dossier est ouvert | oui | **refusé**, accès interdit (S18) |
| `remove_all` avec un fichier ouvert | oui | s'arrête au fichier ouvert sans partage de suppression (S17) ; **ceux déjà supprimés sont perdus** (S4, code lu) |
| `remove_all` sur un chemin absent ou vide | 0, sans erreur | non lu |

**Ordre sûr**, tout dans le même dossier parent :
1. écrire la nouvelle exécution dans `<graine>.tmp` ;
2. renommer `<graine>` en `<graine>.ancien` ;
3. renommer `<graine>.tmp` en `<graine>` ;
4. supprimer `<graine>.ancien`.

- Un CSV resté ouvert (dans Excel, sans doute) fait échouer l'étape 2 : **rien n'est perdu**, et le message peut dire de fermer le fichier.
- Un arrêt entre 2 et 3 laisse les deux dossiers sous leurs noms provisoires : à dire ou à réparer au lancement suivant.
- **Danger principal : l'option « remplacer » elle-même.** `--sortie C:\Users\Zoé\Documents` ne doit rien effacer. Ne remplacer que `<sortie>/<scénario>/<graine>/`, et seulement s'il contient un fichier témoin du projet (`schema.csv`).

**Statut : vérifié** sous Linux ; **partiellement vérifié** sous Windows (documentation).

**Renommage tenu par un antivirus** (ajouté à la clôture de [[T0.12 - Scénarios et app-headless]] ; code lu par l'architecte le 2026-12-25, rien essayé sous Windows).
- Un antivirus peut tenir un instant des fichiers tout juste écrits : le dossier ne se renomme pas.
- Deux outils répandus réessaient pour cette raison : `graceful-fs` (npm), pendant 60 secondes, et `rustup`.
- Un nom pris et un fichier tenu peuvent donner la même erreur. Comme `graceful-fs`, regarder si le nom voulu est libre.
- Choix de T0.12 : réessayer trois secondes au plus. Il remplace le dossier **du scénario** en entier, et non `<graine>/` comme proposé ci-dessus ([[ADR-0051 Format des scénarios et des verdicts]], point 7).

## 7. Nombre de threads
Voir [[Threads standard et ThreadSanitizer]], section 6 : 0 est possible, `max(1, …)` est le défaut raisonnable, choisi par l'application. En complément :
- **Quota de conteneur : non vu.** Avec un quota d'un processeur, `hardware_concurrency()` rend toujours 2, comme `nproc` (L6, cgroup v1). C'était seulement déduit dans l'autre fiche.
- **CI** : 4 processeurs sur un dépôt public, et le preset lance déjà 4 tests à la fois ([[CTest - parallélisme, délais et filtres]]). Un test doit donner `--threads` explicitement : c'est aussi ce qui le rend reproductible.
- **Un seul niveau de parallélisme** : graines en parallèle et un thread par simulation, ou l'inverse. Les deux ensemble multiplient les threads.

**Statut : vérifié** sous Linux.

## Points incertains et essais pour trancher
1. **Boîtes de dialogue** : en CI Windows Debug, un programme d'essai qui appelle `abort`, avec un délai de 20 s ; observer code et durée. À faire une fois, hors des tests permanents.
2. **Accents et chemins** : sur le PC d'Alexandre, `biome-headless run` avec un scénario placé dans un dossier `Zoé`, dans PowerShell puis `cmd`. Deux minutes.
3. **Dossier ouvert dans Excel** : relancer avec l'option « remplacer » pendant qu'un CSV est ouvert. À joindre à l'essai Excel déjà prévu.
4. **DLL** : la première exécution de la CI Windows.

## Essais
Dossier `/home/claude/essais-chercheur/`, hors du dépôt, non versionné ; `clang++-18 -std=c++20`.
- **L1** `cli/codes.cpp`, `cli/CMakeLists.txt` : 16 fins de programme sous 5 réglages de CTest.
- **L2** `cli/sync.cpp` : 8 threads sur `std::cout`, avec et sans TSan.
- **L3** `lance/`, `lance/ordre/` : exécutable lancé par `add_test`, par Catch2 et par Python ; générateurs Ninja et Ninja Multi-Config.
- **L4** `cli/cr.py` : CRLF lu par `subprocess`.
- **L5** `cli/dir.cpp`, `cli/arg.cpp` : renommages, suppressions, arguments non UTF-8.
- **L6** `lance/ordre/ab.cpp`, `exc.cpp` ; `cli/hc.cpp`, `cli/quota.sh` : tampon perdu, exception dans un thread, quota.

## Conséquences pour T0.12
Sans modifier la fiche de tranche ; à reprendre par l'architecte.

**Structure**
- `main` très court : réglages de Windows, `try … catch`, appel d'une fonction « arguments, flux de sortie, flux d'erreur → code », placée dans une bibliothèque. Les tests Catch2 l'appellent **sans lancer de processus**, avec le code exact et sans souci d'encodage.
- Quelques tests seulement lancent le vrai exécutable, en Python, avec contrôle du code exact.

**Codes proposés**

| Code | Sens |
|---|---|
| 0 | tous les critères sont remplis |
| 1 | au moins un critère échoue |
| 2 | mauvaise commande ou scénario refusé |
| 4 | erreur pendant l'exécution (disque, exception) |

Le scénario témoin qui doit échouer se teste par « code égal à 1 », jamais par `WILL_FAIL`.

**CMake** (fichiers gelés, donc à décider avant la porte)
- `TIMEOUT` sur chaque `add_test`. Étiquettes à prévoir pour les étages fumée et nocturne.
- `PROCESSORS` pour un test qui lance plusieurs threads.

**Sorties**
- Les ouvriers ne touchent pas à `std::cout` : chaque graine rend son résultat, le thread principal affiche tout à la fin, par graine croissante.
- « Identiques octet pour octet » : ni chemin absolu, ni séparateur `\`, ni nombre de threads, ni durée dans les fichiers comparés.
- **Question à poser à Alexandre** : régler la console en UTF-8 au lancement (un appel propre à Windows, dans `main` seulement), ou garder des messages sans accents ? La première est recommandée.
