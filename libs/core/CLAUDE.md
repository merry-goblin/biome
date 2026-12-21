# core — instructions pour Claude

**Couche 0.** Types et outils de base partagés par toutes les briques : géométrie, grandeurs typées, identifiants, aléatoire déterministe, temps et calendrier, hash d'état.

## Contrat
- Note de conception : `conception/02 Architecture/Briques/core.md`
- Spécification détaillée : `conception/05 Paliers/Palier 0 - Fondations.md`, tranches T0.4, T0.6 et T0.7 (T0.5 supprimée)
- Interface publique : `include/alife/core/`

## Dépendances autorisées
Aucune hors bibliothèque standard.

## Invariants
- Même graine → mêmes tirages, quel que soit l'ordre des appels (et, pour le générateur lui-même, sur toutes les plateformes).
- Le temps de simulation est un entier 64 bits de microsecondes.
- Une opération entre unités incompatibles ne compile pas, y compris entre seconde neuronale et seconde écologique.

## Commandes de la brique
- Tests : `ctest --preset debug -R "^core:"` ; sans les essais de compilation (plus lents) : ajouter `-LE non_compilation`
- Essais de compilation seuls : `ctest --preset debug -R "^core:non_compilation:"`
- Benchmarks : `cmake --preset bench && cmake --build --preset bench`, puis `build/bench/libs/core/alife_core_bench`

## Pièges connus
- Les distributions de `<random>` ne sont pas portables : ne jamais les utiliser, même dans un test de référence.
- Vecteurs et grandeurs sont entièrement dans les en-têtes, avec des formules et un ordre d'opérations fixés (table F de la fiche T0.4) : ne pas les « simplifier » (pas de multiplication par l'inverse à la place d'une division, pas de réordonnancement des sommes), les tests les comparent bit à bit.
- Tests de non-compilation : `core:non_compilation:<cas>`, un fichier par cas dans `libs/core/tests/non_compilation/`, construit à la demande par ctest (cibles `alife_core_nc_<cas>`, hors construction par défaut). Chaque cas a un témoin qui compile dans `alife_core_tests` ; un nom de cas ne contient que des minuscules ASCII et `_`. Un avertissement ne compte pas comme un refus (le contrôle `controle_avertissement` le vérifie). Ces tests se construisent un à la fois (`RESOURCE_LOCK`).
- Instanciations explicites pour `float` et `double` dans `src/vecteur.cpp` et `src/quantite.cpp` : elles soumettent les corps des en-têtes aux avertissements et à clang-tidy, et évitent l'avertissement LNK4221 de MSVC. À compléter quand une fonction est ajoutée à un en-tête.
- Windows : ne pas écrire `std::numeric_limits<T>::max()` ni `min()` dans un en-tête public, écrire `(std::numeric_limits<T>::max)()` : une application qui inclut `<windows.h>` sans `NOMINMAX` définit les macros `max` et `min`.
- `FacteurK` utilise `nombre > 0.0 && nombre <= max` (et non `std::isfinite`, qui n'est pas `constexpr` en C++20). `IdEntite{0}` n'est jamais attribué ; un `GenerateurIds` déplacé ou à l'état 2⁶⁴ − 1 est épuisé et lève `std::overflow_error`.
- `rotation_z` utilise `std::sin` et `std::cos` : sous Windows, Debug et Release n'ont pas la même bibliothèque C, leurs résultats peuvent différer (écart admis par l'ADR-0043, `conception/06 Décisions/ADR-0043 Fonctions mathématiques de Windows en Debug et en Release.md` ; le test `outils:debug_release` compare Debug et Release). Les tests qui comparent bit à bit une rotation utilisent des angles inconnus du compilateur (lus dans une variable `volatile` ou générés).
