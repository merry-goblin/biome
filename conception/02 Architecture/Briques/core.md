---
tags: [brique]
couche: 0
dépend_de: []
statut: à spécifier
palier: 0
---
# core

**But.** Types et outils de base partagés par toutes les briques.

**Responsabilités**
- `Vec2`, `Vec3` et géométrie (distances, intersections, rayons). Convention : **Z vers le haut**, sol = plan XY ([[ADR-0021 Trajectoire vers la 3D]]).
- Fonctions trigonométriques **déterministes** (identiques sur toutes les plateformes).
- **Types forts pour les unités physiques** (énergie en J, masse en g, temps en s, longueur en m…) : une addition de joules et de grammes ne compile pas.
- Identifiants d'entités stables et non réutilisés.
- Générateur pseudo-aléatoire **à compteur** (Philox4x32-10) : un tirage est une fonction pure de (graine, entité, usage, instant, rang). Voir [[ADR-0024 Aléatoire à compteur]].
- **Distributions maison** (uniforme, normale, exponentielle…). Les distributions de `<random>` ne produisent pas les mêmes valeurs d'un compilateur à l'autre.
- **Temps** en entiers 64 bits de microsecondes de temps neuronal, et conversions vers le calendrier (jours, années).
- **Deux unités de temps physiques distinctes**, `SecondeNeuronale` et `SecondeEcologique`, converties explicitement par le facteur K ([[ADR-0029 Échelle du temps et des processus]]).
- Hachage d'état, pour les tests de déterminisme.

**Hors périmètre.** Toute notion biologique ou spatiale avancée.

**Invariants**
- Aucune dépendance externe hors STL.
- Même graine → même suite de tirages, sur toutes les plateformes.

**Spécification détaillée** : tranches T0.4, T0.6 et T0.7 de [[Palier 0 - Fondations]].

**Tests clés**
- Valeurs de référence figées pour le générateur et les distributions.
- Propriétés géométriques (symétrie, inégalité triangulaire).
- Compilation refusée pour les opérations entre unités incompatibles (tests de non-compilation).
