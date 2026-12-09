---
tags: [brique]
couche: 1
dépend_de: [core]
statut: à spécifier
palier: 5
---
# biomech

**But.** Donner un corps physique aux plans de corps, avec Jolt Physics. Seule brique qui connaît Jolt. Voir [[ADR-0022 Moteur physique Jolt]].

**Responsabilités**
- Création et destruction des corps à partir d'un plan de corps ([[bodydev]]).
- Pas de simulation physique, collisions, contacts.
- **Verrou `Plane2D`** en phase 2D ; gravité et relief en 3D (palier 9).
- Actionneurs : poussée et rotation (palier 5) ; articulations motorisées puis **muscles antagonistes** de type Hill (palier 10).
- Propriocepteurs (palier 10) : angles, étirement et vitesse des muscles, forces, contacts, orientation par rapport à la gravité.

**Invariants**
- Déterministe (Jolt compilé en mode déterministe entre plateformes).
- L'énergie dépensée par les actionneurs est rapportée à [[metabolism]].

**Tests clés**
- Trajectoire d'une capsule poussée avec frottement conforme à la solution analytique.
- En phase 2D, aucun mouvement hors du plan.
- Hash d'état identique avec 1 et N threads.
- Palier 10 : courbes force-longueur et force-vitesse des muscles conformes aux références.

**Réutilisable** pour tout projet de biomécanique simulée.
