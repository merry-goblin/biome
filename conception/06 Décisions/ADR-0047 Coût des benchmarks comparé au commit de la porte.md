---
tags: [adr]
statut: acceptée
date: 2026-12-23
---
# ADR-0047 Coût des benchmarks comparé au commit de la porte

Précise le niveau N6 de [[Stratégie de tests]] et complète [[ADR-0010 Outillage de tests et format des scénarios]]. Issue de la spécification de [[T0.8 - Index spatial et topologie]] (question Q4), qui livre le premier benchmark.

> [!note] Statut
> Acceptée par Alexandre le 2026-12-24, à la porte de T0.8 (question Q4 de la fiche).

> [!note] Précision (revue de T0.8, R2)
> Point 4 : relever le seuil dans `ci.yml` ne suffit pas. Deux modules de test comparent les commandes mot à mot ; le rédacteur de tests doit les changer avant la porte, puis les remettre à la tranche suivante. Mode d'emploi : `tools/README.md`, section `mesurer_instructions.py`.

> [!note] Précisée par ADR-0052
> [[ADR-0052 États de référence et campagne sur un ordinateur]] (porte de T0.13, 2026-12-27), pour le point 5 : le temps réel se mesure sur une simulation entière, par une campagne lancée à la main ; les benchmarks restent comptés en instructions.

## Contexte
La CI mesure les benchmarks en nombre d'instructions, car ses machines sont trop irrégulières pour mesurer un temps. Le palier 0 dit qu'« une régression de plus de 10 % fait échouer le job », sans dire par rapport à quoi. Le même programme ne donne pas partout le même compte : jusqu'à 7,4 % d'écart en essai selon le processeur, et GitHub n'en garantit pas le modèle ([[Cachegrind - compter les instructions en CI]], section 3).

Options envisagées :
- **A. Comparer deux constructions dans le même job** : la tête de la branche et le commit de la porte. Le job `integrite` compile déjà ces deux arbres sur la même machine, et les benchmarks y sont identiques, puisqu'ils sont gelés à la porte.
- **B. Comparer à un nombre inscrit dans le dépôt.** Une dérive lente se voit, mais un changement de machine ou de compilateur fait bouger le compte sans raison, et il faut tenir le fichier à jour.
- **C. Comparer à `main`.** Comme A, avec une troisième compilation ; un benchmark nouveau n'y existe pas.

## Décision
Option A.
1. Un benchmark est un cas Catch2 à **nombre fixe d'itérations**, dont seule la zone utile est comptée, et qui vérifie son résultat après la zone. Jamais la macro `BENCHMARK`, qui se règle sur l'horloge.
2. Sur chaque PR de tranche, le job `integrite` compte les instructions de chaque benchmark au commit de la porte et à la tête. **Une hausse de plus de 10 % sur un seul benchmark fait échouer le job.** Un benchmark qu'on ne peut pas mesurer à la tête aussi.
3. Un benchmark sans mesure à la porte (code encore à l'état de squelette) est affiché, sans verdict : c'est le premier passage d'une brique nouvelle.
4. **Une hausse voulue s'annonce à la porte** : `ci.yml` figure alors parmi les exceptions, avec un seuil relevé pour cette tranche, remis à 10 à la suivante.
5. **Le temps réel et la dérive lente** se suivent sur le PC fixe d'Alexandre, par la campagne nocturne et son historique (T0.13).

## Conséquences
- (+) Même machine, même compilateur, même benchmark des deux côtés : à code égal, l'écart mesuré est nul.
- (+) Aucun job de plus, aucun réglage sur GitHub, aucun nombre à tenir à jour.
- (−) Une dérive de 9 % à chaque tranche passe toujours ; seul l'historique de T0.13 la verra.
- (−) Le nombre d'instructions n'est pas un temps : une division ou une lecture en mémoire lente compte autant qu'une addition.
- (−) Hors d'une PR de tranche (branches `docs/`, `exploration/`), rien n'est mesuré.

## Liens
[[Cachegrind - compter les instructions en CI]] · [[Stratégie de tests]] · [[ADR-0010 Outillage de tests et format des scénarios]] · [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]] · [[ADR-0045 Sobriété et durée des tests]] · [[T0.8 - Index spatial et topologie]]
