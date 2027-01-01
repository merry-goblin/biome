# app-viewer

**Couche 4.** `biome-viewer` ouvre une fenêtre et montre un monde qui vit. La logique est dans `libs/viewer` ; ici, seulement la fenêtre, le clavier et le dessin.

État : livré (tranche T1.2). Windows reste à voir en CI et sur le portable.

## Compiler
Le visualiseur est facultatif : il apporte SDL3, Dear ImGui et ImPlot, que vcpkg compile la première fois. Dans Git Bash, avec Visual Studio 2026 :
```sh
cmake --preset win-release -G "Visual Studio 18 2026" --fresh -DBIOME_BUILD_VIEWER=ON
cmake --build --preset win-release
build/win-release/apps/viewer/Release/biome-viewer
```
Avec Visual Studio 2022 : la première ligne sans `-G "Visual Studio 18 2026"`. `SDL3.dll` est copiée à côté du programme toute seule.

Sous Linux, le programme se compile et dessine dans un fichier (`--image`), mais n'ouvre pas de fenêtre : `vcpkg.json` ne demande pas `x11` (`conception/06 Décisions/ADR-0060 Recette imgui modifiée dans le dépôt.md`).

## Emploi
```
biome-viewer                    regarder 400 particules
biome-viewer --measure          mesurer la fluidité avec 11 000 disques (22 s environ)
biome-viewer --image <fichier>  dessiner la mire dans un fichier BMP, sans fenêtre
biome-viewer --help
```

| Commande | Effet |
|---|---|
| Espace | pause, ou reprise |
| flèche droite | met en pause et avance d'un pas de calcul ; tenir la touche pour répéter |
| Maj + flèche droite | met en pause et avance de 100 pas |
| flèche haut, flèche bas | plus vite, moins vite |
| molette | approcher, éloigner, autour de la souris |
| glisser, bouton gauche | déplacer la vue |
| C | cadrer le monde entier |

| Code de sortie | Sens |
|---|---|
| 0 | tout s'est bien passé |
| 2 | arguments refusés |
| 4 | erreur en cours de route |
| 5 | aucune carte graphique utilisable, même logicielle |
