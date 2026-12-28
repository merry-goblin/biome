# spatial

**Couche 0.** Retrouver vite ce qui est proche, dans le plan horizontal : la forme du monde (tore ou murs) et un index des disques qui s'y trouvent.

Dépend de `core` seulement (vecteurs, identifiants).

État : implémenté par la tranche T0.8 (spécification, tests, benchmarks et code).

En-têtes publics (`include/alife/spatial/`) :
- `space.hpp` : `Space` (côtés et `Topology`), qui dit si un point est dans le monde (`contains`), ramène un point dans le monde (`wrap`) et donne le plus court chemin d'un point à un autre (`displacement`).
- `spatial_index.hpp` : `SpatialIndex`, reconstruit en entier à partir d'une suite d'`Element` (identifiant, position, rayon, catégories), et ses quatre requêtes : `disk`, `k_nearest`, `cone`, `first_hit` (premier disque rencontré par un rayon). `Filter` choisit les catégories et exclut une entité ; `Result` donne l'identifiant, la distance et le rang de l'élément.

Règles d'emploi :
- Longueurs en mètres, en `float`. Une position du monde passe par `core::horizontal`.
- `disk`, `k_nearest` et `cone` regardent le **centre** des éléments ; `first_hit` regarde leur **bord**. Pour trouver les disques en contact avec un point : `disk` avec le plus grand rayon annoncé, puis garder ceux dont la distance ne dépasse pas leur rayon.
- Qui déplace une entité replie sa position (`Space::wrap`) avant de reconstruire l'index ; un élément hors du monde est une erreur. Le point de départ d'une requête, lui, est replié par l'index.
- La plus grande portée et le plus grand rayon sont annoncés à la construction (`SpatialIndexSettings`). En tore, le monde doit mesurer plus de deux fois leur somme (ADR-0046) ; sinon l'index refuse de se construire.
- Une entité peut avoir plusieurs éléments de même identifiant (la canopée et les racines d'une plante).
- Les fonctions `const` s'emploient depuis plusieurs threads à la fois, chacun avec son tableau de résultats ; jamais pendant un `rebuild`.
- `cell_size` ne change que la vitesse. Ordre de grandeur qui convient : la moitié du rayon de recherche le plus courant. L'index prend des cellules plus grandes s'il y a peu d'éléments (au plus quatre cellules par élément, et 4 096 par axe).

Contrat détaillé : les en-têtes, `conception/02 Architecture/Briques/spatial.md` et `conception/07 Tranches/T0.8 - Index spatial et topologie.md`.
