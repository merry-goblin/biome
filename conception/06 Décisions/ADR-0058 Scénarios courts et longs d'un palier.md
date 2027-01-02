---
tags: [adr]
statut: acceptée
date: 2026-12-30
---
# ADR-0058 Scénarios courts et longs d'un palier

> [!note] Précision proposée par ADR-0061
> [[ADR-0061 Plusieurs scénarios courts par palier]] (proposée le 2027-01-02, à trancher à la porte de T1.3) : au moins un scénario court par palier, et non un seul. Le reste ne change pas.

> Acceptée par Alexandre le 2026-12-30 : scénario court en Release seulement. Il a jugé excessif de le lancer dans toutes les configurations.

Précise [[ADR-0052 États de référence et campagne sur un ordinateur]], point 1. Issue de la spécification du [[Palier 1 - Écosystème jouet]].

## Contexte
ADR-0052 veut que les états finaux de chaque scénario de palier soient comparés à chaque passage de la CI. C'était possible quand un scénario simulait deux secondes. Celui du palier 1 doit simuler des dizaines de jours : de plusieurs dizaines de minutes à quelques heures de calcul pour ses 20 graines. La CI ne peut pas le lancer à chaque PR.

Options : (A) deux scénarios par palier, un court et un long ; (B) lancer le long en CI, la nuit, ce qui dépasse les délais des jobs ; (C) ne garder que le long, donc perdre le contrôle de la CI.

## Décision
Option A, avec un contrôle réduit en CI. Alexandre a jugé excessif de lancer le scénario court dans toutes les configurations (2026-12-30). La CI garde donc le minimum qui montre un changement du calcul ; le modèle se juge en campagne.
1. **Un scénario court** par palier, `scenarios/p<n>/`. Il vérifie le **calcul**, rien d'autre.
   - La CI le lance **en Release seulement**, sous Linux et sous Windows, avec **1 et 16 threads**, et compare ses états finaux à ceux du système. Ni Debug, ni sanitizers.
   - Il dure quelques secondes en tout. Son départ est choisi pour que chaque règle du monde serve au moins une fois.
   - Chaque scénario court a son propre test ctest. Un garde-fou vérifie qu'il tourne bien en Release : un test écarté en silence ne protège de rien.
   - Au palier 1 : 1 jour, 2 graines, profil `mini`. Durées et mise en œuvre : [[Palier 1 - Écosystème jouet]], « Le scénario court en CI ».
   - Le scénario du palier 0 garde ses tests d'origine.
2. **Un ou plusieurs scénarios longs**, `scenarios/p<n>/long/` : ils portent les critères écologiques. Seule la campagne les lance. Ils jugent le **modèle**.
3. Un scénario long n'a pas d'état de référence dans le dépôt. La CI vérifie quand même qu'il se lit sans faute.
4. Le reste d'ADR-0052 ne change pas : un état de référence ne se refait que si la porte l'a annoncé.

## Conséquences
- (+) Un changement involontaire du calcul se voit à la première PR.
- (+) La CI reste courte, et le budget de `headless` ([[ADR-0045 Sobriété et durée des tests]]), jugé en Debug, ne bouge pas.
- (−) Un défaut de mémoire ou de threads propre à l'écosystème n'est cherché que par les tests des briques, qui tournent sous sanitizers. Il en faut donc un qui fasse travailler plusieurs threads.
- (−) Un écart entre Debug et Release ne se verrait pas sur l'écosystème entier.
- (−) Une dérive de l'écologie ne se voit qu'à la campagne suivante.
- (−) Un défaut de calcul qui n'apparaît qu'après des jours simulés échappe à la CI.

## Liens
[[Stratégie de tests]] · [[scenario]] · [[ADR-0045 Sobriété et durée des tests]] · [[ADR-0051 Format des scénarios et des verdicts]] · [[ADR-0052 États de référence et campagne sur un ordinateur]]
