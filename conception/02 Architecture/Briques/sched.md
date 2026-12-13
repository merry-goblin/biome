---
tags: [brique]
couche: 0
dépend_de: [core]
statut: à spécifier
palier: 0
---
# sched

**But.** Faire avancer le temps avec plusieurs horloges, de façon déterministe et parallèle.

**Responsabilités**
- Enregistrement de systèmes avec leur période et leur horloge (neuronale ou écologique).
- Gestion du facteur de compression K. Voir [[Horloges et ordonnancement]].
- Exécution parallèle par lots d'entités (pool de threads), avec phases lecture → calcul → résolution → application.
- **Sous-cyclage** : un système peut avancer en interne de N pas d'une horloge plus fine, entité par entité (cas du cerveau).
- Point d'extension pour partager le pool de threads avec d'autres bibliothèques.
- Le rythme d'affichage (temps réel, accéléré, vitesse maximale) relève des applications : `sched` avance aussi vite qu'on le lui demande.

**Invariants**
- Chaque système est appelé exactement au rythme déclaré.
- **Résultat identique quel que soit le nombre de threads.**

**Spécification détaillée** : tranche T0.9 de [[Palier 0 - Fondations]].

**Tests clés**
- Comptage d'appels par système sur une durée donnée.
- Hash d'état identique avec 1, 2, 8 et 16 threads, sur un système factice.
