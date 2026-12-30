---
tags: [adr]
statut: proposée
date: 2026-12-30
---
# ADR-0058 Scénarios courts et longs d'un palier

Précise [[ADR-0052 États de référence et campagne sur un ordinateur]], point 1. Issue de la spécification du [[Palier 1 - Écosystème jouet]].

## Contexte
ADR-0052 veut que les états finaux de chaque scénario de palier soient comparés à chaque passage de la CI. C'était possible quand un scénario simulait deux secondes. Celui du palier 1 doit simuler des dizaines de jours : de plusieurs dizaines de minutes à quelques heures de calcul pour ses 20 graines. La CI ne peut pas le lancer à chaque PR.

Options : (A) deux scénarios par palier, un court et un long ; (B) lancer le long en CI, la nuit, ce qui dépasse les délais des jobs ; (C) ne garder que le long, donc perdre le contrôle de la CI.

## Décision
Option A.
1. **Un scénario court** par palier, `scenarios/p<n>/` : quelques secondes de calcul par graine en Release. Il vérifie le **calcul**.
   - La CI le lance dans toutes ses configurations, avec 1, 2, 8 et 16 threads, et compare ses états finaux à ceux du système.
   - Chaque scénario court a son propre test ctest. Il est dimensionné sur la configuration la plus lente, pas sur la Release : il doit y tenir dans la limite d'un test, avec une marge. S'il n'y tient pas, on retire des nombres de threads hors de la Release, et la porte le dit.
   - Son départ est choisi pour que chaque règle du monde serve au moins une fois.
   - Au palier 1 : 1 jour, 2 graines, profil `mini`. Calcul des durées : [[Palier 1 - Écosystème jouet]], « Le scénario court en CI ».
2. **Un ou plusieurs scénarios longs**, `scenarios/p<n>/long/` : ils portent les critères écologiques. Seule la campagne les lance. Ils jugent le **modèle**.
3. Un scénario long n'a pas d'état de référence dans le dépôt. La CI vérifie quand même qu'il se lit sans faute.
4. Le reste d'ADR-0052 ne change pas : un état de référence ne se refait que si la porte l'a annoncé.

## Conséquences
- (+) Un changement involontaire du calcul se voit toujours à la première PR.
- (+) La CI reste courte.
- (−) Les sanitizers et le Debug multiplient la durée par 6 à 14 environ : le scénario court est donc très court, et le budget de temps de `headless` (ADR-0045) sera dépassé.
- (−) Une dérive de l'écologie ne se voit qu'à la campagne suivante.
- (−) Un défaut de calcul qui n'apparaît qu'après des jours simulés échappe à la CI.

## Liens
[[Stratégie de tests]] · [[scenario]] · [[ADR-0045 Sobriété et durée des tests]] · [[ADR-0051 Format des scénarios et des verdicts]] · [[ADR-0052 États de référence et campagne sur un ordinateur]]
