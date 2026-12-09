---
tags: [vision]
statut: validé
---
# Périmètre et non-objectifs

## Dans le périmètre
- Monde 2D continu, de taille paramétrable, en tore par défaut (murs en option). Voir [[ADR-0011 Taille du monde paramétrable et profils]] et [[ADR-0012 Topologie du monde]].
- Plantes, herbivores, carnivores. La décomposition est représentée par un flux (stock de matière morte vers nutriments).
- Interaction utilisateur **optionnelle** : la simulation doit pouvoir tourner sans aucune intervention.
- Trois applications : visualisation et inspection, exécution sans interface, bac à sable neuro.

## Hors périmètre (pour l'instant)
- La 3D.
- Le moteur physique et les corps articulés : **prévus au palier 9**, en fin de projet ([[ADR-0020 Corps articulés et muscles]]).
- La simulation moléculaire, ou un Hodgkin-Huxley complet pour chaque neurone.
- Champignons, micro-organismes et décomposeurs explicites.
- Une dimension « jeu » (objectifs, score).
- Le réseau et le multijoueur.

## Ordres de grandeur visés
Trois profils, à densités constantes ([[ADR-0011 Taille du monde paramétrable et profils]]) :

| Profil | Monde | Animaux | Neurones par animal | Plantes |
|---|---|---|---|---|
| `mini` | 30 × 30 m | 10 à 20 | 100 à 300, ponctuels | ~1 000 |
| `standard` | 100 × 100 m | 50 à 150 | 300 à 1 000 | ~10 000 |
| `grand` | 250 × 250 m | 200 à 300 | 500 à 2 000 | ~50 000 |

Objectif de vitesse : au moins le temps réel neuronal sur un CPU 8 cœurs en profil `standard`. Les neurones à dendrites ([[ADR-0014 Neurone à compartiments réduits et canaux comptés]]) coûtent environ ×3 à ×5 : ces chiffres seront recalibrés au palier 4. Ce sont des **budgets** qui serviront de tests de performance (voir [[Stratégie de tests]]).
