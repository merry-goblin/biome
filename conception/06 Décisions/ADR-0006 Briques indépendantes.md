---
tags: [adr]
statut: acceptée
date: 2026-12-08
---
# ADR-0006 Briques indépendantes

## Contexte
On veut éviter le code spaghetti, pouvoir réutiliser des parties ailleurs, et limiter le contexte que chaque agent IA doit analyser.

## Décision
Le code est découpé en bibliothèques (« briques ») réparties en couches, avec un graphe de dépendances acyclique vérifié en CI. Chaque brique a une interface publique, ses tests, un README (contrat) et un `CLAUDE.md`. Les modèles génériques (`neuro`, `genetics`, `metabolism`, `spatial`, `fields`…) ignorent l'écosystème.

## Conséquences
- (+) Maintenabilité, réutilisabilité, contexte agent réduit, travail en parallèle possible.
- (−) Il faut concevoir les interfaces avec soin ; changer une interface coûte plus cher.
- (−) Un peu de code d'adaptation dans les couches hautes (par exemple l'adaptateur corps ↔ cerveau dans `fauna`).

Voir [[Catalogue des briques]].
