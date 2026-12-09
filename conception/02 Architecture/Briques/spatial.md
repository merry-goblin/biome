---
tags: [brique]
couche: 0
dépend_de: [core]
statut: à spécifier
palier: 0
---
# spatial

**But.** Retrouver rapidement les entités proches en 2D continu.

**Responsabilités**
- Hachage spatial uniforme (taille de cellule paramétrable).
- Insertion, suppression et mise à jour incrémentale des positions.
- Requêtes : disque, k plus proches voisins, cône (vision), lancer de rayon (premier objet touché).
- Filtrage par catégorie d'entité.
- **Topologie** : tore (distances et rayons enroulés) ou monde fermé. Voir [[ADR-0012 Topologie du monde]].

**Invariants**
- Les résultats sont **identiques à une recherche exhaustive**.
- L'ordre des résultats est déterministe (tri par distance, puis par identifiant).
- En tore, une translation de tout le monde ne change aucun résultat.

**Spécification détaillée** : tranche T0.8 de [[Palier 0 - Fondations]].

**Tests clés**
- Propriété : pour des nuages de points aléatoires, résultat de l'index = résultat exhaustif.
- Benchmark : coût d'une requête disque avec 50 000 entités, contre un budget à fixer.

**Réutilisable** dans tout projet 2D (jeu, simulation de particules).
