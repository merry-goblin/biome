---
tags: [reference]
statut: partiellement vérifié
date: 2027-01-01
---
# Visualiseur : compléments pour T1.2 (référence d'outil)

Fiche demandée pour [[T1.2 - Visualiseur sur le monde de particules]]. Elle complète [[Visualiseur - SDL3, Dear ImGui, ImPlot]] et **corrige** sa section 1 sur les options par défaut. Sources consultées le **2027-01-01**.

**Versions.** vcpkg au commit `cdf9806d2285` et son outil `2026-11-30` ; SDL 3.4.22 ; Dear ImGui 1.93.1 ; ImPlot 1.1.

**Limites.** Le code et les recettes ont été lus à ces versions exactes ; je n'ai **rien compilé ni exécuté**. « Déduit du code » : lu, jamais essayé. « Calculé » : compté par un script sur les recettes. « **Constaté** » : essai E1, fait par l'orchestrateur. E1 calcule un plan d'installation ; il ne compile rien. Les pages W1 à W4 ont été lues à travers un service qui les résume, sur des copies datées.

## L'essentiel
1. **Option du manifeste : simple.** Une « feature » `viewer`, demandée par `list(APPEND VCPKG_MANIFEST_FEATURES "viewer")` **avant** `project()`.
2. **Piège sous Linux : `"default-features": false` sur `sdl3` ne suffit pas.** `imgui` redemande `sdl3` avec ses options par défaut, et vcpkg les rétablit : le plan passe de 7 à 77 paquets. Remède : une recette `imgui` modifiée, rangée dans le dépôt ; le plan tombe à 36, ou à 10 sans `x11`. **Constaté** (E1). Windows n'est pas touché (calculé).
3. **Windows.** La CI de vcpkg utilise Visual Studio 2026 et ne signale aucun échec pour ces paquets. `SDL3.dll` est copiée à côté du programme sans rien faire.
4. **Dessiner sans fenêtre : oui, d'après le code**, avec le pilote vidéo `offscreen`. Sous Linux, `dummy` ne marche pas.
5. **WARP** : SDL prend la première carte listée, sans l'exclure. Aucune source trouvée pour `windows-2022` ; à essayer.
6. **Synchronisation verticale** : `SDL_SetGPUSwapchainParameters` avec `SDL_GPU_PRESENTMODE_IMMEDIATE`. Le réglage du backend d'ImGui ne concerne pas la fenêtre principale.
7. **Écrans à 125 ou 150 %** : SDL déclare lui-même le programme compatible ; c'est à nous d'agrandir police et marges.

