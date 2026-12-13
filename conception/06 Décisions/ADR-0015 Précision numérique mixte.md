---
tags: [adr]
statut: acceptée sous réserve de mesure
date: 2026-12-09
---
# ADR-0015 Précision numérique mixte

## Contexte
`float` ou `double` pour l'état neuronal ? Alexandre penche pour `double`.

## Analyse
- La simulation neuronale est limitée par la **bande passante mémoire** (des millions de synapses à parcourir), plus que par le calcul. En `float`, les tableaux pèsent deux fois moins lourd, et une instruction SIMD traite deux fois plus de valeurs (8 au lieu de 4 en AVX2). Gain attendu : jusqu'à ×2 sur les parties chaudes.
- Le `float` a environ 7 chiffres significatifs : largement assez pour un potentiel en mV, une fraction d'ouverture ou une concentration.
- Son vrai danger est **l'accumulation de minuscules incréments**. Exemple : une moyenne glissante de constante de temps 1 h, mise à jour toutes les 0,5 ms, reçoit des incréments relatifs d'environ 10⁻⁷. En `float`, ils sont arrondis à zéro et la moyenne ne bouge **jamais**.

## Décision
| Donnée | Type |
|---|---|
| Temps de simulation | **entier 64 bits** de microsecondes, jamais un flottant |
| État rapide : voltages, ouvertures, calcium, conductances, vésicules | `float` |
| Processus lents (homéostasie, moyennes longues) | `float`, mais **mis à jour sur une horloge lente** (par exemple toutes les 100 ms), ce qui rend les incréments représentables ; sinon `double` |
| Bilans de conservation (énergie, nutriment N), sommes globales | `double` |

- Le type de l'état neuronal est un **alias unique** (`alife::neuro::real`). Basculer tout en `double` ne coûte qu'une recompilation.
- Les tests de fidélité tournent dans les deux précisions ; l'écart doit rester sous une tolérance. L'exploration E1 confirme ou infirme ce choix. Sur un réseau, la comparaison porte sur des statistiques (taux de décharge, variabilité, corrélations) et non sur les instants de décharge, qui divergent de toute façon en quelques centaines de millisecondes.

## Conséquences
- (+) Meilleure performance sans risque numérique identifié.
- (−) Une règle à respecter : aucun processus lent ne s'intègre au pas neuronal en `float` (règle clang-tidy ou revue).
