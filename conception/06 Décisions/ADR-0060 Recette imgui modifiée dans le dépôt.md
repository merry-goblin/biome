---
tags: [adr]
statut: acceptée
date: 2027-01-01
---
# ADR-0060 Recette imgui modifiée dans le dépôt

> Acceptée par Alexandre le 2027-01-01, à la porte de T1.2 (question 4, réponse A).

Précise [[ADR-0057 Visualiseur séparé et facultatif]], point 3 (« une option du manifeste vcpkg »). Issue de la spécification de [[T1.2 - Visualiseur sur le monde de particules]] (question 4).

## Contexte
Sous Linux, `sdl3` a des options par défaut (son, D-Bus, Wayland…) dont rien ne sert ici. Notre `vcpkg.json` peut les couper, mais la recette `imgui` de vcpkg redemande `sdl3` avec toutes ses options, et vcpkg les rétablit. Constaté le 2027-01-01 : 77 paquets au lieu de 7. Windows n'est pas touché : ces options sont propres à Linux.

Options :
- (A) ranger dans le dépôt une copie de la recette `imgui`, où `sdl3` est demandé sans ses options par défaut ;
- (B) accepter les 70 paquets et installer en CI les paquets système qu'ils réclament ;
- (C) compiler nous-mêmes les deux modules de Dear ImGui pour SDL, hors de vcpkg.

Pour l'option A, avec ou sans `x11`, c'est-à-dire avec ou sans fenêtre sous Linux : 29 paquets de plus, ou 3.

## Décision
Option A, sans `x11`.
1. La recette modifiée est dans `cmake/vcpkg-ports/imgui/`, désignée par `vcpkg-configuration.json`. Trois lignes diffèrent de l'original.
2. Sous Linux, `sdl3` est demandé avec `vulkan` seulement. Le programme s'y compile, s'y lie et dessine dans une texture ; il n'ouvre pas de fenêtre.
3. À chaque changement de `builtin-baseline`, la copie est refaite. Le mode d'emploi est dans `cmake/vcpkg-ports/README.md`.

## Conséquences
- (+) 3 paquets de plus sous Linux au lieu de 70 ; aucun paquet système graphique pour compiler. Installation complète essayée le 2027-01-01 : 4 minutes sur 2 cœurs, dépendances de tests comprises.
- (+) Ni serveur GNU, ni OpenSSL dans la chaîne de compilation de la CI.
- (−) Oublier de refaire la copie garderait l'ancien Dear ImGui, sans erreur.
- (−) Personne ne peut regarder le monde sous Linux. Ajouter `x11` plus tard tient en une ligne de `vcpkg.json`, et coûte 26 paquets.
- Si vcpkg corrige sa recette, la copie disparaît.

## Liens
[[ADR-0057 Visualiseur séparé et facultatif]] · [[Visualiseur - compléments pour T1.2]] · [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]]