## Sources
| Id | Source | Type | Où |
|---|---|---|---|
| C1 | vcpkg `cdf9806d2285` : `ports/{sdl3,imgui,implot}`, `scripts/buildsystems/vcpkg.cmake`, `scripts/ci.baseline.txt`, `scripts/ci.feature.baseline.txt`, `scripts/azure-pipelines/` | officiel (code) | https://github.com/microsoft/vcpkg/tree/cdf9806d2285c3a1894247ee2f53172f75f315e8 |
| C2 | vcpkg-tool `2026-11-30` : `src/vcpkg/dependencies.cpp`, `commands.install.cpp`, `src/vcpkg-test/dependencies.cpp` | officiel (code) | https://github.com/microsoft/vcpkg-tool/tree/2026-11-30 |
| C3 | SDL `release-3.4.22` : `include/SDL3/SDL_gpu.h`, `src/gpu/`, `src/video/{offscreen,dummy,windows}/`, `docs/README-highdpi.md`, `cmake/SDL3Config.cmake.in` | officiel (code et documentation) | https://github.com/libsdl-org/SDL/tree/release-3.4.22 |
| C4 | Dear ImGui `v1.93.1` : `backends/imgui_impl_{sdl3,sdlgpu3}.*`, `examples/example_sdl3_sdlgpu3/main.cpp`, `imgui_draw.cpp`, `docs/{FONTS,FAQ}.md`, `.github/workflows/build.yml` | officiel (code et documentation) | https://github.com/ocornut/imgui/tree/v1.93.1 |
| C5 | Documentation de vcpkg, branche `main` : `users/buildsystems/cmake-integration`, `concepts/{manifest-mode,default-features}`, `reference/{vcpkg-json,vcpkg-configuration-json}`, `commands/install` | officiel | https://github.com/MicrosoftDocs/vcpkg-docs/tree/main/vcpkg |
| C6 | CMake `v3.31.6` et `v4.5.1` : `Modules/CMakeSystem.cmake.in` | officiel (code) | https://github.com/Kitware/CMake |
| C7 | `actions/runner-images`, commit `21e9002` : `Windows2022-Readme.md` | officiel | https://github.com/actions/runner-images |
| E1 | Essai du 2027-01-01 sous Linux : `vcpkg install --dry-run --triplet x64-linux`, commit `cdf9806`, outil `2026-11-30`, manifeste de la section 1 et les trois dépendances de tests | essai de l'orchestrateur, résultats transmis | pas de journal dans le dépôt |
| W1 | Microsoft, « WARP Guide » (copie du 2026-12-25) | officiel | https://learn.microsoft.com/en-us/windows/win32/direct3darticles/directx-warp |
| W2 | Microsoft, `EnumAdapterByGpuPreference` (copie du 2026-10-21) | officiel | https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_6/nf-dxgi1_6-idxgifactory6-enumadapterbygpupreference |
| W3 | Projet `gfxir`, PR 117, tests WARP en CI | **non officiel** | https://github.com/farzonl/gfxir/pull/117 |
| W4 | Projet `danielpclark/SDL` (réécriture en Rust), PR 145, pilotes logiciels en CI (copie du 2026-10-30) | **non officiel** | https://github.com/danielpclark/SDL/pull/145 |

**Non lus** (service limité) : `nsgo-dev/nsgo` ticket 3717 et `akreao/vana-client` PR 104, qui semblent traiter de WARP et de plantages de tests graphiques sous Windows.

## 1. Option du manifeste vcpkg
### Forme
Dans `vcpkg.json`, à côté de `"dependencies"` :

```json
"features": {
  "viewer": {
    "description": "Programme biome-viewer : SDL3, Dear ImGui, ImPlot",
    "dependencies": [
      { "name": "sdl3", "default-features": false,
        "features": [
          { "name": "x11", "platform": "linux" },
          { "name": "vulkan", "platform": "linux" }
        ] },
      { "name": "imgui", "features": [ "sdlgpu3-binding" ] },
      "implot"
    ]
  }
}
```

Dans le `CMakeLists.txt` racine, entre `cmake_minimum_required` et `project()` :

```cmake
option(BIOME_BUILD_VIEWER "Construire le visualiseur (SDL3, Dear ImGui, ImPlot)" OFF)
if(BIOME_BUILD_VIEWER)
  list(APPEND VCPKG_MANIFEST_FEATURES "viewer")
endif()
```

C'est la forme de l'exemple officiel (C5).

### Pourquoi avant `project()`
Le fichier toolchain de vcpkg est lu pendant `project()`. C'est lui qui lance `vcpkg install`, avec un `--x-feature=` par élément de `VCPKG_MANIFEST_FEATURES` (C1). Après `project()`, la liste n'est plus lue et `find_package(SDL3)` échoue.

### Effet de `-D`, d'un preset et d'un cache existant
| Cas | Effet |
|---|---|
| `-DBIOME_BUILD_VIEWER=ON`, ou `cacheVariables` d'un preset | la valeur est dans le cache avant la lecture du `CMakeLists.txt` : `option()` la garde |
| Dossier déjà configuré à `OFF`, puis `-D…=ON` | `vcpkg install` est relancé avec l'option ; pas besoin de `--fresh` |
| Retour à `OFF` | `vcpkg install` est relancé sans l'option et retire du dossier `vcpkg_installed` les paquets en trop |
| Nouvelle configuration sans `-D` | l'ancienne valeur du cache reste |
| `-DVCPKG_MANIFEST_FEATURES=…` en plus | `list(APPEND)` part de la valeur du cache et n'écrit qu'une variable normale : rien ne s'accumule |

