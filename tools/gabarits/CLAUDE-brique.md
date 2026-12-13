# <nom> — instructions pour Claude

<!-- Gabarit : copier dans libs/<nom>/CLAUDE.md et remplir. Rester court : un agent charge ce fichier à chaque fois qu'il touche la brique. -->

**Couche <n>.** <But de la brique en une phrase.>

## Contrat
- Note de conception : `conception/02 Architecture/Briques/<nom>.md`
- Spécification détaillée : `conception/05 Paliers/<palier>.md`, tranche(s) <…>
- Interface publique : `include/alife/<nom>/`

## Dépendances autorisées
<briques, ou « aucune hors bibliothèque standard »>

## Invariants
- <invariant 1>
- <invariant 2>

## Commandes de la brique
- Tests : `ctest --preset debug -R "^<nom>:"`
- Benchmarks : `cmake --preset bench && cmake --build --preset bench`, puis `build/bench/libs/<nom>/alife_<nom>_bench`

## Pièges connus
- <à compléter au fil des tranches>
