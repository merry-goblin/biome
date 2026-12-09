# core — instructions pour Claude

**Couche 0.** Types et outils de base partagés par toutes les briques : géométrie, grandeurs typées, identifiants, mathématiques et aléatoire déterministes, temps et calendrier, hash d'état.

## Contrat
- Note de conception : `conception/02 Architecture/Briques/core.md`
- Spécification détaillée : `conception/05 Paliers/Palier 0 - Fondations.md`, tranches T0.4 à T0.7
- Interface publique : `include/alife/core/`

## Dépendances autorisées
Aucune hors bibliothèque standard.

## Invariants
- Même graine → mêmes tirages, sur toutes les plateformes, quel que soit l'ordre des appels.
- Les fonctions mathématiques donnent les mêmes bits sous Clang et MSVC.
- Le temps de simulation est un entier 64 bits de microsecondes.
- Une opération entre unités incompatibles ne compile pas.

## Commandes de la brique
- Tests : `ctest --preset debug -R "^core:"`
- Benchmarks : `cmake --preset bench && cmake --build --preset bench`, puis `build/bench/libs/core/alife_core_bench`

## Pièges connus
- Les distributions de `<random>` ne sont pas portables : ne jamais les utiliser, même dans un test de référence.