Pour les lignes 2 et 3 : le toolchain est relu à chaque configuration (C6), et l'installation ajoute ou retire des paquets pour suivre le manifeste (C5). Déduit du code et de la documentation, non essayé.

### `"default-features": false` dans une feature
**La place ne change rien.** vcpkg met bout à bout les dépendances du manifeste et celles des features demandées, puis les traite toutes comme directes (C2, `get_manifest_dependencies`).

**Mais ce réglage ne résiste pas à `imgui` : constaté** (E1), que `sdl3` soit déclaré dans la feature ou au premier niveau. La recette `imgui` déclare `"sdl3"` tout court dans `sdl3-binding` et `sdlgpu3-binding` (C1). Or une dépendance entre recettes qui garde les options par défaut les rétablit :
- dans le code, `resolve_stack` appelle `require_port_defaults` quelle que soit l'origine de la demande ;
- un test de vcpkg le fixe : « version install transitive default features », second cas (C2) ;
- la référence de `vcpkg.json` le dit aussi (C5).

**Désaccord entre sources** : la page « Default features » conseille de déclarer la dépendance directement pour couper ses options, sans cette réserve (C5). Le code et son test l'emportent.

**Taille du plan sous Linux**, outils et trois dépendances de tests compris :

| Cas | Constaté (E1) | Calculé | Options de `sdl3` constatées |
|---|---|---|---|
| Sans la feature | **7** | 7 | pas de `sdl3` |
| `--x-feature=viewer`, manifeste ci-dessus seul | **77** | 67 | alsa, dbus, liburing, pipewire, pulseaudio, udev, vulkan, wayland, x11 |
| Idem, avec `imgui` modifiée | **36** | 36 | vulkan, x11 |
| Idem, avec `imgui` modifiée et sans `x11` | **10** | 10 | vulkan |

- **Écart non expliqué** : mon calcul donne 10 paquets de moins que l'essai dans le deuxième cas. Le nombre constaté fait foi. Comparer la liste du plan à celle du calcul trancherait.
- **Ce que le visualiseur ajoute** aux 7 paquets déjà là : 70, 29 ou 3.
- **Sans les dépendances de tests**, calculé seulement : 33 recettes avec `imgui` modifiée, 5 sans `x11`. L'ancien « 64 » est sous-estimé, du même écart sans doute.
- **Windows** : 5 recettes sans les dépendances de tests, dans tous les cas, car les options par défaut de `sdl3` ne visent que Linux. Calculé, non essayé.

**Installation réelle, options par défaut** : elle a échoué dans l'environnement d'essai, où les miroirs GNU sont inaccessibles (automake, pour `vcpkg-make`). **Cela ne dit rien de la CI.** D'après le calcul, `vcpkg-make` reste dans le plan avec `x11`, et en disparaît sans `x11`.

**Remède : constaté au plan** (E1, avec `--overlay-ports`). Copier `ports/imgui` dans le dépôt, par exemple `cmake/vcpkg-ports/imgui/`, et y remplacer chaque `"sdl3"` par `{ "name": "sdl3", "default-features": false }`. Le déclarer dans un `vcpkg-configuration.json` à la racine ; **cette voie-là n'est pas essayée** :

```json
{ "overlay-ports": [ "./cmake/vcpkg-ports" ] }
```

- Sans `default-registry`, c'est encore `builtin-baseline` qui fixe les versions (C5).
- Coût : cette copie est à refaire quand on change de commit vcpkg.
- **Sans `x11`** : SDL garde `offscreen`, qui suffit à compiler et à dessiner sans fenêtre, mais le programme n'ouvre pas de fenêtre sous Linux. La recette l'accepte avec un avertissement (C1). Une seconde feature, par exemple `viewer-x11`, servirait à qui veut une fenêtre sous Linux.

