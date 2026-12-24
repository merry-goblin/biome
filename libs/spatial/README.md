# spatial

**Couche 0.** Retrouver vite ce qui est proche, dans le plan horizontal : la forme du monde (tore ou murs) et un index des disques qui s'y trouvent.

Dépend de `core` seulement (vecteurs, identifiants).

État : implémenté par la tranche T0.8 (spécification, tests, benchmarks et code).

En-têtes publics (`include/alife/spatial/`) :
- `espace.hpp` : `Espace` (côtés et `Topologie`), qui dit si un point est dans le monde (`contient`), ramène un point dans le monde (`replier`) et donne le plus court chemin d'un point à un autre (`ecart`).
- `index.hpp` : `Index`, reconstruit en entier à partir d'une suite d'`Element` (identifiant, position, rayon, catégories), et ses quatre requêtes : `disque`, `k_plus_proches`, `cone`, `premier_impact` (premier disque rencontré par un rayon). `Filtre` choisit les catégories et exclut une entité ; `Resultat` donne l'identifiant, la distance et le rang de l'élément.

Règles d'emploi :
- Longueurs en mètres, en `float`. Une position du monde passe par `core::horizontal`.
- `disque`, `k_plus_proches` et `cone` regardent le **centre** des éléments ; `premier_impact` regarde leur **bord**. Pour trouver les disques en contact avec un point : `disque` avec le plus grand rayon annoncé, puis garder ceux dont la distance ne dépasse pas leur rayon.
- Qui déplace une entité replie sa position (`Espace::replier`) avant de reconstruire l'index ; un élément hors du monde est une erreur. Le point de départ d'une requête, lui, est replié par l'index.
- La plus grande portée et le plus grand rayon sont annoncés à la construction (`ReglagesIndex`). En tore, le monde doit mesurer plus de deux fois leur somme (ADR-0046) ; sinon l'index refuse de se construire.
- Une entité peut avoir plusieurs éléments de même identifiant (la canopée et les racines d'une plante).
- Les fonctions `const` s'emploient depuis plusieurs threads à la fois, chacun avec son tableau de résultats ; jamais pendant un `reconstruire`.
- `taille_cellule` ne change que la vitesse. Ordre de grandeur qui convient : la moitié du rayon de recherche le plus courant. L'index prend des cellules plus grandes s'il y a peu d'éléments (au plus quatre cellules par élément, et 4 096 par axe).

Contrat détaillé : les en-têtes, `conception/02 Architecture/Briques/spatial.md` et `conception/07 Tranches/T0.8 - Index spatial et topologie.md`.
