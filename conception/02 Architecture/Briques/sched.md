---
tags: [brique]
couche: 0
dépend_de: [core]
statut: en cours
palier: 0
---
# sched

**But.** Faire avancer le temps avec plusieurs horloges, de façon déterministe et parallèle.

**Responsabilités**
- Enregistrement de systèmes avec leur période et leur priorité. Une horloge est une période, comptée en temps neuronal : toutes le sont.
- Le facteur de compression K relève du calendrier ([[T0.7 - Temps, calendrier, hash]]), pas de `sched`. Voir [[Horloges et ordonnancement]].
- Exécution parallèle par lots de taille fixe (pool de threads), en trois phases par système : préparer, résoudre (séquentielle), appliquer. Les systèmes passent l'un après l'autre ([[ADR-0048 Ordre des systèmes et lots de taille fixe]]).
- **Sous-cyclage** : un système peut avancer en interne de N pas d'une horloge plus fine, entité par entité (cas du cerveau).
- Point d'extension pour partager le pool de threads avec d'autres bibliothèques : au palier 11 (pas encore livré ; [[Feuille de route]]).
- Le rythme d'affichage (temps réel, accéléré, vitesse maximale) relève des applications : `sched` avance aussi vite qu'on le lui demande.

**Invariants**
- Chaque système est appelé exactement au rythme déclaré.
- **Résultat identique quel que soit le nombre de threads**, erreurs comprises : après une erreur, l'ordonnanceur s'arrête pour de bon.

**Spécification détaillée** : tranche T0.9 de [[Palier 0 - Fondations]]. Livré par [[T0.9 - Horloges, phases, parallélisme]] : `lots.hpp` (`Lot`, `Decoupage`), `systeme.hpp` (`Contexte`, `Systeme`) et `ordonnanceur.hpp` (`Inscription`, `Ordonnanceur`), dans `libs/sched/include/alife/sched/`.

**Tests clés**
- Comptage d'appels par système sur une durée donnée.
- Hash d'état identique avec 1, 2, 8 et 16 threads, sur un système factice.
