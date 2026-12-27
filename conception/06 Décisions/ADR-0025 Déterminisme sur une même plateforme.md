---
tags: [adr]
statut: acceptée
date: 2026-12-11
---
# ADR-0025 Déterminisme sur une même plateforme

Modifie [[ADR-0007 Déterminisme et reproductibilité]] et [[ADR-0022 Moteur physique Jolt]]. Issue de l'[[Audit 2026-12-10]] (constat A8) et de la décision d'Alexandre (Q4). Précisée par [[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]] (exception sous Windows).

> [!note] Précisée par ADR-0048
> [[ADR-0048 Ordre des systèmes et lots de taille fixe]] (porte de T0.9, 2026-12-24) : ordre des systèmes et lots de taille fixe, qui font partie de la simulation. La garantie ne change pas.

> [!note] Précisée par ADR-0052
> [[ADR-0052 États de référence et campagne sur un ordinateur]] (porte de T0.13, 2026-12-27) : les états finaux des scénarios de palier sont inscrits par système et comparés en CI, pour les seuls calculs à l'arrondi fixé par la norme. La garantie ne change pas.

## Contexte
ADR-0007 visait aussi des résultats identiques au bit près entre Windows/MSVC et Linux/Clang. Cela imposait d'écrire et de maintenir une bibliothèque mathématique déterministe (tranche T0.5), interdisait les fonctions mathématiques standard dans la simulation, et compliquait la vectorisation et un futur passage au GPU. Le port vcpkg de Jolt ne permet d'ailleurs pas d'activer son mode déterministe entre plateformes.

## Décision
- **Garantie** : même binaire + même machine + même graine + même scénario + même journal de commandes → résultat identique au bit près, quel que soit le nombre de threads.
- **Pas d'exigence entre plateformes.** Un résultat obtenu sous Windows peut différer, au bit près, du même scénario sous Linux. Les comportements, eux, doivent être statistiquement équivalents.
- **Fonctions mathématiques standard autorisées** (`std::sin`, `std::exp`…). La tranche T0.5 est supprimée.
- On garde l'interdiction du « fast math » et de la contraction FMA dans notre code : ainsi, les builds Debug et Release d'une même plateforme donnent les mêmes résultats, ce qui permet de déboguer en Debug un comportement vu en Release. **Exception** ([[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]], acceptée le 2026-12-21) : sous Windows, les fonctions mathématiques de la bibliothèque standard peuvent différer entre Debug et Release ; le calcul du projet reste identique.
- Jolt est utilisé tel que fourni par vcpkg : il est déterministe sur un même binaire.

## Conséquences
- (+) Palier 0 allégé ; aucune bibliothèque mathématique à maintenir ; vectorisation et GPU possibles plus tard.
- (−) Claude, qui travaille sous Linux, ne peut pas rejouer au bit près une simulation lancée par Alexandre sous Windows. On reproduit alors le comportement statistiquement, ou Alexandre rejoue chez lui à partir de l'instantané et de la graine.
- Les hashes de référence des tests sont propres à chaque plateforme.
