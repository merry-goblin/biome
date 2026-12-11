---
tags: [brique]
couche: 3
dépend_de: [core, world]
statut: à spécifier
palier: 3
---
# persist

**But.** Sauvegarder, recharger et bifurquer une simulation.

**Responsabilités**
- Instantané binaire complet et versionné. Les générateurs aléatoires n'ont pas d'état à sauvegarder ([[ADR-0024 Aléatoire à compteur]]) ; l'état du moteur physique, lui, est sauvegardé.
- Migration des anciens formats, ou refus explicite.
- Bifurcation : à partir d'un instantané, lancer plusieurs suites avec des commandes différentes.

**Invariants**
- Sauvegarder, recharger puis avancer de N pas donne le même hash qu'avancer de N pas sans sauvegarde.

**Tests clés**
- Aller-retour avec hash identique.
- Refus propre d'un fichier corrompu ou d'une version inconnue.
