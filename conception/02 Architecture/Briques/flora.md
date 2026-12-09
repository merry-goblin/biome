---
tags: [brique]
couche: 2
dépend_de: [core, spatial, fields, genetics, metabolism]
statut: à spécifier
palier: 2
---
# flora

**But.** Faire vivre les plantes : croissance, compétition, plasticité, reproduction, mort.

**Responsabilités.** Voir [[Modèle - Flore]] : budget carbone, ombrage, stress hydrique, absorption de nutriments, normes de réaction, défenses, semences, germination, sénescence.

**Interface**
- Entrée : lumière reçue (calculée avec les voisines), échantillons des champs, prélèvements subis (herbivorie).
- Sortie : intentions de prélèvement dans les champs, semences produites, morts → matière morte.

**Invariants**
- Conservation de l'énergie et du nutriment N (via [[metabolism]]).

**Tests clés**
- Fidélité : croissance sigmoïde en pleine lumière, étiolement à l'ombre, allocation racinaire accrue en sol sec.
- Propriétés de conservation.
