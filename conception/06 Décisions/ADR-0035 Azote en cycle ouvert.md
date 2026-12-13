---
tags: [adr]
statut: acceptée
date: 2026-12-12
---
# ADR-0035 Azote en cycle ouvert

Principe retenu par Alexandre le 2026-12-12, sur proposition de Claude. Les détails seront précisés à la spécification des paliers 2 et 3.

## Contexte
Jusqu'ici, le nutriment « N » circulait en vase clos. En réalité :
- il **entre** par la fixation biologique (bactéries associées aux racines des légumineuses ou des aulnes, qui captent l'azote de l'air au prix d'énergie) et par les dépôts atmosphériques ;
- il **sort** par lessivage (emporté par l'eau qui traverse le sol, surtout le sable), par le feu, et en sol engorgé.

Les plantes fixatrices sont des pionnières des sols pauvres : en enrichissant le sol, elles préparent l'arrivée des autres. C'est un moteur classique de la succession.

## Décision
- « N » devient un **système ouvert et comptabilisé** : entrées = fixation + dépôt atmosphérique (paramètre de scénario) ; sorties = lessivage + perte par le feu (+ perte en sol engorgé, en option).
- **Fixation** : gène de **capacité de fixation**. Une plante fixatrice obtient N de l'air au prix d'un coût énergétique par unité fixée : avantage sur sol pauvre, désavantage sur sol riche. Sa litière, riche en N, enrichit le sol.
- **Lessivage** : une part du N dissous part avec l'eau drainée, selon la texture ([[ADR-0033 Texture et profondeur du sol]]).
- **Invariant** : la conservation stricte devient un **bilan** : variation du stock total = entrées − sorties, à ε près, chaque flux étant déclaré ([[Flux énergie et matière]]).

| Palier | Ajout |
|---|---|
| P2 | lessivage et dépôt atmosphérique ; bilan de N |
| P3 | fixation ; au moins une espèce fondatrice fixatrice |
| P4 | perte par le feu ([[ADR-0036 Feu et tempêtes]]) ; évolution de la fixation |

## Phénomènes attendus
- P2 : sur sable, l'azote du sol baisse après de fortes pluies.
- P3 : sur sol pauvre, la fixatrice s'installe la première, puis le sol s'enrichit et d'autres espèces la remplacent.

## Conséquences
- (+) Une succession plus réaliste sur sols pauvres ; un trait végétal de plus avec un vrai compromis.
- (−) L'invariant de N change de forme ; les tests vérifient un bilan et non une constante.

## Références (à vérifier par l'agent chercheur)
- Vitousek et Howarth (1991) : pourquoi l'azote limite la croissance à terre.
- Chapin et collègues (1994) : succession primaire à Glacier Bay, rôle des aulnes fixateurs.

## Liens
[[Flux énergie et matière]], [[Modèle - Flore]], [[Feuille de route]].
