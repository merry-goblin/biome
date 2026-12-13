---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0022 Moteur physique Jolt

## Contexte
Le monde passera en 3D ([[ADR-0021 Trajectoire vers la 3D]]) et les corps deviendront articulés ([[ADR-0020 Corps articulés et muscles]]). Box2D, envisagé plus tôt, est **uniquement 2D** : il aurait fallu en changer. Alexandre connaît Bullet et laisse le choix à Claude.

## Options
| | Jolt Physics | Bullet | Box2D v3 |
|---|---|---|---|
| Dimensions | 3D, avec verrouillage possible dans un plan 2D | 3D | 2D seulement |
| Licence | MIT | zlib | MIT |
| Déterminisme | sur un même binaire par défaut ; **entre plateformes en option** (~8 % plus lent) | moins mis en avant | oui |
| Articulations motorisées, ragdolls | oui (pivot, swing-twist, 6 degrés de liberté, avec moteurs) | oui (multicorps Featherstone) | oui, en 2D |
| Multithread | oui, conçu pour | limité | oui |
| Maintenance | active (utilisé par Horizon Forbidden West, intégré à Godot 4.4) | **dernière version stable en 2022** | active |

## Décision
**Jolt Physics**, encapsulé dans la brique `biomech` (couche 1).
- Pendant la phase 2D, les corps sont verrouillés en mode `Plane2D` : déplacement en X et Y, rotation autour de Z seulement. C'est exactement le monde vu de dessus avec Z vers le haut.
- ~~Compilation avec le déterminisme entre plateformes activé~~ : abandonné ([[ADR-0025 Déterminisme sur une même plateforme]]). Le port vcpkg ne le permet d'ailleurs pas. Jolt est déterministe sur un même binaire, ce qui suffit.
- Jolt est utilisé **sans multithread** jusqu'au palier 11 : quelques centaines de capsules ne le justifient pas, et cela évite les questions d'ordre ([[Audit 2026-12-10]], A18). Son état est sauvegardé par [[persist]].
- `biomech` arrive **dès le palier 6**, avec des corps simples. Les corps articulés et les muscles s'y ajoutent au palier 11.

## Pourquoi pas Bullet
Bullet est solide et bien connu, mais il évolue peu depuis 2022 et le déterminisme n'y est pas une priorité. Jolt couvre les deux phases (2D verrouillée puis 3D) avec la même API.

## Conséquences
- (+) Une seule bibliothèque physique du palier 6 jusqu'à la fin ; le passage en 3D consiste à lever le verrou `Plane2D`.
- (+) Les collisions, masses et inerties découlent de la forme réelle du corps, qui est génétique.
- (−) Une dépendance de plus dès le palier 6. Le reste du code n'appelle jamais Jolt directement : seule `biomech` le connaît.
- Les fonctions trigonométriques du code de simulation doivent elles aussi être déterministes (voir [[Conventions de code]]).
