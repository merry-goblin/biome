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
- Le monde passera en 3D au palier 10 : la phase 2D est conçue pour le préparer ([[ADR-0021 Trajectoire vers la 3D]]).

Voir [[Espace 2D et champs]].
