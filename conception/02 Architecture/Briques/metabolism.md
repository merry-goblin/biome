---
tags: [brique]
couche: 1
dépend_de: [core]
statut: à spécifier
palier: 2
---
# metabolism

**But.** Tenir la comptabilité de l'énergie et de la matière d'un organisme, avec conservation garantie.

**Responsabilités**
- Compartiments : réserves rapides, réserves lentes, structure, contenu digestif…
- Flux typés : assimilation, respiration de maintenance, coût de croissance, coût d'activité, pertes.
- Effet de la température sur les vitesses (Q10).
- Chaque flux a une **source** et une **destination** déclarées (y compris « environnement », « chaleur » et « matière morte »).

**Invariants**
- **Conservation** : aucun flux ne crée ni ne détruit de quantité.
- Aucune quantité négative ; un flux est plafonné par ce qui est disponible.

**Tests clés**
- Propriétés de conservation sur des séquences de flux aléatoires.
- Fidélité : réponse Q10 conforme.

Voir [[Flux énergie et matière]].
