---
tags: [adr]
statut: acceptée
date: 2026-12-25
---
# ADR-0050 Commandes datées, journal et rejeu

Précise [[command]] et le principe 6 d'[[Architecture générale]] (« une seule voie d'entrée pour agir sur le monde »). S'appuie sur [[ADR-0048 Ordre des systèmes et lots de taille fixe]], point 1. Issue de la spécification de [[T0.11 - Monde de particules, commandes, rejeu]] (questions Q1 et Q3).

> [!note] Statut
> Acceptée par Alexandre le 2026-12-25, à la porte de T0.11 (questions Q1 et Q3 de la fiche).

## Contexte
Un scénario, un test et, au palier 1, un utilisateur agissent sur le monde pendant que le temps avance. Trois garanties sont attendues : une action datée d'un instant agit à cet instant et pas à un autre ; tout ce qui a changé le monde est connu ; départ et liste des actions suffisent à refaire la même simulation, au bit près ([[ADR-0007 Déterminisme et reproductibilité]]).

Les notes ne disent pas ce que devient une action impossible, datée du passé, ou placée entre deux pas. Options pour une action impossible : (A) sans effet, notée ; (B) erreur, simulation arrêtée. Options pour faire respecter la voie unique : une consigne ; ou un accès en lecture seule, que le compilateur vérifie.

## Décision
1. **Une commande est une donnée datée.** Elle s'applique après tous les pas qui commencent avant sa date, et avant tous ceux qui commencent à sa date, mesure comprise. Toute date convient : entre deux pas, le monde est toujours dans un état complet. À date égale, l'ordre est celui des demandes.
2. **Le passé ne se modifie pas** : une date antérieure à l'instant atteint est une erreur du programme, et rien ne change.
3. **Une commande impossible est sans effet** (option A). La simulation continue ; le journal garde la commande et sa raison. C'est l'application qui dit si un refus est grave : un scénario peut échouer pour cela, un visualiseur affiche un message.
4. **Le journal** contient les commandes que le monde a reçues, refus compris, avec leur date et la réponse. Celles qui attendent n'y sont pas. Il est en mémoire ; un fichier viendra avec le visualiseur (palier 1), quand des commandes ne seront plus écrites d'avance dans un scénario.
5. **Rejouer**, c'est créer une simulation du même départ et lui soumettre tout le journal. Le départ est une recette (graine, forme du monde, réglages), pas une copie de l'état. À partir du palier 3, un instantané de [[persist]] pourra en tenir lieu.
6. **Le hash d'état** couvre tout ce qui change au cours du temps et décide de la suite. Il ne couvre ni le départ, ni ce qui se recalcule, ni ce qui n'agit pas (mesures, nombre de threads, journal, commandes en attente).
7. **La voie unique tient par construction** : `command` possède le monde et ne le donne qu'en lecture seule.

## Conséquences
- (+) Une seule règle de date pour les scénarios, les tests et l'utilisateur ; avancer en une ou plusieurs fois donne le même résultat.
- (+) Un clic de trop ne perd pas une simulation de plusieurs heures.
- (+) Un rejeu refait aussi les refus : une divergence se voit dans le journal, à sa date.
- (−) Une application qui ne lit pas le journal ne voit pas un refus : à traiter en T0.12 pour les scénarios.
- (−) Une commande datée après la fin de la simulation n'est jamais appliquée, sans avertissement : à contrôler par l'application.
- (−) Le journal grossit avec le nombre de commandes ; négligeable pour des actions d'utilisateur.
- (−) Un système sous-cyclé n'égale l'horloge fine que si les commandes tombent sur un multiple de sa période ([[ADR-0048 Ordre des systèmes et lots de taille fixe]], point 8) : sans effet sur le rejeu, à savoir quand le cerveau arrivera.

## Liens
[[command]] · [[world]] · [[persist]] · [[Applications]] · [[ADR-0007 Déterminisme et reproductibilité]] · [[ADR-0025 Déterminisme sur une même plateforme]] · [[ADR-0048 Ordre des systèmes et lots de taille fixe]] · [[T0.11 - Monde de particules, commandes, rejeu]]
