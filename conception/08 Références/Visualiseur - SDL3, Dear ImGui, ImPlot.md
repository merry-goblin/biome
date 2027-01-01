---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-30
---
# Visualiseur : SDL3, Dear ImGui, ImPlot (référence d'outil pour le palier 1)

Fiche demandée pour `app-viewer` ([[Applications]], [[Feuille de route]], P1). Sources consultées le **2026-12-30**. Elle vaut pour **SDL 3.4.22, Dear ImGui 1.93.1, ImPlot 1.1**, les versions du `builtin-baseline` de `vcpkg.json`.

**Complétée et corrigée le 2027-01-01** par [[Visualiseur - compléments pour T1.2]] : option du manifeste, Windows, cibles CMake, dessin sans fenêtre, synchronisation verticale, écrans à forte densité.

**Comment lire les statuts.** S1 à S4 (code et recettes) ont été lus directement, aux commits indiqués ; rien n'a été exécuté. Les pages web (S5 à S12) ont été lues à travers un outil qui répond à des questions sur la page, parfois depuis une copie en cache. « Déduit du code » : lu dans le code, jamais essayé.

## L'essentiel
1. Les trois paquets sont dans vcpkg et vont ensemble. **Piège : sous Linux, les options par défaut de `sdl3` ne compilent pas Vulkan, donc aucun pilote SDL GPU.** Il faut demander l'option `vulkan`.
2. **Aucun shader à écrire** pour le palier 1 : ceux d'ImGui sont fournis compilés, et quelques milliers de disques tiennent dans ses listes de dessin.
3. En CI, compiler et tester la logique est simple. Dessiner sans carte graphique semble possible (Mesa sous Linux, WARP sous Windows), mais **reste à essayer**.
4. La GTX 1060 et le GPU du 4650U satisfont les exigences de SDL GPU avec Direct3D 12.

## Sources
| Id | Source | Type | Où |
|---|---|---|---|
| S1 | vcpkg, commit `cdf9806d2285` (2026-12-09) : `ports/{sdl3,imgui,implot,sdl3-shadercross,libx11,wayland,alsa…}` | officiel (code) | https://github.com/microsoft/vcpkg |
| S2 | SDL, `release-3.4.22`, commit `4efb4a0d95e8` : `include/SDL3/SDL_gpu.h`, `src/gpu/`, `src/video/{dummy,offscreen}/`, `CMakeLists.txt` | officiel (code) | https://github.com/libsdl-org/SDL |
| S3 | Dear ImGui, `v1.93.1`, commit `1ddd7ee13d12` : `backends/imgui_impl_sdlgpu3.*`, `backends/sdlgpu3/`, `imgui_draw.cpp`, `examples/` | officiel (code) | https://github.com/ocornut/imgui |
| S4 | ImPlot, `v1.1`, commit `819f20063945` | officiel (code) | https://github.com/epezent/implot |
| S5 | vcpkg, « Concept: Default features » | officiel | https://learn.microsoft.com/vcpkg/concepts/default-features |
| S6 | Microsoft, « WARP Guide » | officiel | https://learn.microsoft.com/en-us/windows/win32/direct3darticles/directx-warp |
| S7 | Microsoft, « Hardware Feature Levels » (Direct3D 12) | officiel | https://learn.microsoft.com/en-us/windows/win32/direct3d12/hardware-feature-levels |
| S8 | Ubuntu 24.04, paquet `mesa-vulkan-drivers` | officiel | https://packages.ubuntu.com/zh-tw/noble/libs/mesa-vulkan-drivers |
| S9 | Wikipedia, « Feature levels in Direct3D » | **non officiel** | https://en.wikipedia.org/wiki/Feature_levels_in_Direct3D |
| S10 | Notebookcheck, « Radeon RX Vega 6 (Ryzen 4000) » | **non officiel** | https://www.notebookcheck.net/AMD-Radeon-RX-Vega-6-Ryzen-4000-GPU-Benchmarks-and-Specs.453149.0.html |
| S11 | Guru3D, fin des pilotes Pascal (591.44) | **non officiel** | https://www.guru3d.com/story/nvidia-has-ended-windows-support-for-maxwell-and-pascal-gpus-with-driver-59144/ |
| S12 | Workflow `build-vulkan.yml` de llama.cpp, lu sur une copie tierce | **non officiel** | https://huggingface.co/datasets/echodict/llama.cpp/blob/main/.github/workflows/build-vulkan.yml |

