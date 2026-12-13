---
tags: [brique]
couche: 0
dépend_de: [core]
statut: à spécifier
palier: 2
---
# fields

**But.** Représenter et faire évoluer des grandeurs continues dans l'espace.

**Responsabilités**
- Champ scalaire sur maillage régulier.
- Diffusion (schéma explicite ou implicite, à décider), décroissance, sources et puits localisés.
- **Advection** par le vent (schéma décentré amont, condition CFL) : [[ADR-0039 Vent]].
- Échantillonnage bilinéaire et **gradient** en position continue (pour l'odorat).
- Conditions aux bords : périodiques (tore, par défaut) ou réfléchissantes (murs).

**Invariants**
- Conservation de la masse en diffusion pure avec bords réfléchissants.
- Stabilité numérique : contrôle du critère CFL, ou schéma implicite.
- Pas de valeurs négatives.

**Tests clés**
- Fidélité : la diffusion d'une source ponctuelle suit la **solution gaussienne analytique**.
- Propriété : la somme est conservée.
- Advection : un panache se déplace à la vitesse du vent sans créer de masse.
- Gradient échantillonné ≈ gradient analytique d'un champ connu.

**Réutilisable** pour toute simulation de diffusion 2D.
