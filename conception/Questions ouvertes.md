---
tags: [pilotage]
---
# Questions ouvertes

## À valider par Alexandre (porte de la révision du palier 0)
- [ ] [[Palier 0 - Fondations]] révisé (voir sa dernière section « Points soumis à la porte de la révision »).
- [ ] [[ADR-0029 Échelle du temps et des processus]] : deux unités de temps dans `core`, bilans en temps écologique.
- [ ] Porte 3 de T0.2 : agents et procédure révisés ([[T0.2 - Agents et procédure]]).

## Avant le palier 3
- [ ] [[ADR-0030 Métabolisme DEB et allométrie]] : cadre DEB pour `metabolism`.
- [ ] Partage de ressources entre rejets végétaux (intégration clonale).

## Avant le palier 5
- [ ] Calcium NMDA par synapse ou par compartiment (exploration E3, puis ADR).
- [ ] Batterie comportementale du labo neuro : liste des tâches et critères.

## Avant le palier 6
- [ ] Format des génomes structurés (JSON ou binaire versionné).

## Avant le palier 9
- [ ] Liste exacte des canaux par compartiment (B3).
- [ ] Astrocytes : quel effet mesurable justifie leur entrée dans le biome ?

## Plus tard
- [ ] Vent et CO₂ dans le climat : seulement si un palier le justifie.
- [ ] Box3D, le moteur 3D de l'auteur de Box2D, à réévaluer avant le palier 10 (non vérifié).

## Résolues
- [x] Méthode, stratégie de tests, agents : validés ([[ADR-0006 Briques indépendantes]], [[ADR-0007 Déterminisme et reproductibilité]], [[ADR-0008 Tests écrits avant le code par un agent distinct]]).
- [x] Dépôt GitHub, licence MIT ([[ADR-0009 Dépôt GitHub et licence MIT]]) ; adresse `noreply` pour les commits.
- [x] Catch2 v3 et TOML ([[ADR-0010 Outillage de tests et format des scénarios]]).
- [x] Taille du monde paramétrable, profils ([[ADR-0011 Taille du monde paramétrable et profils]]).
- [x] Tore, formes de vie végétales, neurones à compartiments, précision mixte, neuromodulateurs, sens et actions, calendrier (ADR 0012 à 0016, 0018, 0019).
- [x] Reproduction végétative ; reproduction animale selon l'espèce ([[ADR-0017 Reproduction animale propre à chaque espèce]]).
- [x] Monde en 3D et corps articulés : engagement (paliers 10 et 11) ; moteur physique Jolt ([[ADR-0022 Moteur physique Jolt]]) ; morphologie génétique ([[ADR-0023 Morphologie génétique]]).
- [x] Aléatoire à compteur ([[ADR-0024 Aléatoire à compteur]]).
- [x] Décisions issues de l'audit (Q1 à Q12) : [[Audit 2026-12-10 - réponse et décisions]] ; ADR 0025 à 0028.
- [x] Technologie de rendu : SDL3 avec son API GPU, capable de 3D ([[Applications]]).
- [x] Variables climatiques : rayonnement, température, précipitations, humidité ([[Modèle - Environnement]]).
