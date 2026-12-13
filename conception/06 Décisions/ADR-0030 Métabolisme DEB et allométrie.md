---
tags: [adr]
statut: proposée
date: 2026-12-11
---
# ADR-0030 Métabolisme DEB et allométrie

Issue de l'[[Audit 2026-12-10]] (constat A13). À trancher avant la spécification du palier 3 (flore plastique).

## Contexte
La taille et la forme des organismes sont génétiques, mais rien ne reliait la masse à l'entretien, à la vitesse, à la capacité digestive ou au coût de la tige. Sans compromis, la taille dérive au hasard ou s'emballe.

## Décision proposée
- La brique [[metabolism]] suit la **théorie des budgets énergétiques dynamiques (DEB, Kooijman)** : réserves, structure, entretien, maturité, reproduction, correction de température. Elle s'applique aux plantes comme aux animaux.
- Les lois d'échelle (entretien proportionnel à la masse à la puissance ¾ environ, selon la théorie métabolique de l'écologie de Brown et collègues) relient la morphologie au coût.
- Pour les plantes : relations allométriques hauteur, diamètre et coût de la tige.

## Conséquences
- (+) Un cadre établi, qui structure `metabolism` et donne un coût interprétable à chaque trait.
- (−) Des paramètres DEB à calibrer par forme de vie (une base de données publique existe pour les animaux, à vérifier par le chercheur).