**Statut** :
- **vérifié et constaté au plan** : la forme de la feature, le retour des options par défaut, le remède par `--overlay-ports` ;
- **vérifié dans la documentation, non essayé** : `vcpkg-configuration.json`, `VCPKG_MANIFEST_FEATURES` depuis CMake, le passage de `OFF` à `ON` et retour ;
- **à vérifier** : l'installation et la compilation réelles, dans tous les cas.

## 2. Windows
**Compilation**

| Compilateur | Ce qui est établi | Statut |
|---|---|---|
| Visual Studio 2026 | La CI de vcpkg, à ce commit, installe Visual Studio 2026 **18.12** et construit `x64-windows`. Les listes d'échecs connus ne citent ni `sdl3`, ni `imgui`, ni `implot` pour Windows (C1) | vérifié pour 18.12 |
| MSVC 19.51 (le PC) | une version d'outils plus ancienne que 18.12 ; rien ne laisse prévoir un échec, aucune preuve directe | à vérifier |
| Visual Studio 2022 (la CI) | SDL construit sa variante GDK sur `windows-2022` (C3) ; rien trouvé sur les recettes vcpkg elles-mêmes | à vérifier |

ImGui compile aussi son exemple SDL3 + SDL GPU sous Windows, sur `windows-2025` (C4). L'absence dans une liste d'échecs connus est un bon indice, pas un journal de compilation réussi.

**Copie de `SDL3.dll` : automatique.** Avec le triplet `x64-windows`, `sdl3` est une DLL ; `imgui` et `implot` sont toujours statiques (C1). Le toolchain redéfinit `add_executable` et ajoute après l'édition de liens une étape qui copie les DLL dont le programme dépend (`VCPKG_APPLOCAL_DEPS`, actif par défaut, C1 et C5).
- En Debug, elle prend la DLL de `debug/bin`. Le nom reste `SDL3.dll` : SDL ne définit pas de suffixe de débogage (C3).
- Ne pas mélanger les deux : chaque configuration a son dossier, ce que fait le générateur Visual Studio.

**Points d'attention**
- **Point d'entrée** : inclure `<SDL3/SDL_main.h>` dans **un seul** fichier, celui de `main`. SDL3 n'a plus de bibliothèque `SDLmain` à lier (C3).
- **Plusieurs Visual Studio** : vcpkg prend le plus récent ([[Compiler sous Windows avec Visual Studio 2026]]).
- Aucun autre problème connu trouvé ; la recherche dans les tickets de vcpkg n'a pas pu être faite (accès refusé).

## 3. Cibles CMake
```cmake
find_package(SDL3 CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(implot CONFIG REQUIRED)
target_link_libraries(biome-viewer PRIVATE SDL3::SDL3 imgui::imgui implot::implot)
```

- **Pas de cible par binding** : `imgui_impl_sdl3.cpp` et `imgui_impl_sdlgpu3.cpp` sont compilés dans `imgui::imgui`. Leurs en-têtes s'incluent sans dossier : `#include <imgui_impl_sdl3.h>`, `#include <imgui_impl_sdlgpu3.h>`.
- `imgui::imgui` entraîne `SDL3::SDL3`, et `implot::implot` entraîne `imgui::imgui`. Citer les trois reste plus clair.
- `SDL3::SDL3` désigne la version partagée ou statique, selon le triplet (C3).
- Ces `find_package` vont sous `if(BIOME_BUILD_VIEWER)`, après `project()`.

**Statut : vérifié** (lu dans les recettes, C1).

## 4. Dessiner sans carte graphique ni fenêtre
**Oui, d'après le code**, pour les deux systèmes. Créer le GPU exige seulement que la vidéo de SDL soit initialisée ; aucune fenêtre n'est demandée (C3).

