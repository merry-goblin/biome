---
tags: [brique]
couche: 1
dépend_de: [core]
statut: à spécifier
palier: 6
---
# biomech

**But.** Donner un corps physique aux plans de corps, avec Jolt Physics. Seule brique qui connaît Jolt. Voir [[ADR-0022 Moteur physique Jolt]].

**Responsabilités**
- Création et destruction des corps à partir d'un plan de corps ([[bodydev]]).
- Pas de simulation physique, collisions, contacts.
- **Verrou `Plane2D`** en phase 2D ; gravité et relief en 3D (palier 10).
- Actionneurs : poussée et rotation (palier 6) ; articulations motorisées puis **muscles antagonistes** de type Hill (palier 11).
- Propriocepteurs (palier 11) : angles, étirement et vitesse des muscles, forces, contacts, orientation par rapport à la gravité.

**Invariants**
- Déterministe sur une même plateforme ([[ADR-0025 Déterminisme sur une même plateforme]]) ; Jolt utilisé **sans multithread** jusqu'au palier 11, ce qui évite les problèmes d'ordre.
- L'état de Jolt est sauvegardé par [[persist]] (mécanisme `StateRecorder`).
- L'énergie dépensée par les actionneurs est rapportée à [[metabolism]].

**Tests clés**
- Trajectoire d'une capsule poussée avec frottement conforme à la solution analytique.
- En phase 2D, aucun mouvement hors du plan.
- Hash d'état identique avec 1 et N threads.
- Palier 11 : courbes force-longueur et force-vitesse des muscles conformes aux références.

**Réutilisable** pour tout projet de biomécanique simulée.
