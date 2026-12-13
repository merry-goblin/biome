---
tags: [adr]
statut: acceptée
date: 2026-12-12
---
# ADR-0036 Feu et tempêtes

Principe retenu par Alexandre le 2026-12-12, sur proposition de Claude. Les détails seront précisés à la spécification du palier 4.

## Contexte
La succession attendue au palier 4 suppose des perturbations ; jusqu'ici, seul Alexandre pouvait en déclencher avec les outils d'intervention. Le feu et le vent sont les grandes perturbations naturelles : ils créent des mosaïques de parcelles d'âges différents et sélectionnent des traits (écorce épaisse, capacité à repartir de souche).

## Décision
- Un **régime de perturbations** est une **option de scénario**, désactivable, en plus des interventions manuelles.
- **Feu** :
  - départ aléatoire (foudre), d'autant plus probable que le temps est chaud et sec ;
  - propagation de case en case sur le maillage, selon le combustible (matière morte et biomasse fine), l'humidité et le vent ([[ADR-0039 Vent]]) ;
  - la matière morte brûle ; les plantes subissent des dommages selon leur hauteur et l'**épaisseur de leur écorce** (gène, avec un coût) ; celles qui ont des réserves racinaires peuvent **repartir de souche** (gène) ;
  - les cendres rendent une partie de l'azote au sol, le reste est perdu ([[ADR-0035 Azote en cycle ouvert]]), et relèvent le pH ([[ADR-0031 Acidité du sol]]) ;
  - les animaux pris dans le feu subissent des dommages ; l'énergie brûlée part en chaleur, comptabilisée.
- **Tempêtes** : événements climatiques de vent fort ([[ADR-0039 Vent]]). Une plante haute est renversée si la force du vent dépasse sa résistance, qui dépend de sa hauteur, de son diamètre et de son ancrage (profondeur du sol : [[ADR-0033 Texture et profondeur du sol]]). Elle part dans la matière morte et ouvre une **trouée** de lumière.
- **Architecture** (à confirmer à la spécification) : la propagation du feu dans [[environment]], sur le maillage, avec un champ de combustible ; ses effets sur les organismes, et les chutes d'arbres, dans [[interactions]].

## Ce que le modèle ne prétend pas
Pas de physique de la combustion ni de modèle de propagation calibré au départ : un automate cellulaire simple, réglé sur des ordres de grandeur (vitesse de propagation, fréquence des feux).

## Phénomènes attendus (palier 4)
- Après un feu, la succession repart : herbacées, puis arbustes, puis arbres.
- Dans les zones souvent brûlées, les plantes qui repartent de souche ou ont une écorce épaisse dominent.
- Le paysage devient une mosaïque de parcelles d'âges différents.
- Les trouées ouvertes par les tempêtes se referment.

## Conséquences
- (+) Une succession autonome, des paysages en mosaïque, de nouveaux traits sélectionnés ; un effet visuel fort.
- (−) Un automate de plus à calibrer : un feu trop fréquent pourrait tout raser, des tests de scénario le surveillent.

## Références (à vérifier par l'agent chercheur)
- Bond et Keeley (2005) : le feu, un « herbivore » à l'échelle du globe.
- Rothermel (1972) : modèle de propagation des feux de surface.
- Mitchell (2013) : le vent comme perturbation naturelle des forêts.

## Liens
[[Modèle - Environnement]], [[Modèle - Flore]], [[Feuille de route]].
