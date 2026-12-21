---
tags: [adr]
statut: acceptée
date: 2026-12-16
---
# ADR-0043 Fonctions mathématiques de Windows en Debug et en Release

Précise [[ADR-0025 Déterminisme sur une même plateforme]] (règle « Debug = Release »). Issue de la spécification de [[T0.15 - Dette des garde-fous]] (question fermée Q1), après le constat de [[Précision de sin et cos]] pendant [[T0.4 - Géométrie, unités, identifiants]].

> [!note] Statut
> Proposée le 2026-12-16 avec la spécification de T0.15 ; correspond à l'option C de la question Q1 de la fiche, recommandée par l'architecte. Complétée le même jour d'après la fiche du chercheur [[Catch2, CMake et MSVC - questions de T0.15]] (RC3, RC4), sans changer la décision. **Acceptée le 2026-12-21** à la porte de T0.15 (Q1 = C, recommandation suivie), sans changement de la décision.

## Contexte
ADR-0025 garde l'interdiction du « fast math » et de la contraction FMA pour que « les builds Debug et Release d'une même plateforme donnent les mêmes résultats ». Cette interdiction règle notre propre calcul, pas les fonctions mathématiques de la bibliothèque C (`sin`, `cos`, `exp`, `log`, `pow`…).

Sous Windows, le projet ne fixe pas la bibliothèque C : CMake prend sa valeur par défaut, la bibliothèque de débogage en Debug (`ucrtbased.dll`) et la bibliothèque ordinaire en Release (`ucrtbase.dll`). Microsoft prévient que ces fonctions peuvent donner des résultats différents entre Debug et Release, et ne donne aucune borne ([[Précision de sin et cos]], sources S8, S10, S17). La règle d'ADR-0025 n'est donc pas tenue sous Windows dès qu'une fonction mathématique est appelée (`rotation_z` de `core`, et bientôt l'essentiel des modèles). De plus, la CI Windows ne lance que la configuration Release : l'identité exacte de `rotation_z` à l'angle 0 (critère C2 de T0.4) n'est vérifiée nulle part avec la bibliothèque de débogage.

Options envisagées (fiche de T0.15, Q1) :
- **A. Bibliothèque C ordinaire aussi en Debug.** Tient la règle, si la bibliothèque est la seule cause d'écart. Mais la build Debug perd les contrôles de la bibliothèque de débogage (itérateurs vérifiés, tas de débogage), les bibliothèques tierces doivent être prises en version Release dans la build Debug, et surtout le compilateur peut, en Release, remplacer ces fonctions par ses propres versions vectorisées, dont Microsoft n'exige pas qu'elles donnent les mêmes bits que la bibliothèque en `/fp:precise` (documenté pour Visual Studio 2012, non démenti depuis : [[Catch2, CMake et MSVC - questions de T0.15]], RC3). Même bibliothèque C dans les deux configurations ne suffirait donc pas à tenir la règle.
- **B. Bibliothèque C liée statiquement** (piste de Microsoft). La Debug et la Release lient encore deux bibliothèques distinctes (`libucrtd.lib`, `libucrt.lib`), dont l'égalité n'est pas documentée (essai E2 de [[Précision de sin et cos]]) ; toutes les dépendances vcpkg sont à recompiler en liaison statique.
- **C. Écart admis, limité aux fonctions mathématiques sous Windows**, et rendu visible : bibliothèque C fixée explicitement, CI Windows en Debug et en Release, test qui compare Debug et Release.
- Écartées d'emblée : une bibliothèque mathématique propre au projet (c'était la tranche T0.5, supprimée par ADR-0025) ; l'option `/Zc:cmath` de MSVC (expérimentale, désactivée par défaut, absente du compilateur de la CI).

## Décision
Option C.
1. **La règle « Debug = Release » s'applique au calcul du projet** (opérations, conversions, racine carrée), sur les deux plateformes, et aux fonctions mathématiques de la bibliothèque C sous Linux (une seule bibliothèque, la glibc, dans les deux configurations).
2. **Sous Windows, un écart entre Debug et Release est admis pour les fonctions mathématiques de la bibliothèque standard** (`sin`, `cos`, `tan`, `exp`, `log`, `pow`, `atan2`…, et les versions que le compilateur leur substitue en Release, vectorisées ou intrinsèques : [[Catch2, CMake et MSVC - questions de T0.15]], RC3). Il n'est pas admis ailleurs.
3. **La bibliothèque C de Windows est fixée explicitement** par le projet : bibliothèque de débogage en Debug, bibliothèque ordinaire en Release, liées dynamiquement (`CMAKE_MSVC_RUNTIME_LIBRARY` vaut `MultiThreaded$<$<CONFIG:Debug>:Debug>DLL`, la valeur par défaut de CMake, écrite et vérifiée par un test ; elle s'applique à toutes les cibles compilées créées après les options communes, et l'emporte sur une valeur donnée à la configuration : [[Catch2, CMake et MSVC - questions de T0.15]], RC4).
4. **La CI Windows compile et teste les deux configurations.** Un test exige une valeur exacte d'une fonction mathématique (comme `cos(0) == 1`, calculée par un appel isolé comme dans `rotation_z`) dans les deux configurations ; les autres comparaisons bit à bit se font à l'intérieur d'un même binaire, comme le fait déjà T0.4.
5. **Pour rejouer au bit près sous Windows un comportement vu en Release**, on utilise une build qui a la même bibliothèque C que la Release, pas la build Debug. Le moyen (configuration Release avec informations de débogage) sera défini à la première tranche qui en a besoin.

## Conséquences
- (+) La build Debug de Windows garde ses contrôles (itérateurs vérifiés, tas de débogage) ; aucune dépendance à recompiler.
- (+) L'écart devient visible et borné : la bibliothèque est choisie par écrit, la CI teste les deux configurations, et un test compare Debug et Release sur le calcul du projet (et, sous Linux, sur les fonctions mathématiques).
- (−) Sous Windows, déboguer en Debug un comportement vu en Release peut ne pas le reproduire dès qu'une fonction mathématique intervient.
- (−) Le job Windows de la CI dure plus longtemps (une seconde compilation et une seconde exécution des tests).
- Fait à la clôture de T0.15 : règle 3 de `CLAUDE.md`, [[Conventions de code]], note [[core]], [[Précision de sin et cos]] (renvoi vers le test). `libs/core/CLAUDE.md` reste à mettre à jour par l'orchestrateur (la clôture ne touche pas à `libs/`). Le constat de l'essai E1 sous Windows se fera sur la PR de T0.15.

## Liens
[[ADR-0025 Déterminisme sur une même plateforme]] · [[ADR-0007 Déterminisme et reproductibilité]] · [[Précision de sin et cos]] · [[Catch2, CMake et MSVC - questions de T0.15]] · [[T0.4 - Géométrie, unités, identifiants]] · [[T0.15 - Dette des garde-fous]]
