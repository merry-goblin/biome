# spatial — instructions pour Claude

**Couche 0.** Forme du monde (tore ou murs) et index des disques proches, dans le plan horizontal.

## Contrat
- Note de conception : `conception/02 Architecture/Briques/spatial.md`
- Spécification détaillée : `conception/05 Paliers/Palier 0 - Fondations.md`, tranche T0.8 ; fiche `conception/07 Tranches/T0.8 - Index spatial et topologie.md` (cas G20 à G24 : fiche T0.9, C20)
- Interface publique : `include/alife/spatial/` : `space.hpp` (`Topology`, `Space`), `spatial_index.hpp` (`Element`, `Filter`, `Result`, `SpatialIndexSettings`, `SpatialIndex`)

## Dépendances autorisées
`core`. Aucune hors bibliothèque standard.

## Invariants
- Chaque requête rend exactement, au bit près, ce que rendrait l'examen de tous les éléments avec les formules des en-têtes.
- Ordre des résultats : distance, puis identifiant, puis indice.
- En tore, translater tout le monde ne change aucun résultat, si les positions, la translation et les côtés sont multiples d'un pas 2ᵏ et si le côté ne dépasse pas 2²³ pas. Faux en `float` quelconque.
- Une requête ne modifie rien dans l'index, pas même un cache : elle est appelée par plusieurs threads à la fois.

## Commandes de la brique
- Tests : `ctest --preset debug -R "^spatial:"`
- Parallèle sous ThreadSanitizer : preset `tsan`
- Benchmarks (trois cas ; Linux, jamais compilés par MSVC) : `cmake --preset bench && cmake --build --preset bench`, puis `build/bench/libs/spatial/alife_spatial_bench` ; en nombre d'instructions : `python tools/mesurer_instructions.py mesurer --build build/bench --sortie <fichier>` (Valgrind 3.22 ou plus) ; verdict entre deux mesures : `python tools/mesurer_instructions.py comparer --base <fichier> --tete <fichier>`

## Pièges connus
- Les formules des en-têtes sont fixées, ordre des opérations compris : ne pas les « simplifier », les tests les comparent bit à bit.
- Un nuage de points aléatoire ne voit pas un voisin perdu par arrondi au bord d'une cellule : garder les cas construits (fiche T0.8, table G ; fiche T0.9, G20 à G24). **Attention** : l'index prend au plus 4 cellules par élément. Un nouveau cas construit doit compléter son monde (`fill_in`, dans `tests/test_spatial_index_cases.cpp`), sinon il peut ne plus voir son défaut.
- Un disque déborde de sa cellule : chercher les cellules à moins du plus grand rayon.
- Sur un petit tore, ne jamais visiter une cellule deux fois.
- Pas de paramètre du même nom qu'une fonction membre (MSVC, C4458).
- La borne du nombre de cellules n'est vérifiée par aucun test ni benchmark (revue de T0.8, R3).
- Arrêt du regard : la distance d'impact d'un regard rasant peut être fausse de plusieurs millimètres, bien plus que la marge. L'arrêt reste juste parce que l'impact calculé reste sur le bord du disque ; ne rien supposer de plus (commentaire de `SpatialIndex::margin`).
- « Exactement » a un domaine, écrit en tête de `spatial_index.hpp` : côtés du monde de 10⁻¹⁵ à 10¹⁸ m.
