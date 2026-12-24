---
tags: [adr]
statut: acceptée
date: 2026-12-08
---
# ADR-0007 Déterminisme et reproductibilité

> [!warning] Modifiée le 2026-12-11
> L'exigence entre plateformes est abandonnée : voir [[ADR-0025 Déterminisme sur une même plateforme]].

> [!note] Précisée par ADR-0048
> [[ADR-0048 Ordre des systèmes et lots de taille fixe]] (porte de T0.9, 2026-12-24) : ordre des systèmes et lots de taille fixe, qui font partie de la simulation. La garantie ne change pas.

## Contexte
Les tests de scénario, le débogage d'un comportement émergent et la bifurcation d'expériences exigent de pouvoir rejouer une simulation à l'identique.

## Décision
Même binaire + même plateforme + même graine aléatoire + même scénario + même journal de commandes → résultat bit à bit identique, quel que soit le nombre de threads. La reproductibilité entre plateformes est visée mais pas garantie.

## Conséquences
- (+) Tests fiables, rejeu, bisection des régressions.
- (−) Contraintes de conception : double tampon, ordre de résolution stable, un flux aléatoire par entité, distributions maison, pas de `fast-math`.

Voir [[Horloges et ordonnancement]] et [[Conventions de code]].
