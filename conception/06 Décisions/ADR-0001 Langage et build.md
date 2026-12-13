---
tags: [adr]
statut: acceptée
date: 2026-12-08
---
# ADR-0001 Langage et build : C++20 et CMake

## Contexte
La simulation doit faire tourner des centaines de cerveaux neurophysiologiques au pas de 0,25 à 1 ms selon leur niveau de détail, plus des dizaines de milliers de plantes, et pouvoir être accélérée.

## Décision
C++20, CMake (presets), vcpkg. Front-end SDL3 + Dear ImGui + ImPlot.

## Conséquences
- (+) Maîtrise fine de la mémoire (structures de tableaux), multithreading, SIMD, voie naturelle vers le GPU.
- (−) Vitesse de développement plus faible, outillage plus exigeant, interface plus laborieuse à construire.
- Compensations : CI stricte (sanitizers, clang-tidy), briques petites, agents spécialisés. Voir [[Conventions de code]].
