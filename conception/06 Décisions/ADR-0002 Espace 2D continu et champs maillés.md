---
tags: [adr]
statut: acceptée
date: 2026-12-08
---
# ADR-0002 Espace 2D continu et champs maillés

## Contexte
Alexandre souhaite commencer en 2D, dans un espace continu plutôt qu'en grille.

## Décision
Organismes à positions continues, indexés par un hachage spatial. Grandeurs diffuses (eau, nutriments, odeurs, matière morte, lumière au sol) sur un maillage grossier, échantillonné par interpolation.

## Conséquences
- (+) Mouvements et voisinages naturels ; la diffusion reste peu coûteuse.
- (−) Deux représentations à maintenir cohérentes.
- La 3D reste possible plus tard, mais n'est pas prévue dans l'architecture actuelle.

Voir [[Espace 2D et champs]].