| Pilote vidéo | Linux (Vulkan) | Windows (Direct3D 12) |
|---|---|---|
| `offscreen` | **oui**, si `libvulkan.so.1` et un pilote Vulkan (Mesa) sont installés | oui : Direct3D 12 ne consulte pas le pilote vidéo |
| `dummy` | **non** : sans fonction Vulkan, SDL écarte ce GPU | oui, pour la même raison |

### Suite d'appels
1. `SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen")`, puis `SDL_Init(SDL_INIT_VIDEO)`.
2. `SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXBC, debug, nullptr)`. Pour le journal : `SDL_GetGPUDeviceDriver`, et le nom de la carte par `SDL_GetGPUDeviceProperties` et `SDL_PROP_GPU_DEVICE_NAME_STRING`.
3. `SDL_CreateGPUTexture`, usage `SDL_GPU_TEXTUREUSAGE_COLOR_TARGET`, format `SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM`.
4. `SDL_CreateGPUTransferBuffer`, usage `SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD`, taille largeur × hauteur × 4.
5. ImGui : `ImGui_ImplSDLGPU3_Init` avec `ColorTargetFormat` égal au format de la texture. Sans fenêtre, ne pas utiliser `imgui_impl_sdl3` : remplir soi-même `io.DisplaySize` et `io.DeltaTime`.
6. `SDL_AcquireGPUCommandBuffer`, `ImGui_ImplSDLGPU3_PrepareDrawData`, `SDL_BeginGPURenderPass` sur la texture, `ImGui_ImplSDLGPU3_RenderDrawData`, `SDL_EndGPURenderPass`.
7. `SDL_BeginGPUCopyPass`, `SDL_DownloadFromGPUTexture`, `SDL_EndGPUCopyPass`.
8. `SDL_SubmitGPUCommandBufferAndAcquireFence`, puis `SDL_WaitForGPUFences`. **Cette attente est obligatoire** : avant elle, les pixels ne sont pas garantis. Sous Direct3D 12, c'est aussi là que SDL remet en place les lignes réalignées (C3).
9. `SDL_MapGPUTransferBuffer` et lecture. Avec `pixels_per_row` à 0, les lignes se suivent sans trou.

### Variables d'environnement
| Variable | Rôle |
|---|---|
| `SDL_VIDEO_DRIVER=offscreen` | pilote vidéo ; l'ancien nom `SDL_VIDEODRIVER` est encore lu |
| `SDL_GPU_DRIVER=vulkan` ou `direct3d12` | impose l'API graphique ; une API absente fait échouer la création |

Ne pas activer `SDL_PROP_GPU_DEVICE_CREATE_VULKAN_REQUIRE_HARDWARE_ACCELERATION_BOOLEAN` : il écarte les pilotes logiciels. Il est éteint par défaut (C3).

### WARP sur `windows-2022`
- SDL demande à Windows la carte n° 0, par ordre de performance, **sans écarter les cartes logicielles** (C3). Microsoft classe cartes externes, dédiées, puis intégrées, et ne dit rien des logicielles (W2).
- Depuis Windows 8, la carte logicielle de Microsoft figure dans la liste, et WARP accepte Direct3D 12 aux niveaux 12_0 et 12_1 depuis Windows 10 1709 (W1). L'image `windows-2022` est plus récente (10.0.20348, C7).
- Donc, **déduit** : WARP est choisi sans réglage s'il est seul.
- Indice indirect : une CI publique vérifie, sur `windows-latest`, que la carte est « Microsoft Basic Render Driver » (W3). Ce n'est ni SDL, ni `windows-2022`.

**Échecs possibles**
- SDL exige aussi le *Resource Binding Tier* 2 ; le niveau de WARP sur cette image n'a pas été trouvé. Si c'est le blocage, `SDL_PROP_GPU_DEVICE_CREATE_D3D12_ALLOW_FEWER_RESOURCE_SLOTS_BOOLEAN` lève l'exigence.
- N'annoncer que `DXIL`, comme l'exemple d'ImGui, ajoute une exigence inutile (modèle de shader 6.0). Annoncer `DXBC`.
- Ouvrir une **fenêtre** avec `offscreen` sous Windows échoue : Direct3D 12 veut une vraie fenêtre Windows.
- Un projet Rust a préféré installer Mesa sur les machines Windows de GitHub, pour Vulkan et OpenGL (W4). C'est un repli possible, plus lourd.

