---
tags: [architecture]
statut: validé (révisé le 2026-12-11)
---
# Architecture générale

## Principes
1. **Couches et graphe acyclique.** Une brique ne dépend que de briques de couches inférieures ou de la même couche déclarées avant elle. Aucun cycle n'est permis, et CMake le vérifie à la configuration. Voir [[ADR-0006 Briques indépendantes]].
2. **Un noyau sans graphisme.** Toute la simulation est une bibliothèque sans dépendance graphique. Les applications ne font que la consommer.
3. **Des données simples entre briques.** Les briques échangent des structures de données, sans singleton ni état global mutable. Les rappels (callbacks) entre briques sont évités.
4. **Les modèles génériques ignorent l'écosystème.** `neuro` ne sait pas ce qu'est un herbivore, et `genetics` ne sait pas ce qu'est une plante. Ces briques sont réutilisables dans d'autres projets.
5. **Le déterminisme dès la conception.** Voir [[ADR-0007 Déterminisme et reproductibilité]].
6. **Une seule voie d'entrée pour agir sur le monde.** Toute modification (utilisateur, scénario, test) passe par `command`, qui possède le monde et ne le donne **qu'en lecture seule** ([[ADR-0050 Commandes datées, journal et rejeu]]).

## Couches
```mermaid
graph BT
  subgraph C0[Couche 0 - Fondations]
    core; spatial; fields; sched; metrics
  end
  subgraph C1[Couche 1 - Modèles génériques]
    genetics; metabolism; neuro; neurodev; bodydev; biomech
  end
  subgraph C2[Couche 2 - Modèles écologiques]
    environment; flora; fauna
  end
  subgraph C3[Couche 3 - Monde]
    interactions; world; command; scenario; persist
  end
  subgraph C4[Couche 4 - Applications]
    viewlib[viewer]; viewer[app-viewer]; headless[app-headless]; neurolab[app-neurolab]
  end
  C1 --> C0
  C2 --> C1
  C3 --> C2
  C4 --> C3
  neurolab --> neuro
```
Le détail des dépendances est dans le [[Catalogue des briques]].

## Organisation du dépôt (proposition)
```
biome/                   ← dépôt GitHub merry-goblin/biome
├── conception/          ← ce vault
├── libs/
│   └── <brique>/
│       ├── include/alife/<brique>/   ← interface publique
│       ├── src/                      ← implémentation
│       ├── tests/                    ← unitaires, propriétés, fidélité
│       ├── bench/                    ← micro-benchmarks
│       ├── README.md                 ← contrat de la brique
│       └── CLAUDE.md                 ← contexte minimal pour les agents
├── apps/
│   ├── viewer/  headless/  neurolab/   ← une application est déclarée comme une brique, en couche 4
├── scenarios/           ← scénarios et critères d'acceptation des paliers
├── tools/               ← scripts (vérification du graphe de dépendances…)
├── .claude/agents/      ← définitions des agents
├── CLAUDE.md  README.md  LICENSE (MIT)
├── .gitignore  .gitattributes
├── CMakeLists.txt  CMakePresets.json  vcpkg.json
```

## Déroulé d'un pas de simulation (vue d'ensemble)
Les **commandes** datées de l'instant sont appliquées **avant** le pas, mesure comprise ([[command]]).

1. `sched` détermine quels systèmes doivent tourner à ce pas, selon leurs horloges.
2. **Lecture** : chaque système lit l'état `t` (double tampon).
3. **Calcul** en parallèle par lots d'entités ; chaque système écrit ses **intentions** (manger, se déplacer, émettre une odeur…).
4. **Résolution** déterministe des conflits (deux herbivores sur la même plante, par exemple) dans un ordre stable par identifiant d'entité.
5. **Application** : on obtient l'état `t+1`.

Les métriques ne ferment pas le pas : la **mesure passe la première**, avant les autres systèmes. Une valeur datée de t décrit ainsi l'état à l'instant t, et l'état de départ est mesuré ([[T0.10 - Séries, événements, export]] ; branchement fait en T0.11).

Les étapes 2 à 5 se font **système par système** : un système les parcourt toutes avant que le suivant commence, et le suivant lit ce qu'il vient d'écrire. « t » et « t+1 » s'entendent à l'intérieur d'un système ([[ADR-0048 Ordre des systèmes et lots de taille fixe]]).

Voir [[Horloges et ordonnancement]].
