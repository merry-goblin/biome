---
tags: [adr]
statut: acceptée
date: 2026-12-12
---
# ADR-0040 Espèces aquatiques

Issue d'une question d'Alexandre (2026-12-12), sur proposition de Claude.

## Contexte
Les mares arrivent au palier 2 ([[ADR-0037 Eau de surface et soif]]). Faut-il des espèces aquatiques ? Les plantes et les animaux ne posent pas du tout le même problème :
- les **plantes** de berge et aquatiques ne demandent qu'une tolérance de plus : les mares et la tolérance à l'engorgement existent déjà ([[ADR-0033 Texture et profondeur du sol]]) ;
- les **animaux** aquatiques demandent une autre physique (la nage, avec la résistance de l'eau), des chaînes alimentaires propres à l'eau (algues, petits organismes) et, pour les amphibiens, un passage de la vie aquatique à la vie terrestre.

## Décision
- **Plantes, palier 3** : la tolérance à l'engorgement s'étend à la **submersion** : un gène fixe la hauteur d'eau libre que la plante supporte. Parmi les espèces fondatrices vivaces clonales, au moins une est une plante de berge ou aquatique. Ce n'est pas une forme de vie de plus : c'est une région de l'espace génétique des vivaces ([[ADR-0013 Formes de vie végétales et reproduction végétative]]).
- **Animaux, après le palier 11** : faune aquatique hors de la feuille de route actuelle. Les choix présents ne ferment pas la porte : l'eau de surface existe, et [[biomech]] peut recevoir la résistance de l'eau. La nage pourrait servir d'étape dans le labo de locomotion du palier 11 (Karl Sims a fait évoluer des créatures nageuses comme marcheuses).

## Phénomènes attendus
- P3 : des ceintures de végétation autour des mares : plantes de berge sur les bords, plantes aquatiques là où l'eau reste.
- P3 : quand une mare temporaire s'assèche longtemps, les plantes aquatiques reculent.

## Conséquences
- (+) Des mares vivantes et des paysages plus riches, pour presque rien.
- (−) Un gène de plus ; un palier aquatique à concevoir un jour, au-delà de la feuille de route.

## Liens
[[Modèle - Flore]], [[Feuille de route]], [[ADR-0037 Eau de surface et soif]].
