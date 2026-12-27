---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-26
---
# Compiler sous Windows avec Visual Studio 2026 (référence d'outil pour T0.13)

Fiche demandée pour [[T0.13 - Acceptation du palier]] (but : [[Palier 0 - Fondations#T0.13 Acceptation du palier]]) : questions RC1 à RC4. Sources consultées le **2026-12-26**. L'autre fiche de la tranche est [[Campagne de nuit sous Windows]].

Déjà établi ailleurs, non repris ici : [[Programme en ligne de commande sous Linux et Windows]], section 5 (triplet `x64-windows`, copie des DLL).

**Versions.** Code de CMake lu aux étiquettes `v3.31.6` (version de la CI) et `v4.3.1` (portable). Dépôt vcpkg lu au commit de base du projet, son outil à l'étiquette `2026-11-30`. **Rien n'a été exécuté, ni sous Windows ni sous Linux.** Le message d'erreur exact du portable ne m'a pas été transmis.

**Limite de lecture** : les pages web passent par un service qui les résume, parfois depuis une copie. « Déduction », « estimation » et « de mémoire » signalent ce qu'aucune source lue n'énonce.

## L'essentiel
1. **PC fixe : installer Visual Studio Build Tools 2022**, comme la CI. Le preset actuel marche alors sans rien changer.
2. **Portable : rien à ajouter à Visual Studio.** Il manque vcpkg et `VCPKG_ROOT`, et il faut désigner le générateur : `cmake --preset win-release -G "Visual Studio 18 2026"`. L'architecture `x64` du preset reste.
3. **Une configuration ratée laisse une trace.** Changer ensuite de générateur dans le même dossier est refusé : ajouter `--fresh`, ou prendre un autre dossier.
4. **Piège quand 2022 et 2026 cohabitent** : vcpkg compile les paquets avec le plus récent, même si CMake utilise 2022.
5. **Cloner vcpkg en entier et le placer au commit de `vcpkg.json`**, comme la CI. Pas de clone peu profond.
6. **Aucun fichier gelé n'est à modifier** pour compiler sur les deux ordinateurs.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | CMake 4.3.1, manuels : générateurs `Visual Studio 17 2022` et `Visual Studio 18 2026`, `cmake(1)`, `cmake-presets(7)`, `CMAKE_GENERATOR_TOOLSET` ; notes de version 3.24 et 4.2 | documentation officielle | https://github.com/Kitware/CMake/tree/v4.3.1/Help |
| S2 | CMake `v3.31.6` et `v4.3.1` : `Source/cmake.cxx`, `cmCMakePresetsGraph.cxx`, `cmVSSetupHelper.cxx`, `cmGlobalVisualStudioVersionedGenerator.cxx` | code source officiel | https://github.com/Kitware/CMake/tree/v4.3.1/Source |
| S3 | `actions/runner-images`, commit `21e9002` (2026-12-25) : images `Windows2022` (20261213.394.1) et `Windows2025-VS2026` | documentation officielle | https://github.com/actions/runner-images/tree/main/images/windows |
| S4 | Même dépôt, annonce 15373 (2026-11-20) : Visual Studio 2027 | documentation officielle | https://github.com/actions/runner-images/issues/15373 |
| S5 | Microsoft Learn, « What's new for MSVC » et « Compiler versions » | documentation officielle | https://learn.microsoft.com/en-us/cpp/overview/what-s-new-for-msvc ; https://learn.microsoft.com/cpp/overview/compiler-versions |
| S6 | C++ Team Blog, 2026-11-16, « MSVC Build Tools version 14.52 » | blog officiel de l'éditeur | https://devblogs.microsoft.com/cppblog/msvc-build-tools-version-14-52-now-generally-available/ |
| S7 | C++ Team Blog, 2026-02-04, versions 14.30 à 14.43 dans Visual Studio 2026 | blog officiel de l'éditeur | https://devblogs.microsoft.com/cppblog/msvc-build-tools-versions-14-30-14-43-now-available-in-visual-studio-2026/ |
| S8 | Microsoft Learn, « C++ binary compatibility between Visual Studio versions » (2025-11-07) | documentation officielle | https://learn.microsoft.com/cpp/porting/binary-compat-2015-2017 |
| S9 | `microsoft/vcpkg` au commit `cdf9806…` : `scripts/vcpkg-tool-metadata.txt`, `versions/baseline.json`, `scripts/bootstrap.ps1`, `scripts/buildsystems/vcpkg.cmake`, triplets | code source officiel | https://github.com/microsoft/vcpkg/tree/cdf9806d2285c3a1894247ee2f53172f75f315e8 |
| S10 | `microsoft/vcpkg-tool`, étiquette `2026-11-30` : `visualstudio.cpp`, `vcpkgpaths.cpp`, `registries.cpp`, `message-data.inc.h` | code source officiel | https://github.com/microsoft/vcpkg-tool/tree/2026-11-30 |
| S11 | Documentation de vcpkg (commit `973c334`, 2026-12-01) : triplets, `vcpkg.json`, dépannage des versions, empreinte ABI, premiers pas | documentation officielle | https://github.com/MicrosoftDocs/vcpkg-docs |
| S12 | C++ Team Blog, mai 2023 (modifié en 2024), vcpkg livré avec Visual Studio | blog officiel de l'éditeur | https://devblogs.microsoft.com/cppblog/vcpkg-is-now-included-with-visual-studio |
| S13 | Microsoft Learn : installation de Visual Studio en ligne de commande ; composants des Build Tools 2022 ; configuration requise de 2022 | documentation officielle | https://learn.microsoft.com/en-us/visualstudio/install/use-command-line-parameters-to-install-visual-studio ; https://learn.microsoft.com/en-us/visualstudio/install/workload-component-id-vs-build-tools?view=vs-2022 ; https://learn.microsoft.com/en-us/visualstudio/releases/2022/system-requirements |
| S14 | `microsoft/winget-pkgs`, commit `9fee348` (2026-12-26) | dépôt officiel | https://github.com/microsoft/winget-pkgs/tree/master/manifests |
| S15 | Microsoft, `setx` | documentation officielle | https://github.com/MicrosoftDocs/windowsserverdocs/blob/main/WindowsServerDocs/administration/windows-commands/setx.md |

**Non lus** : la page « acquire-msvc » (accès en erreur) ; la licence des Build Tools ; le code de l'invite de développeur.

## RC1. Le générateur
**Nom et version.** `Visual Studio 18 2026`, à partir de **CMake 4.2** (S1). Jeu d'outils par défaut : `v145`.

**`Visual Studio 17 2022` quand seul 2026 est installé : erreur.** CMake ne retient que les installations dont la version commence par `17.`, puis s'arrête avec « could not find any instance of Visual Studio » (S2). Il ne se rabat pas sur 2026.
- C'est une cause certaine d'échec sur le portable. `VCPKG_ROOT` absent en est une autre : le chemin du fichier d'outils devient `/scripts/buildsystems/vcpkg.cmake`. Laquelle s'affiche en premier n'a pas été établi.

**Remplacer le générateur en ligne de commande : oui.** Le manuel dit que les options données à la main l'emportent sur le preset (S1). Dans le code, le générateur du preset ne sert que si `-G` est absent, et l'architecture du preset s'applique tant que `-A` est absent (S2). `x64` reste donc.

**Le dossier de construction garde le générateur.** CMake écrit son cache même après une configuration ratée, et refuse ensuite un autre générateur dans ce dossier (S2). Deux remèdes :
- `--fresh`, qui repart de zéro (depuis CMake 3.24) ;
- un dossier propre à la campagne, par `-B`. Compiler alors avec `cmake --build <dossier> --config Release` : `--build --preset` irait dans le dossier du preset, et les deux ne se combinent que depuis CMake 4.3 (S1).

**Trois façons de faire**

| Façon | Marche avec | Fichier gelé |
|---|---|---|
| **`-G` donné par le script** | tout | aucun |
| nouveau preset qui hérite de `win-release` et change `generator` | CMake 4.2 pour ce preset | `CMakePresets.json` |
| preset sans `generator` : CMake prend le Visual Studio le plus récent qu'il connaît (S2) | tout | `CMakePresets.json` ; le compilateur n'est plus écrit nulle part |

- Héritage : un preset peut remplacer tout champ hérité (S1). `${presetName}` prend le nom du nouveau preset, donc le dossier est distinct.
- **CMake trop ancien pour ce générateur** : le nom est lu comme un simple texte, le fichier reste valable. Seul l'emploi de ce preset échoue, avec « Could not create named generator » (S2).
- **CI** : l'image `windows-2022` a CMake **3.31.6** (S3), qui ne connaît pas Visual Studio 2026. Un tel preset n'y gênerait pas les autres.

**Statut : vérifié** (documentation et code) ; aucune exécution.

## RC2. Outils v143 dans Visual Studio 2026
**Compilateur livré** (S5)

| Visual Studio 2026 | Outils MSVC | `_MSC_VER` |
|---|---|---|
| 18.0 (novembre 2025) | 14.50 | 1950 |
| 18.6 (mai 2026) | 14.51 | 1951 |
| 18.12 (novembre 2026) | 14.52 | 1952 |

La CI utilise 14.44 (`_MSC_VER` 1944). La version du portable dépend de sa dernière mise à jour ; CMake l'affiche à la configuration. Désaccord sur la 14.52 : S5 la dit à prise en charge longue, S6 dit que ce n'était pas prévu.

**v143 à côté : possible.** Visual Studio 2026 propose les versions 14.30 à 14.44 (S7). Composant de la 14.44 : `Microsoft.VisualStudio.Component.VC.14.44.17.14.x86.x64`, présent dans l'image de GitHub (S3). Dans CMake : `-T v143`, ou `-T v143,version=14.44` (S1).

**Déconseillé ici, à cause de vcpkg.** Sans réglage, vcpkg prend le Visual Studio stable le plus récent, puis ses outils les plus récents (S10, S11). Le projet serait compilé en v143 et Catch2 et RapidCheck en v145.
- Règle de Microsoft : les outils qui lient doivent être au moins aussi récents que ceux de chaque bibliothèque (S8). Elle serait violée.
- Même risque sur le portable si l'on y ajoute Visual Studio 2022. Remède : la variable d'environnement `VCPKG_VISUAL_STUDIO_PATH`, réglée sur le dossier de 2022 (S11).
- L'inverse est permis : tout en v145, ou tout en v143.

**Statut : vérifié** pour l'existence et les versions ; **partiellement vérifié** pour la conséquence (déduite du code et de S8, non constatée).

## RC3. vcpkg
**Le commit du projet connaît Visual Studio 2026.** `cdf9806…` date du **2026-12-09** et demande l'outil `2026-11-30` (S9). Cet outil reconnaît `v145` (S10). Première version à le faire : outil `2025-10-10`, dans le dépôt depuis le 2025-10-13 (commit `04dc2916f`).

**Le vcpkg livré avec Visual Studio : suffisant en principe, déconseillé.**
- Il ne sait travailler qu'avec un `vcpkg.json` (S12) : c'est notre cas.
- Il n'a pas l'historique du dépôt : il récupère le commit de base depuis GitHub (S10).
- Mais ses scripts et ses triplets suivent les mises à jour de Visual Studio, pas `vcpkg.json` : ils diffèrent de ceux de la CI.
- `VCPKG_ROOT` défini par l'invite de développeur : aucune page lue ne le documente (de mémoire : oui). **Lancer la campagne depuis PowerShell ordinaire**, pour garder la valeur réglée par `setx`.

**`VCPKG_ROOT` à un autre commit que `builtin-baseline`**

| Clone | Effet |
|---|---|
| même commit | cas de la CI ; recommandé |
| plus récent | versions des paquets inchangées (Catch2 3.16.1…) ; outil, scripts et triplets plus récents, donc paquets recompilés |
| plus ancien | échec : commit de base introuvable, avec le conseil de faire `git fetch` (S10) |
| peu profond (`--depth 1`) | échec dès que l'historique demandé y manque (S10, S11) |

L'empreinte d'un paquet compte aussi le compilateur (S11) : une mise à jour de Visual Studio fait tout recompiler une fois. Les paquets compilés sont gardés dans `%LOCALAPPDATA%\vcpkg\archives` (S11).

**Statut : vérifié** (code et documentation), sauf l'invite de développeur : **à vérifier**.

## RC4. Installation la plus simple
Commandes à taper dans PowerShell. Visual Studio demande les droits d'administrateur à l'installation (S13).

**PC fixe**
```powershell
winget install --id Git.Git -e
winget install --id Python.Python.3.13 -e
winget install --id Kitware.CMake -e
winget install --id Microsoft.VisualStudio.2022.BuildTools -e --override "--passive --wait --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
```
- La charge `VCTools`, avec ses composants recommandés, contient le compilateur v143, le SDK de Windows 11, CMake, vcpkg et AddressSanitizer (S13). Elle suffit : pas besoin de l'éditeur Visual Studio.
- CMake est installé à part, car celui des Build Tools n'est accessible que dans l'invite de développeur (de mémoire).
- **Garder l'identifiant avec `2022`.** Sans année, `Microsoft.VisualStudio.BuildTools` donne aujourd'hui 18.13.2, donc Visual Studio 2026 (S14). Il pourrait passer à 2027, déjà sorti (S4).
- **Place** : de 2,3 à 60 Go selon les composants (S13). Aucun chiffre officiel pour cette charge ; prévoir 15 Go libres (estimation). L'installateur affiche la valeur exacte.
- Commande composée d'après S13 et S14, **non essayée**.
- **Choix d'Alexandre, 2026-12-27** : Visual Studio 2026 aussi sur le PC fixe, comme sur le portable où tout compile. La commande est dans `README.md` : `Microsoft.VisualStudio.Community`, version 18.13.2 fixée, avec la charge `NativeDesktop` (« Développement Desktop en C++ »). Paquet lu dans S14 ; nom de la charge de mémoire ; commande non essayée.

**Les deux ordinateurs : vcpkg**
```powershell
git clone https://github.com/microsoft/vcpkg C:\dev\vcpkg
git -C C:\dev\vcpkg checkout cdf9806d2285c3a1894247ee2f53172f75f315e8
C:\dev\vcpkg\bootstrap-vcpkg.bat -disableMetrics
setx VCPKG_ROOT C:\dev\vcpkg
```
- `setx` n'agit que dans les fenêtres ouvertes **ensuite** (S15).
- Le jour où `builtin-baseline` change : `git fetch`, `checkout` du nouveau commit, puis `bootstrap` à nouveau.

**Portable** : vérifier dans l'installateur que « Développement Desktop en C++ » est coché, installer vcpkg, puis :
```powershell
cmake --preset win-release -G "Visual Studio 18 2026" --fresh
```

**Statut : partiellement vérifié** (identifiants et options lus, commandes non essayées).

## Points incertains et essais pour trancher
1. **Portable** : après l'installation de vcpkg, la dernière commande ci-dessus, puis `cmake --build --preset win-release` et `ctest --preset win-release -LE outils`. Cet essai valide RC1 et RC3 d'un coup. Risque restant : un avertissement nouveau de MSVC 14.5x, traité comme une erreur (`BIOME_WERROR`). **Essayé par Alexandre le 2026-12-27 : réussi**, avec CMake 4.5.1, MSVC 19.51.36256.0 et Python 3.15.2, sans avertissement ; 352 tests sur 353, le seul échec étant attendu (`headless:campagne`, script non écrit).
2. **PC fixe** : version de Windows, place libre, outils présents. Un `winget list` et la réponse d'Alexandre suffisent.
3. **Invite de développeur** : y taper `echo %VCPKG_ROOT%`.
4. **Licence des Build Tools** pour un projet personnel sous licence MIT : non lue. À lire avant l'installation, ou prendre Visual Studio Community 2022 (`Microsoft.VisualStudio.2022.Community`).
5. **Avenir de `windows-2022`** : aucune date de retrait trouvée. L'annonce S4 ne retire que les étiquettes propres à Visual Studio 2026, depuis le 2026-12-01.

## Conséquences pour T0.13
Sans modifier la fiche de tranche ; à reprendre par l'architecte.

**Script**
- **Une option `--generateur`** (vide par défaut : celui du preset), transmise à `-G`. Aucun preset nouveau, aucune exception au périmètre gelé pour cela.
- **Un dossier de construction propre à la campagne**, par `-B`, pour ne pas toucher à celui du travail quotidien.
- Les benchmarks ne sont construits par aucun preset Windows : ajouter `-DBIOME_BUILD_BENCHMARKS=ON` à la configuration.
- **Contrôles avant de commencer**, avec un message en français et le remède : `VCPKG_ROOT` défini et `scripts/buildsystems/vcpkg.cmake` présent ; `cmake` et `git` trouvés ; commit du clone de vcpkg égal à `builtin-baseline` (simple avertissement sinon).
- **Si la configuration échoue, le dire et s'arrêter** : jamais de mesure avec un ancien exécutable.

**Historique**
- Noter à chaque campagne la version du compilateur, le générateur et le nom de la machine. Un changement de l'un des trois ouvre une nouvelle série (règle détaillée dans [[Campagne de nuit sous Windows]], RC8).
- La CI (14.44) et le portable (14.5x) n'ont pas le même compilateur : leurs temps ne se comparent pas.

**Documentation**
- `README.md` : ajouter le `checkout` du commit de base, `setx`, et la commande `-G` pour Visual Studio 2026.

**Question pour Alexandre** : installer Visual Studio Build Tools 2022 sur le PC fixe, comme la CI (recommandé), ou 2026, comme le portable ?
