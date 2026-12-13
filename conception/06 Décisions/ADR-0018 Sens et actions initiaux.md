---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0018 Sens et actions initiaux

> [!note] Valable jusqu'au palier 11
> Ces actions simples seront remplacées par des corps articulés et des muscles : voir [[ADR-0020 Corps articulés et muscles]].

## Principes
1. **Peu de sens au départ, mais suffisants** pour les critères du palier 6 (trouver à manger, éviter de mourir de faim, se reproduire).
2. **Aucun sens ne donne la réponse.** La vision renvoie des couleurs, pas « ceci est de la nourriture ». C'est à l'animal d'apprendre ou d'évoluer pour associer une couleur à un aliment.
3. **Tout a un coût** : chaque organe sensoriel coûte de l'énergie et des neurones, chaque action coûte de l'énergie proportionnellement à son intensité. Portée, résolution et sensibilité sont génétiques.

## Sens au palier 6
| Sens | Détail |
|---|---|
| Vision | rayons dans un cône (nombre de 3 à 15, ouverture et portée génétiques) ; par rayon : proximité + **3 canaux de couleur** |
| Odorat | deux narines ; trois odeurs : végétale, animale, charogne |
| Toucher | contact à l'avant et à l'arrière |
| Intéroception | réserves, remplissage de l'estomac, douleur ou dommages |
| Proprioception | vitesse linéaire et vitesse de rotation |

## Actions au palier 6
| Action | Nature |
|---|---|
| Poussée | continue, avant ou arrière |
| Rotation | continue |
| **Mordre** | agit sur ce qui est devant ; l'effet dépend de la cible (plante : prélèvement de biomasse ; animal : dommages). **Une seule action pour brouter et pour chasser** : la prédation pourra émerger sans nouvelle action |
| Se reproduire | intention, effective seulement si les conditions sont réunies (maturité, réserves, partenaire compatible si sexué) |

## Plus tard
- La couleur des plantes devient génétique (palier 4), ce qui permet des **signaux d'avertissement** : une plante toxique peut évoluer vers une couleur que les herbivores apprennent à éviter.
- Ouïe et émission de son (cris d'alarme), sens de la température : seulement si un palier le justifie.
- Boire (palier 6) : morsure sur de l'eau libre, avec une réserve d'eau dans l'intéroception ([[ADR-0037 Eau de surface et soif]]). Manger un fruit (palier 7) : morsure sur une plante qui porte des fruits mûrs ([[ADR-0038 Fruits et dispersion par les animaux]]). Toujours sans action nouvelle.

## Conséquences
- L'adaptateur corps ↔ cerveau de [[fauna]] code ces entrées et sorties. Le nombre de neurones sensoriels et moteurs découle des gènes.
