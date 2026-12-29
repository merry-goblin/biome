---
tags: [modèle]
brique: "[[fauna]]"
statut: validé dans ses grandes lignes ; détaillé à chaque palier
---
# Modèle - Faune

## Corps
Voir [[ADR-0023 Morphologie génétique]].
- **Capsule paramétrique** construite par [[bodydev]] : longueur, rayon, densité, taille et position de la bouche, position et orientation des yeux, écartement des narines, **couleur**. Masse et inertie découlent de la forme ; la masse varie avec la croissance et les réserves.
- Physique par [[biomech]] (Jolt), verrouillée dans le plan en phase 2D : poussée, rotation, frottement, collisions ; l'eau libre ralentit les déplacements.
- Autres traits génétiques : taille adulte, vitesse maximale, morphologie digestive.

## Sens (horloge corps)
Voir [[ADR-0018 Sens et actions initiaux]]. Aucun sens ne donne la réponse : la vision renvoie des couleurs, pas « nourriture ».

| Sens | Implémentation | Codage vers le cerveau |
|---|---|---|
| Vision | rayons dans un cône (3 à 15 rayons, ouverture et portée génétiques) ; par rayon : proximité et **3 canaux de couleur** | une population de neurones par rayon et canal |
| Odorat | trois champs d'odeur (végétale, animale, charogne), transportés par le vent, échantillonnés en deux points (« narines ») | différence gauche/droite et intensité |
| Toucher | contacts corporels | activation directe |
| Intéroception | réserves d'énergie, **réserve d'eau** (à partir de P6), contenu de l'estomac, douleur ou dommages | entrées des populations neuromodulatrices |
| Goût | perçu au moment de la morsure : qualité et toxicité de ce qui est mordu, eau | signal immédiat, utile à l'apprentissage ([[ADR-0027 Échelle de cerveaux et amorçage]]) |
| Proprioception | vitesse, rotation | activation directe |

## Actions
| Action | Nature |
|---|---|
| Poussée | continue, avant ou arrière |
| Rotation | continue |
| **Mordre** | agit sur ce qui est devant : plante → prélèvement (les fruits mûrs d'abord, à partir de P7) ; eau libre → boire (à partir de P6) ; animal → dommages. Une seule action pour brouter et pour chasser |
| Se reproduire | intention, effective si les conditions sont réunies |

Chaque action a un **coût énergétique** proportionnel à son intensité. Le cerveau produit l'activité motrice, que l'adaptateur décode en actions. Ouïe, cris d'alarme et sens de la température : plus tard, si un palier le justifie.

## Physiologie (horloge physiologie lente)
Cadre : budgets énergétiques dynamiques et lois d'échelle ([[ADR-0030 Métabolisme DEB et allométrie]]) ; la taille du corps a ainsi un coût et des avantages définis. Bilans tenus en temps écologique ([[ADR-0029 Échelle du temps et des processus]]).
- Digestion : contenu de l'estomac → assimilation. L'efficacité dépend des traits digestifs et de l'aliment (plante, défenses de la plante, viande). **Herbivore, carnivore ou omnivore est une conséquence des traits, pas une étiquette codée en dur.**
- Respiration de maintenance, coût du cerveau, coût des actions.
- Eau (à partir de P6) : réserve corporelle ; pertes selon l'activité, la taille et la température ; gains en buvant et par l'eau des aliments ; mort par déshydratation ([[ADR-0037 Eau de surface et soif]]).
- Graines avalées avec les fruits (à partir de P7) : transit digestif, puis dépôt avec les excréments ([[ADR-0038 Fruits et dispersion par les animaux]]).
- Croissance jusqu'à la taille adulte, vieillissement, mort (faim, prédation, âge, dommages).

## Reproduction
Voir [[ADR-0017 Reproduction animale propre à chaque espèce]].
- Mode **génétique** : asexué (clone avec mutations), sexué (recombinaison) ou facultatif.
- Conditions : maturité, réserves suffisantes, et pour le mode sexué un partenaire compatible (distance génétique sous un seuil) qui le veut aussi.
- Coût : énergie transmise au descendant, partagée selon un gène d'investissement parental.
- Fondateurs : deux ou trois espèces d'herbivores au palier 6, une ou deux espèces de carnivores au palier 8. La diversité animale reste limitée par le coût des cerveaux : trois à six espèces en profil `standard`, chiffres à préciser par l'exploration E1 ([[ADR-0032 Espèces fondatrices et pollinisation]]).

## Évolution prévue : 3D (palier 10) et corps articulé (palier 11)
Voir [[ADR-0021 Trajectoire vers la 3D]], [[ADR-0020 Corps articulés et muscles]] et [[ADR-0023 Morphologie génétique]]. La capsule deviendra un arbre de segments issu d'un graphe génétique, relié par des articulations actionnées par des muscles antagonistes, avec une proprioception complète. Les sorties motrices sont déjà des activations de 0 à 1 par actionneur.

## Liaison avec le cerveau
- Le cerveau ([[neuro]], construit par [[neurodev]]) est derrière une **interface remplaçable**.
- Le cerveau **B0** (réflexes câblés) valide corps, sens et physiologie dès le palier 1, et reste la **référence permanente** des ablations ([[ADR-0027 Échelle de cerveaux et amorçage]]).

## Tests de fidélité envisagés
- Physique : trajectoire balistique avec frottement conforme à la solution analytique.
- Vision et odorat sur des scènes géométriques connues.
- Bilan de digestion conforme (énergie ingérée = assimilée + rejetée).
- Un animal immobile meurt de faim au bout de la durée prévue par son métabolisme.

## Références
- Herbivores et plantes, oscillations et persistance (palier 1) : [[Dynamique plantes-herbivores]].