**Statut : vérifié** dans le code pour la suite d'appels et les pilotes ; **à vérifier** : toute exécution.

## 5. Mesurer la fluidité
`SDL_ClaimWindowForGPUDevice` démarre toujours avec la synchronisation verticale. Pour la couper, **après** cet appel :

```cpp
if (SDL_WindowSupportsGPUPresentMode(device, window, SDL_GPU_PRESENTMODE_IMMEDIATE)) {
  SDL_SetGPUSwapchainParameters(device, window,
      SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_IMMEDIATE);
}
```

| Mode | Direct3D 12 | Vulkan |
|---|---|---|
| `VSYNC` | toujours | toujours |
| `IMMEDIATE` : sans attente, l'image peut se déchirer | SDL répond toujours oui | selon la carte et la fenêtre |
| `MAILBOX` : sans déchirure, l'image en attente est remplacée | SDL répond toujours oui | selon la carte et la fenêtre |

- **Backend `imgui_impl_sdlgpu3`** : rien à régler. Son champ `PresentMode` ne sert qu'aux fenêtres secondaires (« Only used in multi-viewports mode », C4).
- **Ce que l'on mesure** : sans synchronisation, le rythme des images inclut le processeur et la carte, avec 2 images en vol par défaut. Chronométrer aussi à part la préparation de l'image, avant `SDL_WaitAndAcquireGPUSwapchainTexture`, qui peut attendre la carte.
- Cette fonction peut réussir en rendant une texture nulle, par exemple fenêtre réduite : sauter alors l'image, et ne pas la compter.
- Créer le GPU **sans** mode de débogage pour mesurer. L'exemple d'ImGui l'active.
- Avis : garder `VSYNC` par défaut et n'utiliser `IMMEDIATE` que pour une option de mesure ; sinon le programme dessine sans limite et chauffe le portable.

**Statut : vérifié** (code et en-tête) ; **à vérifier** : le résultat sur le PC.

## 6. Écrans à 125 % ou 150 %
**Ce que SDL fait seul.** Au démarrage de la vidéo, il déclare à Windows que le programme gère lui-même l'échelle de chaque écran. Windows n'étire donc pas l'image : pas de flou, et pas de manifeste à écrire. En contrepartie, **tout est petit** tant que nous n'agrandissons pas (C3).

Sous Windows, les coordonnées de fenêtre sont déjà des pixels : densité 1,0 et échelle 1,25 ou 1,5. La souris n'a rien à convertir.

**Ce que nous devons faire**
1. Créer la fenêtre avec `SDL_WINDOW_HIGH_PIXEL_DENSITY` : sans effet sous Windows, utile ailleurs.
2. Lire l'échelle : `SDL_GetWindowDisplayScale(window)`, ou `SDL_GetDisplayContentScale` avant que la fenêtre existe.
3. Multiplier la taille de la fenêtre, en la limitant à `SDL_GetDisplayUsableBounds` : 1280 × 1,5 fait déjà 1920 pixels.
4. Régler ImGui **avant** de charger une police :

```cpp
ImGuiStyle& style = ImGui::GetStyle();
style.FontSizeBase = 16.0f;        // 13 par défaut
style.ScaleAllSizes(scale);        // marges et épaisseurs, pas la police
style.FontScaleDpi = scale;        // police
io.Fonts->AddFontDefaultVector();  // police intégrée qui s'agrandit proprement
```

5. Sur `SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED` (autre écran, ou réglage changé), repartir d'un `ImGuiStyle` neuf, puis refaire ces réglages. `ScaleAllSizes` multiplie les valeurs en place : l'appeler deux fois cumule.

