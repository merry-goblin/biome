---
tags: [adr]
statut: acceptée
date: 2026-12-30
---
# ADR-0055 Une simulation par type de monde

> Acceptée par Alexandre le 2026-12-30, à la validation de la spécification du palier 1.

Précise [[command]] et prolonge [[ADR-0050 Commandes datées, journal et rejeu]]. Issue de la spécification du [[Palier 1 - Écosystème jouet]] ; répond à un report de [[T0.11 - Monde de particules, commandes, rejeu]].

## Contexte
`Simulation` possède un monde, ses commandes en attente et son journal. Elle est écrite pour le monde de particules, qu'on garde ([[world]]). L'écosystème a un autre départ, d'autres commandes et d'autres refus. Les scénarios, `biome-headless` et le visualiseur doivent piloter les deux.

Options :
- **A. Un modèle C++ (`template`)** : `BasicSimulation<World, Command>`, une version par monde, fabriquée à la compilation.
- **B. Une classe de base `World`**, avec des fonctions virtuelles. Il faut alors une seule liste de commandes pour tous les mondes, et chaque monde refuse à l'exécution celles des autres.
- **C. Copier `Simulation`** pour chaque monde : deux codes de dates et de rejeu à tenir d'accord.

## Décision
Option A.
1. Un monde pilotable fournit : son départ, l'avance dans le temps, l'instant atteint, son hash, et la réponse à chacune de ses commandes. Un `concept` C++ le vérifie à la compilation.
2. Les règles d'ADR-0050 sont écrites une seule fois, dans `BasicSimulation`.
3. `Simulation` reste le nom de celle des particules ; `EcosystemSimulation` est celle de l'écosystème.
4. Un scénario choisit son monde par `world.type` ; le code qui en dépend est choisi une fois, à la lecture.

## Conséquences
- (+) Une commande destinée à l'autre monde ne compile pas.
- (+) Les tests et les états de référence du palier 0 ne changent pas.
- (−) Le code de `BasicSimulation` passe dans un en-tête, et se compile une fois par monde.
- (−) Une application qui accepte les deux mondes a deux branches. Acceptable pour deux mondes ; à revoir s'il en vient un troisième.

## Liens
[[command]] · [[world]] · [[scenario]] · [[ADR-0050 Commandes datées, journal et rejeu]] · [[ADR-0051 Format des scénarios et des verdicts]]
