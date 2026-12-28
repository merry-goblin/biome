---
tags: [brique]
couche: 0
dépend_de: [core]
statut: en cours
palier: 0
---
# spatial

**But.** Retrouver rapidement les entités proches en 2D continu.

**Responsabilités**
- Hachage spatial uniforme (taille de cellule paramétrable).
- Reconstruction complète de l'index. Insertion, suppression et mise à jour incrémentale : écartées tant qu'un benchmark ne les exige pas.
- Requêtes : disque, k plus proches voisins, cône (vision), lancer de rayon (premier objet touché).
- Filtrage par catégorie d'entité.
- **Topologie** : tore (distances et rayons enroulés) ou murs, portée par `Space`, utilisable sans index. Voir [[ADR-0012 Topologie du monde]].

**Invariants**
- Les résultats sont **identiques à une recherche exhaustive**.
- L'ordre des résultats est déterministe (tri par distance, puis identifiant, puis indice).
- En tore, une translation de tout le monde ne change aucun résultat, au bit près, sur une grille de pas 2ᵏ (conditions : `libs/spatial/CLAUDE.md`).
- En tore, le plus petit côté dépasse 2 × (plus grande portée + plus grand rayon), annoncés à la construction ([[ADR-0046 Taille minimale du monde en tore]]).
- Les requêtes ne modifient rien : elles s'emploient depuis plusieurs threads.

**Spécification détaillée** : tranche T0.8 de [[Palier 0 - Fondations]]. Livré par [[T0.8 - Index spatial et topologie]] : `space.hpp` (`Topology`, `Space`) et `spatial_index.hpp` (`Element`, `Filter`, `Result`, `SpatialIndexSettings`, `SpatialIndex` : `disk`, `k_nearest`, `cone`, `first_hit`), dans `libs/spatial/include/alife/spatial/`.

**Tests clés**
- Propriété : pour des nuages de points aléatoires, résultat de l'index = résultat exhaustif.
- Cas construits (table G de la fiche) et translation.
- Benchmarks : disques de 5 m, regards de 20 m et reconstructions avec 50 000 éléments ; hausse comparée au commit de la porte ([[ADR-0047 Coût des benchmarks comparé au commit de la porte]]).

**Réutilisable** dans tout projet 2D (jeu, simulation de particules).
