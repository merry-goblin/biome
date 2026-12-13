---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0021 Trajectoire vers la 3D

## Contexte
Le monde commence en 2D, mais **devra passer en 3D**. Le changement est prévu au palier 10. Il faut que ce passage ne demande pas de tout réécrire.

## Constat : un biome terrestre est surtout du « 2,5D »
- Le sol est une **surface** : les plantes y sont ancrées, l'eau et les nutriments y circulent.
- Les plantes ont **déjà une hauteur** et une canopée : l'ombrage est déjà pensé en hauteur.
- Les animaux terrestres se déplacent **sur** le sol.

Ce qui change vraiment en 3D : le relief, la gravité et l'équilibre, la direction du soleil (ombres portées), la vision en élévation, le rendu. Le volume complet (vol, nage) reste hors périmètre.

## Décision
Concevoir dès maintenant en « 2D prête pour la 3D » :
1. **Convention d'axes** : Z vers le haut, le sol est le plan XY.
2. **Positions en 3D** (`Vec3`) dès le départ, avec z = altitude du sol (0 tant que le sol est plat). Le surcoût mémoire est négligeable devant celui des neurones.
3. **L'index spatial reste horizontal** (XY) : il reste valable en 3D pour des organismes terrestres. Les requêtes de vision deviennent 3D au palier 10.
4. **Les champs restent des grilles sur la surface du sol.** Le relief devient simplement un champ de plus (altitude), et l'eau pourra s'écouler vers le bas.
5. **L'ombrage se calcule selon une direction de soleil**, verticale tant que le monde est en 2D. Au palier 10, cette direction suit l'heure et la saison.
6. **Les corps sont des formes 3D** (capsule, sphère, boîte) gérées par le moteur physique ([[ADR-0022 Moteur physique Jolt]]), **verrouillées dans le plan** pendant la phase 2D. Passer en 3D revient à lever ce verrou et à ajouter la gravité.
7. **Les sens sont définis dans le repère du corps**, avec une élévation nulle en 2D.
8. **Le rendu est isolé dans les applications** : le noyau de simulation n'a aucune dépendance graphique. Seul le visualiseur change au palier 10.
9. Le **tore** s'applique au plan horizontal ; il reste valable avec un relief périodique.

## Conséquences
- (+) Le passage en 3D touche quelques briques ([[spatial]] pour la vision, [[fields]] pour l'altitude, [[flora]] pour la direction du soleil, le visualiseur), pas toute l'architecture.
- (−) Un peu de généralité dès la phase 2D : des `Vec3` et des formes 3D là où des disques suffiraient.
- La technologie de rendu 3D reste à choisir avant le palier 10.
