---
tags: [brique]
couche: 1
dépend_de: [core, genetics]
statut: à spécifier
palier: 6
---
# bodydev

**But.** Construire un **plan de corps** à partir d'un génome. Symétrique de [[neurodev]] pour le corps. Voir [[ADR-0023 Morphologie génétique]].

**Responsabilités**
- Palier 6 : capsule paramétrique (dimensions, densité, bouche, yeux, narines, couleur).
- Palier 11 : déroulement d'un graphe génétique de types de segments en arbre de segments (symétries, récursion), avec articulations, muscles, capteurs et modules nerveux locaux.
- Déclaration des **capteurs et actionneurs** du corps, consommés par [[neurodev]].
- Contrôles de viabilité (auto-intersection, bornes de masse et de nombre de segments) et coût énergétique de construction.

**Hors périmètre.** La physique (c'est [[biomech]]) ; le cerveau (c'est [[neurodev]]).

**Invariants**
- Même génome → même plan de corps.
- Tout plan de corps produit est viable, sinon le développement échoue explicitement.

**Tests clés**
- Propriétés : des génomes aléatoires produisent des plans viables ou un échec propre.
- Un nœud récursif produit le nombre de segments attendu ; une arête symétrique produit une paire en miroir.

**Réutilisable** pour tout projet de créatures évolutives.