**À savoir**
- **Police nette à toute taille** : depuis ImGui 1.92, les caractères sont redessinés à la taille demandée si le backend le permet, ce que fait `imgui_impl_sdlgpu3`. Plus besoin de reconstruire l'atlas.
- **Deux polices intégrées** : `AddFontDefault()` choisit la police matricielle sous 15 pixels et la police vectorielle au-dessus. Demander la vectorielle évite que l'aspect change selon l'écran.
- **Accents français** : les deux polices ont é, è, ê, à, ç, ù, É, « », ° et ². Il leur **manque** œ, l'apostrophe courbe ’, les tirets – et —, les points de suspension … et la flèche →. Vérifié en lisant la table de caractères des polices contenues dans `imgui_draw.cpp`. Éviter ces signes, ou charger une autre police.
- **Dans notre code** : exprimer les tailles en multiples de `ImGui::GetFontSize()`, conseil de la FAQ d'ImGui. L'épaisseur des traits et la zone de clic des disques suivent aussi l'échelle.
- **ImPlot** a son propre style, que `ScaleAllSizes` ne touche pas (déduit du code).

**Statut : vérifié** (documentation et code) ; **à vérifier** : la lisibilité, à l'œil, sur le PC.

## Points incertains et essai qui tranche
| # | Point | Essai |
|---|---|---|
| 1 | Écart entre 77 constatés et 67 calculés | comparer la liste des paquets du plan à celle du calcul |
| 2 | Recette `imgui` modifiée, déclarée par `vcpkg-configuration.json` | `vcpkg install --dry-run --x-feature=viewer` sans `--overlay-ports` : 36 paquets, ou 10 sans `x11` |
| 3 | Installation et compilation réelles avec `imgui` modifiée, avec et sans `x11` | `vcpkg install` complet, là où les miroirs GNU répondent pour le cas `x11` |
| 4 | Dessin avec Mesa | une image relue, avec `SDL_VIDEO_DRIVER=offscreen` |
| 5 | WARP sur `windows-2022` | même programme dans le job `windows` ; afficher le nom de la carte |
| 6 | Visual Studio 2022, et MSVC 19.51 | la CI, puis le PC |
| 7 | `OFF` puis `ON` puis `OFF` dans le même dossier | trois configurations de suite, en regardant `vcpkg_installed` |
| 8 | Fluidité et lisibilité | sur le PC, à 100, 125 et 150 % |

## Conséquences pour la fiche de tranche
- **Fichiers gelés à déclarer** : `vcpkg.json`, `CMakeLists.txt`, `.github/workflows/ci.yml`, et si le remède est retenu `vcpkg-configuration.json` et la recette `imgui` copiée.
- **À décider** : 70 paquets de plus sous Linux, ou une recette `imgui` à nous. Avis : la recette à nous, et **pas de `x11` en CI**, ce qui n'ajoute que 3 paquets (constaté au plan).
- **Cache de la CI** : sa clé ne dépend que du commit de vcpkg et de `vcpkg.json`. Les jobs avec et sans visualiseur partageraient la même clé, et le premier à enregistrer l'emporterait. Ajouter à la clé un suffixe, et l'empreinte des recettes copiées. Le job `integrite` utilise la même clé que `linux`.
- **Paquets Ubuntu** : aucun paquet graphique pour compiler sans `x11` (à confirmer par l'essai 3) ; `mesa-vulkan-drivers` pour dessiner.
- **Annoncer `SPIRV | DXBC`** à la création du GPU.
- **Option de mesure** dans `biome-viewer` : mode `IMMEDIATE`, sans débogage, avec le nom de la carte et le temps de préparation affichés.
- **Textes de l'interface** : sans œ, ’, –, —, … ni →, tant que la police intégrée est utilisée.
- **README** : `-DBIOME_BUILD_VIEWER=ON` à la configuration ; aucune copie de DLL à faire.

## Liens
[[Visualiseur - SDL3, Dear ImGui, ImPlot]] · [[ADR-0057 Visualiseur séparé et facultatif]] · [[Compiler sous Windows avec Visual Studio 2026]]
