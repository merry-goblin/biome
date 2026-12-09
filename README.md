# Biome — Artificial Life

Simulation d'un biome en 2D continu : une flore plastique et une faune dont le comportement émerge à la fois de l'**évolution** et d'un **apprentissage neurophysiologique** au cours de la vie (vésicules synaptiques, récepteurs, calcium, neuromodulateurs, astrocytes).

> **Statut : conception.** Aucun code n'est encore écrit. Toute la conception est dans le dossier [`conception/`](conception/), un vault [Obsidian](https://obsidian.md) : commencer par `00 Accueil.md`.

## Principes
- **C++20**, bibliothèques indépendantes en couches, noyau de simulation sans dépendance graphique.
- **Déterministe** : même graine aléatoire et même scénario donnent le même résultat.
- **Tests écrits avant le code**, par un agent distinct de celui qui implémente ; tests de code et tests de simulation (scénarios sur plusieurs graines aléatoires).
- **Progression par paliers**, chacun validé par des critères écrits à l'avance.

## Licence
MIT, voir [`LICENSE`](LICENSE).
