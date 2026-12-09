---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0020 Corps articulés et muscles (fin de projet)

## Contexte
Alexandre veut, **en fin de projet**, un moteur physique et des corps articulés dont les muscles agissent sur des axes de rotation motorisés. Le premier apprentissage serait la marche. D'ici là, les actions simples de [[ADR-0018 Sens et actions initiaux]] (avancer, tourner, mordre, se reproduire) restent valables.

## Décision
- Un **palier 9 « Corps articulés et locomotion »** est ajouté à la [[Feuille de route]].
- **Moteur physique 2D : Box2D v3**, candidat principal (à confirmer au moment venu). Il fournit des articulations pivot motorisées, des limites angulaires et des frottements. Son auteur teste le déterminisme en multithread et entre plateformes (x64/ARM, MSVC/GCC/Clang), ce qui est compatible avec [[ADR-0007 Déterminisme et reproductibilité]].
- Un corps est fait de **segments rigides** reliés par des **articulations pivot**. Le nombre de segments, leurs longueurs, les articulations et les muscles sont **génétiques** : la morphologie évolue (dans l'esprit des créatures virtuelles de Karl Sims, 1994).

## Les muscles : l'axe motorisé, puis des muscles antagonistes
- **Première étape**, dans un labo de locomotion : l'axe motorisé tel qu'Alexandre le décrit (le neurone moteur commande un couple sur l'articulation).
- **Cible** : chaque articulation est actionnée par une **paire de muscles antagonistes** (fléchisseur et extenseur), au modèle simplifié de type Hill : l'activation suit la décharge des motoneurones avec un délai, et la force dépend de la longueur et de la vitesse du muscle. Le pivot reste le support mécanique ; les muscles produisent le couple.
- Pourquoi aller jusque-là :
  - c'est le prolongement naturel de la neurophysiologie : motoneurone → activation → force ;
  - la **co-contraction** permet de régler la raideur d'une articulation, pas seulement sa position ;
  - le **coût énergétique** se déduit de l'activation, via [[metabolism]] ;
  - la **proprioception** devient naturelle : longueur et vitesse d'étirement (fuseaux neuromusculaires), force (organes tendineux), angle articulaire, contact des pattes.

## Apprendre à marcher
- Dans la nature, le rythme de la marche vient de **générateurs de rythme** (circuits de la moelle épinière qui oscillent seuls) ; l'apprentissage ajuste ensuite la coordination. Apprendre à marcher à partir de rien, par la seule plasticité, est extrêmement difficile.
- Conséquence : [[neurodev]] doit pouvoir produire des **circuits oscillants**, par exemple deux populations qui s'inhibent mutuellement et s'épuisent (adaptation AdEx, épuisement des vésicules). L'évolution trouve le rythme, la plasticité l'affine.

## Question ouverte : dans quel plan marche-t-on ?
Le monde actuel est vu **de dessus** : il n'y a pas de gravité, donc pas d'équilibre à tenir.
| Option | Ce qu'on apprend | Prix |
|---|---|---|
| **A. Vue de dessus, pattes à adhérence** : une patte posée accroche le sol (frottement fort), une patte levée glisse ; lever ou poser est commandé | coordination des pattes, propulsion, virages | aucun changement du monde ; pas d'équilibre |
| **B. Monde en 3D** | marche complète avec équilibre | changement d'échelle du projet : vision, champs, ombrage, rendu en 3D |
| **C. Labo de locomotion en vue de côté**, avec gravité, séparé de l'écosystème | équilibre, chute, marche bipède ou quadrupède | les corps appris ne vivent pas dans le biome |

À trancher avant le palier 9. A et C peuvent se combiner : C pour étudier, A pour l'écosystème.

## Précautions à prendre dès maintenant
Elles ne coûtent presque rien aujourd'hui et éviteront une refonte plus tard :
1. **Interface corps ↔ cerveau générique** : le corps déclare ses capteurs et ses actionneurs, le cerveau s'y câble via [[neurodev]]. Aucune brique ne suppose les quatre actions actuelles.
2. **Un plan de corps interchangeable dans [[fauna]]** : `CorpsSimple` (disque) maintenant, `CorpsArticulé` plus tard, derrière la même interface.
3. **Les sorties motrices sont des activations** (de 0 à 1 par actionneur), même pour « avancer » et « tourner ». Les muscles se brancheront de la même façon.
4. **Le coût énergétique d'une action se calcule à partir de son activation**, déjà via [[metabolism]].
5. **La période de l'horloge du corps est un paramètre** : 10 à 20 ms aujourd'hui, 2 à 4 ms avec la physique articulée.

## Conséquences
- Nouvelle brique prévue : `biomech` (couche 1, réutilisable) : encapsulation de Box2D, muscles, propriocepteurs. Éventuellement une application `app-locolab`, sur le modèle du labo neuro.
- Le coût de calcul augmente (physique par animal, motoneurones et propriocepteurs supplémentaires) ; il sera mesuré au palier 9.
