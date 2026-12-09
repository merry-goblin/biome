---
tags: [adr]
statut: acceptée
date: 2026-12-08
---
# ADR-0005 Plantes évolutives activables

## Contexte
Question : les plantes doivent-elles évoluer génétiquement, ou seulement être plastiques ?

## Décision
Les plantes ont un génome paramétrique de quelques dizaines de gènes (normes de réaction, semences, défenses). L'évolution est **activable** : désactivée au palier 2, activée au palier 3.

## Conséquences
- (+) Coût de calcul négligeable.
- (+) Coévolution plantes/herbivores via les défenses, ce qui stabilise l'écosystème.
- (+) La flore peut s'adapter aux changements climatiques provoqués.
- (−) Plus de paramètres à calibrer pour la population fondatrice.

Voir [[Modèle - Flore]].