## 1. Versions et options dans vcpkg
| Paquet | Version | Ce qu'il faut demander |
|---|---|---|
| `sdl3` | 3.4.22 | sous Linux : `x11` (et `wayland` au besoin) **et `vulkan`** ; sous Windows : rien (Direct3D 12 est compilé d'office) |
| `imgui` | 1.93.1 | `sdlgpu3-binding`, qui entraîne `sdl3-binding` ; `docking-experimental` est facultatif |
| `implot` | 1.1 | aucune option |

- **Vulkan** (S1, S2) : l'option `vulkan` de `sdl3` commande `SDL_VULKAN` et ne figure pas dans ses options par défaut. Or SDL ne compile son pilote GPU Vulkan que si `SDL_VULKAN` est actif, et c'est le seul possible sous Linux. L'option `sdlgpu3-binding` d'ImGui ne la demande pas. Sans elle, tout compile, puis la création du GPU échoue à l'exécution.
- **Options par défaut** (S1) : sous Linux, `sdl3` tire aussi le son, D-Bus, udev, PipeWire, PulseAudio, inutiles ici. Pour les couper, il faut déclarer `sdl3` **directement** dans `vcpkg.json` avec `"default-features": false` ; c'est impossible pour une dépendance indirecte (S5). **Corrigé le 2027-01-01 : cela ne suffit pas** (constaté par un essai). La recette `imgui` redemande `sdl3` avec ses options par défaut, et vcpkg les rétablit ; il faut en plus une recette `imgui` modifiée ([[Visualiseur - compléments pour T1.2]], section 1). Forme proposée, essayée au plan d'installation seulement (`--dry-run`) :

```json
{ "name": "sdl3", "default-features": false,
  "features": [ { "name": "x11", "platform": "linux" }, { "name": "vulkan", "platform": "linux" } ] },
{ "name": "imgui", "features": [ "sdlgpu3-binding" ] },
"implot"
```

- **ImPlot 1.1 avec ImGui 1.93.1** : les trois fichiers source d'ImPlot passent la vérification de syntaxe (`g++ 13.3 -std=c++20 -fsyntax-only`) avec les en-têtes d'ImGui 1.93.1. Pas d'édition de liens ni d'essai sous MSVC.

**Statut : vérifié** pour les versions, les options et la syntaxe ; **à vérifier** : le manifeste ci-dessus.

## 2. Shaders et dessin de milliers de disques
**Avec `imgui_impl_sdlgpu3` : aucun shader à écrire** (S3). `imgui_impl_sdlgpu3_shaders.h` les contient déjà compilés : SPIR-V (Vulkan), DXBC (Direct3D 12), formats Metal. Deux points d'usage :
- appeler `ImGui_ImplSDLGPU3_PrepareDrawData()` **avant** d'ouvrir la passe de rendu, sinon rien n'est envoyé au GPU ;
- créer le GPU en annonçant `SPIRV | DXBC`. L'exemple d'ImGui annonce `DXIL` alors que ses shaders Direct3D 12 sont en DXBC. Déduit du code : cela marche si la carte accepte aussi DXIL, mais annoncer DXBC est plus juste.

**Limite d'indices : levée.** Les indices restent sur 16 bits, mais le module gère `VtxOffset` : ImGui ouvre une nouvelle commande de dessin tous les 65 536 sommets (S3).

**Coût en géométrie** d'un `AddCircleFilled` avec les réglages par défaut (erreur 0,30 px, bords adoucis). Pour N côtés : 2N sommets de 20 octets et 3(3N − 2) indices de 2 octets. Calcul fait d'après le code, **pas mesuré** :

| Rayon à l'écran | Côtés | Sommets | Indices | 5 000 disques, par image |
|---|---|---|---|---|
| 3 px | 8 | 16 | 66 | 80 000 sommets, 2,3 Mo |
| 4 à 8 px | 12 | 24 | 102 | 120 000 sommets, 3,4 Mo |
| 10 à 15 px | 16 | 32 | 138 | 160 000 sommets, 4,6 Mo |
| 20 à 30 px | 24 | 48 | 210 | 240 000 sommets, 6,9 Mo |

- Avis : c'est **réaliste pour quelques milliers de disques**. Le travail est surtout côté processeur, refait et renvoyé à chaque image.
- ImGui n'écarte pas ce qui est hors de l'écran (commentaire de `ImDrawList`, S3) : ne lui donner que les disques visibles.
- Si c'est trop lent, avant tout shader : une image de disque dessinée par `AddImage`, 4 sommets et 6 indices par disque.

**Un pipeline instancié à nous** demanderait (S2) :
- un tampon par instance (`SDL_GPU_VERTEXINPUTRATE_INSTANCE`) : position, rayon, couleur ;
- deux shaders, **dans un format par système** : SPIR-V pour Vulkan, DXBC (SM 5.1) ou DXIL (SM 6.0) pour Direct3D 12 ;
- un outil de compilation : `glslc` puis `shadercross` (la voie d'ImGui, S3), ou `shadercross` depuis du HLSL. vcpkg a `sdl3-shadercross` 3.0.0-preview2, une **préversion**, qui dépend de `directx-dxc` et `spirv-cross` (S1) ;
- le plus simple : ranger dans le dépôt les shaders compilés, avec leur source et la commande, comme le font SDL et ImGui ; la CI n'a alors besoin d'aucun outil.

**Statut : vérifié** pour les shaders fournis, les limites et les formats ; **à vérifier** : la fluidité, par une mesure sur les deux ordinateurs.

## 3. CI sans écran ni carte graphique
**Pilotes vidéo de SDL** (S2), choisis par la variable d'environnement `SDL_VIDEO_DRIVER` ; les deux sont compilés d'office et ne servent que si on les demande :

| Pilote | Fenêtre et événements | SDL GPU sous Linux | SDL GPU sous Windows |
|---|---|---|---|
| `dummy` | oui, factices | **non** : le pilote Vulkan refuse de démarrer | création sans fenêtre non exclue par le code ; pas de rendu dans une fenêtre (il faut une vraie fenêtre Windows) |
| `offscreen` | oui, factices | oui, si `libvulkan.so.1` et un pilote Vulkan sont installés | comme `dummy` |

- **Rendu logiciel, Linux** : SDL accepte par défaut les pilotes Vulkan logiciels et cite Lavapipe, de Mesa (S2). Paquet Ubuntu 24.04 : `mesa-vulkan-drivers`, qui installe aussi `libvulkan1` (S8). llama.cpp fait tourner ainsi des tests Vulkan sur `ubuntu-24.04`, avec un Mesa plus récent venu d'un dépôt tiers (S12).
- **Rendu logiciel, Windows** : WARP exécute Direct3D 12 sans carte graphique, y compris sur un serveur, et apparaît dans la liste des cartes (S6) ; niveaux 12_0 et 12_1 depuis Windows 10 1709. SDL prend la première carte de la liste (S2), donc WARP en principe s'il est seul. **Aucune source trouvée** pour `windows-2022` de GitHub Actions.
- **Paquets de compilation, Linux** (messages des recettes, S1) : pour `x11`, `libx11-dev libxext-dev libxcursor-dev libxi-dev libxfixes-dev libxrandr-dev libxrender-dev libxtst-dev` ; pour `wayland`, `libwayland-dev libxkbcommon-dev libegl-dev` ; pour `udev`, `libudev-dev` ; pour `alsa`, `autoconf libtool`. Les bibliothèques X11 et Wayland viennent du système : leurs recettes vcpkg n'installent rien.
- **Coût par vcpkg** : pas de durée trouvée, donc un compte de recettes, dépendances et outils compris, calculé sur S1 :

| Cas | Recettes |
|---|---|
| Windows | 5 |
| Linux, options par défaut | 64 par ce calcul, **sous-estimé** : un essai du 2027-01-01 donne 77 paquets, dépendances de tests comprises, là où le calcul en donne 67 (dont glib, openssl, pulseaudio, pipewire, dbus) |
| Linux, `sdl3` avec `x11` et `vulkan` seulement | 33, dont beaucoup sont vides ; **seulement avec une recette `imgui` modifiée** (corrigé le 2027-01-01). Essai : 36 paquets, dépendances de tests comprises, comme le calcul |

Le cache de `ci.yml` a pour clé le contenu de `vcpkg.json` : le prix se paie à chaque changement de ce fichier, dans les trois jobs Linux et le job Windows.

| Testable automatiquement | Pas testable automatiquement |
|---|---|
| Compilation et liens sur les deux systèmes | Fluidité et temps par image sur les vraies cartes |
| Logique sans SDL : caméra, conversion écran ↔ monde, choix de l'organisme cliqué, contrôle du temps, commandes émises | Défauts d'un vrai pilote |
| Interface ImGui sans affichage (`example_null` crée un contexte sans fenêtre ni graphique, S3) | Lisibilité, couleurs, confort : c'est Alexandre qui regarde |
| À essayer : une image rendue dans une texture puis relue (`offscreen` + Mesa, ou WARP) | Présentation à l'écran, plusieurs écrans, mise à l'échelle |

**Statut : vérifié** pour les pilotes, les paquets et les recettes ; **à vérifier** : tout rendu logiciel en CI, et les durées.

## 4. Matériel sous Windows 11
SDL GPU avec Direct3D 12 exige Windows 10 ou plus, le niveau de fonctionnalités 11_0 et le *Resource Binding Tier* 2 (S2). Un niveau 12_0 ou 12_1 garantit ce Tier 2 (S7).

| Carte | Niveau | Conclusion |
|---|---|---|
| GTX 1060 (Pascal) | 12_1 (S9) | convient |
| GPU du Ryzen 5 PRO 4650U (Vega 6, 384 unités) | 12_1 (S10) | convient ; mémoire partagée avec le processeur (S10) |

- SDL essaie Direct3D 12 avant Vulkan, et prend la carte la plus performante, sauf demande d'économie d'énergie (S2).
- Pilotes de la GTX 1060 : plus que des correctifs de sécurité trimestriels, jusqu'en octobre 2028 (S11). Un défaut graphique ne sera sans doute pas corrigé par NVIDIA.
- Textures envoyées par Direct3D 12 : sur du matériel ancien ou intégré, aligner les lignes sur 256 octets et les départs sur 512, sinon SDL fait une copie de plus (S2).

**Statut : partiellement vérifié** : exigences de source officielle, niveaux des deux cartes de source non officielle.

## Points incertains et essai qui tranche
1. Rendu par Mesa sur `ubuntu-24.04` : un job d'essai avec `offscreen`, une image relue.
2. WARP sur `windows-2022` : même essai ; afficher le nom de la carte choisie.
3. Durée de compilation par vcpkg : première exécution sans cache, avec et sans les options par défaut.
4. Fluidité avec 5 000 disques : mesurer sur le portable, le moins puissant des deux.
5. Niveaux des cartes : `dxdiag` sur chaque ordinateur, ligne « Niveaux de fonctionnalité ».
6. SDL et ImGui sous `asan` et `tsan` : rien de cherché ici.

## Conséquences pour la spécification
- `vcpkg.json`, `.github/` et les `CMakeLists.txt` sont **gelés** : les changer se déclare à la porte, dans une tranche d'outillage.
- Rendre le visualiseur facultatif à la configuration (option CMake et option de manifeste vcpkg) éviterait de payer SDL dans tous les jobs ; à décider par l'architecte.
- Séparer une bibliothèque sans SDL (caméra, sélection, contrôle du temps, commandes), testée partout, et une couche mince SDL et ImGui, seulement compilée en CI.
- Commencer par les listes de dessin d'ImGui, derrière une interface de rendu à nous ; pipeline instancié si la mesure le demande, ou au palier 10.
