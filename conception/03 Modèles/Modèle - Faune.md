---
tags: [modèle]
brique: "[[fauna]]"
statut: proposé
---
# Modèle - Faune

## Corps
- Disque : rayon, masse (qui varie avec la croissance et les réserves), position, orientation, vitesse.
- Physique simple : poussée, rotation, frottement, collisions disque/disque.
- Traits génétiques : taille adulte, vitesse maximale, champ de vision, morphologie digestive.

## Sens (horloge corps)
Voir [[ADR-0018 Sens et actions initiaux]]. Aucun sens ne donne la réponse : la vision renvoie des couleurs, pas « nourriture ».

| Sens | Implémentation | Codage vers le cerveau |
|---|---|---|
| Vision | rayons dans un cône (3 à 15 rayons, ouverture et portée génétiques) ; par rayon : proximité et **3 canaux de couleur** | une population de neurones par rayon et canal |
| Odorat | trois champs d'odeur (végétale, animale, charogne), échantillonnés en deux points (« narines ») | différence gauche/droite et intensité |
| Toucher | contacts corporels | activation directe |
| Intéroception | réserves d'énergie, contenu de l'estomac, douleur ou dommages, température | entrées des populations neuromodulatrices |
| Proprioception | vitesse, rotation | activation directe |

## Actions
| Action | Nature |
|---|---|
| Poussée | continue, avant ou arrière |
| Rotation | continue |
| **Mordre** | agit sur ce qui est devant : plante → prélèvement ; animal → dommages. Une seule action pour brouter et pour chasser |
| Se reproduire | intention, effective si les conditions sont réunies |

Chaque action a un **coût énergétique** proportionnel à son intensité. Le cerveau produit l'activité motrice, que l'adaptateur décode en actions. Ouïe, cris d'alarme et sens de la température : plus tard, si un palier le justifie.

## Physiologie (horloge physiologie lente)
- Digestion : contenu de l'estomac → assimilation. L'efficacité dépend des traits digestifs et de l'aliment (plante, défenses de la plante, viande). **Herbivore, carnivore ou omnivore est une conséquence des traits, pas une étiquette codée en dur.**
- Respiration de maintenance, coût du cerveau, coût des actions.
- Croissance jusqu'à la taille adulte, vieillissement, mort (faim, prédation, âge, dommages).

## Reproduction
Voir [[ADR-0017 Reproduction animale propre à chaque espèce]].
- Mode **génétique** : asexué (clone avec mutations), sexué (recombinaison) ou facultatif.
- Conditions : maturité, réserves suffisantes, et pour le mode sexué un partenaire compatible (distance génétique sous un seuil) qui le veut aussi.
- Coût : énergie transmise au descendant, partagée selon un gène d'investissement parental.

## Évolution prévue : corps articulé (palier 9)
Voir [[ADR-0020 Corps articulés et muscles]]. Le disque actuel deviendra un ensemble de segments reliés par des articulations, actionnées par des muscles antagonistes, avec une proprioception complète. D'ici là, le corps est derrière une interface (`CorpsSimple` aujourd'hui, `CorpsArticulé` plus tard), et les sorties motrices sont déjà des activations de 0 à 1 par actionneur.

## Liaison avec le cerveau
- Le cerveau ([[neuro]], construit par [[neurodev]]) est derrière une **interface remplaçable**.
- Un « cerveau de test » simplifié (réflexes codés) permet de valider corps, sens et physiologie avant le palier 6.

## Tests de fidélité envisagés
- Physique : trajectoire balistique avec frottement conforme à la solution analytique.
- Vision et odorat sur des scènes géométriques connues.
- Bilan de digestion conforme (énergie ingérée = assimilée + rejetée).
- Un animal immobile meurt de faim au bout de la durée prévue par son métabolisme.
