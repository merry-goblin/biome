---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0020 Corps articulés et muscles (fin de projet)

## Contexte
Alexandre veut, **en fin de projet**, des corps articulés dont les muscles agissent sur des axes de rotation motorisés. Le premier apprentissage serait la marche. D'ici là, les actions simples de [[ADR-0018 Sens et actions initiaux]] (avancer, tourner, mordre, se reproduire) restent valables.

## Décision
- Un **palier 11 « Corps articulés évolutifs et locomotion »** vient après le passage en 3D (palier 10). Voir [[ADR-0021 Trajectoire vers la 3D]] et [[ADR-0023 Morphologie génétique]].
- **Moteur physique : Jolt Physics**, encapsulé dans `biomech` ([[ADR-0022 Moteur physique Jolt]]). Il fournit des articulations motorisées (pivot, swing-twist, 6 degrés de liberté), des limites angulaires et des frottements.
- Un corps est fait de **segments rigides** reliés par des **articulations**. La morphologie est génétique et évolue ([[ADR-0023 Morphologie génétique]]).
- **La marche se fait en 3D**, avec gravité et équilibre. La question du plan de locomotion est tranchée par le passage en 3D.

## Les muscles : l'axe motorisé, puis des muscles antagonistes
- **Première étape**, dans un labo de locomotion : l'axe motorisé tel qu'Alexandre le décrit (le neurone moteur commande un couple sur l'articulation).
- **Cible** : chaque degré de liberté d'une articulation est actionné par une **paire de muscles antagonistes** (fléchisseur et extenseur), au modèle simplifié de type Hill : l'activation suit la décharge des motoneurones avec un délai, et la force dépend de la longueur et de la vitesse du muscle. L'articulation reste le support mécanique ; les muscles produisent le couple.
- Pourquoi aller jusque-là :
  - c'est le prolongement naturel de la neurophysiologie : motoneurone → activation → force ;
  - la **co-contraction** règle la raideur d'une articulation, pas seulement sa position ;
  - le **coût énergétique** se déduit de l'activation, via [[metabolism]] ;
  - la **proprioception** devient naturelle : longueur et vitesse d'étirement (fuseaux neuromusculaires), force (organes tendineux), angle articulaire, contact des pattes, et en 3D l'orientation par rapport à la gravité (équivalent vestibulaire).

## Apprendre à marcher
- Dans la nature, le rythme de la marche vient de **générateurs de rythme** (circuits de la moelle épinière qui oscillent seuls) ; l'apprentissage ajuste ensuite la coordination. Apprendre à marcher à partir de rien, par la seule plasticité, est extrêmement difficile.
- Conséquence : [[neurodev]] doit pouvoir produire des **circuits oscillants**, par exemple deux populations qui s'inhibent mutuellement et s'épuisent (adaptation AdEx, épuisement des vésicules). L'évolution trouve le rythme, la plasticité l'affine.

## Précautions prises dès maintenant
1. **Interface corps ↔ cerveau générique** : le plan de corps déclare ses capteurs et ses actionneurs, le cerveau s'y câble via [[neurodev]]. Aucune brique ne suppose les quatre actions actuelles.
2. **Le corps passe par `bodydev` et `biomech` dès le palier 6** : un corps simple est un plan de corps à un seul segment.
3. **Les sorties motrices sont des activations** (de 0 à 1 par actionneur), même pour « avancer » et « tourner ».
4. **Le coût énergétique d'une action se calcule à partir de son activation**, via [[metabolism]].
5. **La période de l'horloge du corps est un paramètre** : 10 à 20 ms avec des corps simples, 2 à 4 ms avec des corps articulés.

## Conséquences
- Application prévue : `app-locolab`, labo de locomotion sur le modèle du labo neuro.
- Le coût de calcul augmente (physique articulée, motoneurones et propriocepteurs supplémentaires) ; il sera mesuré au palier 11.
