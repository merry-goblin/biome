# app-viewer — instructions pour Claude

**Couche 4.** `biome-viewer` : fenêtre, clavier, dessin. Construit seulement avec `-DBIOME_BUILD_VIEWER=ON`.

## Contrat
- Fiche `conception/07 Tranches/T1.2 - Visualiseur sur le monde de particules.md`, section 1, « Le programme » ; `conception/06 Décisions/ADR-0057 Visualiseur séparé et facultatif.md`
- Faits d'outil : `conception/08 Références/Visualiseur - compléments pour T1.2.md` et `conception/08 Références/Visualiseur - SDL3, Dear ImGui, ImPlot.md`

## Dépendances autorisées
`viewer` et ce dont elle dépend ; SDL3, Dear ImGui, ImPlot.

## Invariants
- Aucune règle de simulation, aucun calcul qui pourrait se tester dans `libs/viewer`.
- La fenêtre et la mire dessinent par la même fonction.

## Commandes
- Tests : `ctest --preset release -R "^biome-viewer:"`, construit avec le visualiseur. « Skipped » : aucune carte graphique.
- Analyse statique de `apps/viewer` : dans un dossier construit avec le visualiseur.

## Pièges connus
- Clavier et souris se lisent dans Dear ImGui, pas dans `SDL_Event`.
- `Measurement` (`src/measure.cpp`) n'a aucun test : relire avec soin tout changement.
- Panneau : 25 caractères par ligne au plus, sinon il cache le monde.
- Essai de la fenêtre sous Linux : il faut une SDL avec X11 (pas celle de `vcpkg.json`), Xvfb et `xdotool`.
- `<SDL3/SDL_main.h>` dans `main.cpp` seulement. Il donne des arguments en UTF-8, sous Windows aussi.
- `ImGui_ImplSDLGPU3_PrepareDrawData` avant d'ouvrir la passe de rendu. Annoncer `SPIRV | DXBC` à la création du GPU.
- Lire les pixels seulement après `SDL_WaitForGPUFences`.
- Textes affichés sans œ, ’, –, —, … ni → : la police intégrée ne les a pas.
- clang-tidy refuse les fonctions à nombre d'arguments variable : `ImGui::TextUnformatted` et un texte déjà fait, pas `ImGui::Text`.
