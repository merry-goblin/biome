---
tags: [adr]
statut: acceptée
date: 2026-12-30
---
# ADR-0057 Visualiseur séparé et facultatif

> Acceptée par Alexandre le 2026-12-30 : option B, retenue comme la moins coûteuse en tests (en temps de CI ; la bibliothèque `viewer` a ses propres tests, à garder sobres).

Précise [[Applications]] (app-viewer) ; la technologie est déjà choisie par [[ADR-0001 Langage et build]]. Issue de la spécification du [[Palier 1 - Écosystème jouet]].

## Contexte
Le visualiseur apporte SDL3, Dear ImGui et ImPlot. La CI n'a ni écran ni carte graphique. Sous Linux, ces paquets ajoutent une trentaine de recettes vcpkg, au mieux ([[Visualiseur - SDL3, Dear ImGui, ImPlot]], section 3), et chaque job les paierait. Enfin, ce qui dépend d'une fenêtre se teste mal.

Options : (A) un seul programme, toujours compilé ; (B) une bibliothèque sans SDL, plus un programme mince et facultatif ; (C) un dépôt à part.

## Décision
Option B.
1. **Bibliothèque `viewer`** (couche 4), sans SDL ni ImGui : caméra, choix de l'organisme cliqué, contrôle du temps, commandes émises, liste des formes à dessiner. Elle est compilée et testée partout.
2. **Programme `biome-viewer`** : fenêtre, clavier, interface, dessin. Il ne contient aucune règle de simulation.
3. **Facultatif** : option CMake `BIOME_BUILD_VIEWER`, éteinte par défaut, et une option du manifeste vcpkg du même usage. La CI l'allume dans `linux (release)` et dans `windows`, sans nouveau job.
4. **Dessin derrière une interface à nous** : d'abord les listes de dessin d'ImGui ; un pipeline à nous seulement si une mesure le demande, ou au palier 10.
5. **Regarder ne change rien** : le programme avance la simulation par morceaux et n'agit que par [[command]].

## Conséquences
- (+) Compiler et tester la simulation ne demande toujours pas de bibliothèque graphique.
- (+) L'essentiel du visualiseur se teste sans écran.
- (−) Un défaut d'affichage n'est vu que par Alexandre.
- (−) Le programme peut cesser de compiler sur l'ordinateur de quelqu'un qui n'allume pas l'option ; la CI le voit.
- (−) Le cache des paquets de la CI doit distinguer les jobs avec et sans visualiseur.
- À vérifier en T1.2 : la forme exacte du manifeste vcpkg, qui n'a pas été essayée.

## Liens
[[Applications]] · [[Visualiseur - SDL3, Dear ImGui, ImPlot]] · [[ADR-0021 Trajectoire vers la 3D]] · [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]] · [[ADR-0050 Commandes datées, journal et rejeu]]
