---
tags: [moc]
---
# Artificial Life — vault de conception

Simulation d'un biome en 2D continu. La flore et la faune ont chacune leur métabolisme et sont en compétition involontaire. Le comportement des animaux émerge à la fois de l'**évolution** et d'un **apprentissage neurophysiologique** au cours de leur vie.

> [!info] Statut
> **Palier 0 : critères remplis** (fondations, 2026-12-28). Avant le palier 1, deux tranches d'outillage, les noms du code en anglais : T0.18 (C++ et formats) et T0.19 (`tools/`) sont terminées. **Palier 1** : spécification validée le 2026-12-30, [[Palier 1 - Écosystème jouet]] ; T1.1 (outils) et T1.2 (le visualiseur) sont terminées ; T1.3 (deux mondes, et le temps en jours) est ouverte. L'état de chaque tranche est suivi dans la note de son palier ; en cas de divergence entre deux notes, voir [[Méthode de développement]], « Quelle note fait foi » ; l'ordre des paliers est dans [[Feuille de route]]. Une tranche « livrée » peut déjà être fusionnée : l'historique de `main` sur GitHub fait foi.

## Vue d'ensemble visuelle
[Whiteboard « Architecture et méthode »](https://claude.ai/artifact/VoohMpomJYbKS55axXqhNe) : briques en couches, cycle énergie et matière, chaîne de production d'une tranche, feuille de route, horloges.

## Vision
- [[Vision et objectifs]]
- [[Périmètre et non-objectifs]]
- [[Glossaire]]

## Architecture
- [[Architecture générale]]
- [[Catalogue des briques]]
- [[Horloges et ordonnancement]]
- [[Flux énergie et matière]]
- [[Espace 2D et champs]]

## Modèles
- [[Modèle - Environnement]]
- [[Modèle - Flore]]
- [[Modèle - Faune]]
- [[Modèle - Neurophysiologie]]
- [[Modèle - Génétique et évolution]]

## Méthode de réalisation
- [[Méthode de développement]]
- [[Stratégie de tests]]
- [[Agents et orchestration]]
- [[Conventions de code]]
- Documentation hors tranche : [[ADR-0044 Changements de documentation hors tranche]]

## Pilotage
- [[Feuille de route]] et [[Palier 0 - Fondations]] (critères remplis ; T0.18 et T0.19 terminées)
- Fiches de tranche : dossier `07 Tranches`
- Fiches d'expérience (voie d'exploration) : [[Expériences]]
- Fiches de référence scientifiques : dossier `08 Références` (créé par l'agent chercheur)
- [[Décisions]] (index des ADR)
- [[Questions ouvertes]]
- [[Journal de conception]]
- Audits : [[Audit 2026-12-10]] et [[Audit 2026-12-10 - réponse et décisions]] ; [[Audit 2026-12-21 - clarté du vault]] et [[Audit 2026-12-21 - documentation hors tranche]]

## Gabarits
Le dossier `_gabarits` contient les modèles de notes (ADR, brique, expérience, modèle, palier, tranche). Dans Obsidian, déclarez-le comme dossier du plugin « Modèles ».
