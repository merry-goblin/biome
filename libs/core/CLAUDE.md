# core — instructions pour Claude

**Couche 0.** Types et outils de base partagés par toutes les briques : géométrie, grandeurs typées, identifiants, aléatoire déterministe, temps et calendrier, hash d'état.

## Contrat
- Note de conception : `conception/02 Architecture/Briques/core.md`
- Spécification détaillée : `conception/05 Paliers/Palier 0 - Fondations.md`, tranches T0.4, T0.6 et T0.7 (T0.5 supprimée)
- Interface publique : `include/alife/core/`
  - `vecteur.hpp`, `quantite.hpp`, `identifiant.hpp` (T0.4)
  - `philox.hpp` (fonction de base ; les modèles ne l'appellent pas) et `aleatoire.hpp` (`Aleatoire`, `FluxAleatoire` ; T0.6)
  - `temps.hpp` (`Instant`, `Pas`), `calendrier.hpp` (`Calendrier`), `hachage.hpp` (`HacheurEtat`) (T0.7)

## Dépendances autorisées
Aucune hors bibliothèque standard.

## Invariants
- Même graine → mêmes tirages, quel que soit l'ordre des appels. `mot`, `uniforme`, `uniformef`, `entier`, `bernoulli` : sur toutes les plateformes ; `normale`, `exponentielle`, `poisson` : pour un même binaire.
- Le temps de simulation est un entier 64 bits de microsecondes.
- Une opération entre unités incompatibles ne compile pas, y compris entre seconde neuronale et seconde écologique.

## Règles d'emploi de l'aléatoire (non vérifiables par `core`)
- Un usage appartient à un seul système, donc à une seule horloge.
- Pour une entité, un usage et un pas : un seul flux, ou des plages de blocs disjointes.
- Le numéro de pas d'une horloge ne revient jamais en arrière.
- Valeurs d'`Usage` figées : en ajouter (premier numéro libre de 5 à 239, avec son système et son horloge), ne jamais renuméroter, supprimer ni réemployer. 240 à 255 : tests, benchmarks, prototypes (`Essai` = 255).

## Règles d'emploi du hacheur (non vérifiables par `core`)
- La taille d'une liste avant ses éléments.
- Un ordre de parcours fixe (par identifiant), jamais celui d'un conteneur non ordonné.
- Un hacheur, un seul thread.
- Mêmes types d'une exécution à l'autre : le type n'entre pas dans le hash, mais fixe la conversion en mot. Les types de `core` s'ajoutent champ par champ.
- Du texte : sa taille, puis des octets non signés.

## Commandes de la brique
- Tests : `ctest --preset debug -R "^core:"` ; sans les essais de compilation (plus lents) : ajouter `-LE non_compilation`
- Tout le projet sans garde-fous ni essais de compilation : `ctest --preset debug -LE "outils|non_compilation"` (deux options `-LE` ne s'additionnent pas)
- Essais de compilation seuls : `ctest --preset debug -R "^core:non_compilation:"`
- Tests de l'aléatoire : `ctest --preset debug -R "^core:C[0-9]+ aleatoire"`
- Tests de T0.7 (temps, calendrier, hash) : `ctest --preset debug -R "^core:C[0-9]+ T07"`
- Benchmarks (T0.8 : quatre tirages et l'ouverture d'un flux suivie d'un tirage ; Linux) : `cmake --preset bench && cmake --build --preset bench`, puis `build/bench/libs/core/alife_core_bench` ; en nombre d'instructions : `python tools/mesurer_instructions.py mesurer --build build/bench --sortie <fichier>` (Valgrind 3.22 ou plus ; `tools/README.md`)

## Pièges connus
- Les distributions de `<random>` ne sont pas portables : ne jamais les utiliser, même dans un test de référence.
- Vecteurs et grandeurs sont entièrement dans les en-têtes, avec des formules et un ordre d'opérations fixés (table F de la fiche T0.4) : ne pas les « simplifier » (pas de multiplication par l'inverse à la place d'une division, pas de réordonnancement des sommes), les tests les comparent bit à bit.
- Tests de non-compilation : `core:non_compilation:<cas>`, un fichier par cas dans `libs/core/tests/non_compilation/`, construit à la demande par ctest (cibles `alife_core_nc_<cas>`, hors construction par défaut). Chaque cas a un témoin qui compile dans `alife_core_tests` ; un nom de cas ne contient que des minuscules ASCII et `_`. Un avertissement ne compte pas comme un refus (le contrôle `controle_avertissement` le vérifie). Ces tests se construisent un à la fois (`RESOURCE_LOCK`).
- Instanciations explicites pour `float` et `double` dans `src/vecteur.cpp` et `src/quantite.cpp` : elles soumettent les corps des en-têtes aux avertissements et à clang-tidy, et évitent l'avertissement LNK4221 de MSVC. À compléter quand une fonction est ajoutée à un en-tête.
- Windows : ne pas écrire `std::numeric_limits<T>::max()` ni `min()` dans un en-tête public, écrire `(std::numeric_limits<T>::max)()` : une application qui inclut `<windows.h>` sans `NOMINMAX` définit les macros `max` et `min`.
- `FacteurK` utilise `nombre > 0.0 && nombre <= max` (et non `std::isfinite`, qui n'est pas `constexpr` en C++20). `IdEntite{0}` n'est jamais attribué ; un `GenerateurIds` déplacé ou à l'état 2⁶⁴ − 1 est épuisé et lève `std::overflow_error`.
- `rotation_z` utilise `std::sin` et `std::cos` : sous Windows, Debug et Release n'ont pas la même bibliothèque C, leurs résultats peuvent différer (écart admis par l'ADR-0043, `conception/06 Décisions/ADR-0043 Fonctions mathématiques de Windows en Debug et en Release.md` ; le test `outils:debug_release` compare Debug et Release). Les tests qui comparent bit à bit une rotation utilisent des angles inconnus du compilateur (lus dans une variable `volatile` ou générés).
- Aléatoire : les formules des tirages (table D de la fiche T0.6) et le nombre de mots pris sont fixés. Seuls les tirages exacts sont comparés bit à bit ; une « simplification » de `normale`, `exponentielle` ou `poisson` peut passer les tests et changer les tirages.
- Aléatoire : ne pas figer dans un test une valeur de `normale`, `exponentielle` ou `poisson` (hors cas extrêmes). Si un test statistique échoue, ne jamais changer la graine pour le faire passer.
- Aléatoire : une boucle sans fin (`poisson`, `entier`) est arrêtée par le délai de 60 s par test.
- Temps et calendrier : constantes toujours en 64 bits (`24 * 240'000'000` déborde en `int`) ; pas de `long` (32 bits sous Windows).
- Écrire `Pas{…}` entre accolades : `Pas(2.5)` compile et tronque à 2, seuls les avertissements l'arrêtent.
- Secondes : diviser par 1 000 000, jamais multiplier par 0,000001 (résultats différents).
- Hacheur : la construction est figée (la changer change tous les hash de référence).
