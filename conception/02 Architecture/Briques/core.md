---
tags: [brique]
couche: 0
dépend_de: []
statut: en cours
palier: 0
---
# core

**But.** Types et outils de base partagés par toutes les briques.

**Responsabilités**
- `Vec2`, `Vec3` et géométrie (distances, intersections, rayons). Convention : **Z vers le haut**, sol = plan XY ([[ADR-0021 Trajectoire vers la 3D]]).
- Fonctions trigonométriques : celles de la bibliothèque standard (`std::sin`, `std::cos`), reproductibles sur une même machine ([[ADR-0025 Déterminisme sur une même plateforme]] ; le déterminisme entre plateformes n'est plus exigé). Sous Windows, l'égalité Debug = Release n'est pas garantie pour elles : écart admis et rendu visible par [[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]] (bibliothèque C fixée, CI en Debug et en Release, test `outils:debug_release` ; voir [[Précision de sin et cos]]). Le critère C2 de [[T0.4 - Géométrie, unités, identifiants]] (`rotation_z` à l'angle 0) est vérifié par la CI Windows en Debug depuis T0.15 (constat sur la PR).
- **Types forts pour les unités physiques** (énergie en J, masse en g, temps en s, longueur en m…) : une addition de joules et de grammes ne compile pas.
- Identifiants d'entités stables et non réutilisés.
- Générateur pseudo-aléatoire **à compteur** (Philox4x32-10) : un tirage est une fonction pure de (graine, entité, usage, numéro de pas, rang). Voir [[ADR-0024 Aléatoire à compteur]].
- **Distributions maison** (uniforme, normale, exponentielle…). Les distributions de `<random>` ne produisent pas les mêmes valeurs d'un compilateur à l'autre.
- **Temps** en entiers 64 bits de microsecondes de temps neuronal, et conversions vers le calendrier (jours, années).
- **Deux unités de temps physiques distinctes**, `SecondeNeuronale` et `SecondeEcologique`, converties explicitement par le facteur K ([[ADR-0029 Échelle du temps et des processus]]).
- Hachage d'état, pour les tests de déterminisme.

**Hors périmètre.** Toute notion biologique ou spatiale avancée.

**Invariants**
- Aucune dépendance externe hors STL.
- Même graine → même suite de tirages, sur toutes les plateformes, pour les tirages exacts (`mot`, `uniforme`, `uniformef`, `entier`, `bernoulli`). `normale`, `exponentielle` et `poisson` : pour un même binaire seulement ([[ADR-0025 Déterminisme sur une même plateforme]], [[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]]) ; leur consommation de mots est partout la même.
- Un `Instant` n'est jamais négatif, un `Pas` jamais nul ; un dépassement de 2⁶³ − 1 µs est une erreur, jamais une valeur fausse.
- Calendrier : numéros à partir de 0 ; l'instant 0 est minuit, premier jour du printemps ; quatre saisons égales ; un jour dure au plus 86 400 s neuronales (K ≥ 1).
- Hash : mêmes valeurs, de mêmes types, dans le même ordre : même hash sur toutes les plateformes (`char` et `wchar_t` exceptés au-delà de l'ASCII). La construction est figée.

**Spécification détaillée** : tranches T0.4, T0.6 et T0.7 de [[Palier 0 - Fondations]]. Livré par [[T0.4 - Géométrie, unités, identifiants]] : `vecteur.hpp`, `quantite.hpp` et `identifiant.hpp` (`libs/core/include/alife/core/`). Cinq grandeurs (longueur, énergie, puissance, durée neuronale, durée écologique) ; la puissance est rapportée à la seconde écologique ; `IdEntite` 0 signifie « aucune entité » ; `GenerateurIds` n'est pas copiable (sauvegarde par `Etat`, déplacement : la source est épuisée). Livré par [[T0.6 - Aléatoire à compteur]] : `philox.hpp` et `aleatoire.hpp` (`Aleatoire`, `FluxAleatoire`, huit tirages ; Poisson jusqu'à la moyenne 10). Un usage appartient à un seul système ; les valeurs d'`Usage` sont figées. Livré par [[T0.7 - Temps, calendrier, hash]] : `temps.hpp` (`Instant`, `Pas`, numéros de pas, conversions en secondes), `calendrier.hpp` (`Calendrier`, `Date`, `Saison`, `FacteurAnnuel`) et `hachage.hpp` (`HacheurEtat`).

**Tests clés**
- Valeurs de référence figées pour le générateur et les tirages exacts ; tolérances et statistiques pour les autres lois.
- Propriétés géométriques (symétrie, inégalité triangulaire).
- Calendrier exact aux bornes ; un seul bit changé change le hash ; vecteurs publiés de SplitMix64.
- Compilation refusée pour les opérations entre unités incompatibles (tests de non-compilation : six cas `core:non_compilation:…` et un contrôle, plus la table de typage des tests ordinaires).
