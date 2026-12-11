---
tags: [brique]
couche: 2
dépend_de: [core, spatial, fields, genetics, metabolism]
statut: à spécifier
palier: 1
---
# flora

**But.** Faire vivre les plantes : croissance, compétition, plasticité, reproduction, mort.

**Versions successives.** Version minimale au palier 1 (disques à repousse logistique), modèle plastique au palier 3, évolution et arbres au palier 4 ; chaque version garde la même interface.

**Responsabilités.** Voir [[Modèle - Flore]] : budget carbone, ombrage, stress hydrique, absorption de nutriments, normes de réaction, défenses, tolérance au pH et acidité de la litière ([[ADR-0031 Acidité du sol]]), pollinisation ([[ADR-0032 Espèces fondatrices et pollinisation]]), économie et phénologie des feuilles ([[ADR-0034 Économie et phénologie des feuilles]]), fixation de l'azote ([[ADR-0035 Azote en cycle ouvert]]), réponse au feu ([[ADR-0036 Feu et tempêtes]]), fruits ([[ADR-0038 Fruits et dispersion par les animaux]]), dispersion par le vent ([[ADR-0039 Vent]]), semences, germination, sénescence.

**Interface**
- Entrée : lumière reçue (calculée avec les voisines), échantillons des champs, prélèvements subis (herbivorie).
- Sortie : intentions de prélèvement dans les champs, semences produites, morts → matière morte.

**Invariants**
- Conservation de l'énergie et du nutriment N (via [[metabolism]]).

**Tests clés**
- Fidélité : croissance sigmoïde en pleine lumière, étiolement à l'ombre, allocation racinaire accrue en sol sec.
- Propriétés de conservation.
