# spatial — instructions pour Claude

**Couche 0.** Forme du monde (tore ou murs) et index des disques proches, dans le plan horizontal.

## Contrat
- Note de conception : `conception/02 Architecture/Briques/spatial.md`
- Spécification détaillée : `conception/05 Paliers/Palier 0 - Fondations.md`, tranche T0.8 ; fiche `conception/07 Tranches/T0.8 - Index spatial et topologie.md`
- Interface publique : `include/alife/spatial/` : `espace.hpp` (`Topologie`, `Espace`), `index.hpp` (`Element`, `Filtre`, `Resultat`, `ReglagesIndex`, `Index`)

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
- Un nuage de points aléatoire ne voit pas un voisin perdu par arrondi au bord d'une cellule : garder les cas construits (fiche T0.8, table G). **Attention** : l'index prend au plus 4 cellules par élément, donc G1, G9 et G14, à un ou deux éléments, ne voient plus leur défaut ; seuls les tests au hasard le voient, tant que la dette R1 (fiche, section 6) n'est pas faite.
- Un disque déborde de sa cellule : chercher les cellules à moins du plus grand rayon.
- Sur un petit tore, ne jamais visiter une cellule deux fois.
- Pas de paramètre du même nom qu'une fonction membre (MSVC, C4458).
- Les tests ne voient pas tout (revue, R3) : retoucher avec soin la bande, le départ et la marge du trajet du regard, la marge d'arrêt des anneaux et la division par `norme_u`. La borne du nombre de cellules n'est vérifiée par aucun test ni benchmark.
- Arrêt du regard : la distance d'impact d'un regard rasant peut être fausse de plusieurs millimètres, bien plus que la marge. L'arrêt reste juste parce que l'impact calculé reste sur le bord du disque ; ne rien supposer de plus (commentaire de `Index::marge`).
- « Exactement » a des limites non écrites dans le contrat (revue, R6) : au-delà de 10¹⁹ m ou sous 10⁻¹⁷ m, des réponses diffèrent de l'exhaustif.
