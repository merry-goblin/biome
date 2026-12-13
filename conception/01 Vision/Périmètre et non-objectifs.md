---
tags: [vision]
statut: validé
---
# Périmètre et non-objectifs

## Dans le périmètre
- Monde 2D continu, puis **3D au palier 10** ([[ADR-0021 Trajectoire vers la 3D]]), de taille paramétrable, en tore par défaut (murs en option). Voir [[ADR-0011 Taille du monde paramétrable et profils]] et [[ADR-0012 Topologie du monde]].
- Plantes, herbivores, carnivores. La décomposition est représentée par un flux (stock de matière morte vers nutriments).
- Interaction utilisateur **optionnelle** : la simulation doit pouvoir tourner sans aucune intervention.
- Trois applications : visualisation et inspection, exécution sans interface, bac à sable neuro.

## Hors périmètre (pour l'instant)
- Le vol et la nage : le monde 3D reste terrestre.
- Les corps articulés avant le passage en 3D : ils arrivent au palier 11 ([[ADR-0020 Corps articulés et muscles]]).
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

Machine de référence : le PC fixe d'Alexandre (6 cœurs, 12 threads, GPU GTX 1060 6 Go). Le niveau de cerveau des populations dépend du profil ([[ADR-0027 Échelle de cerveaux et amorçage]]) : les populations qui évoluent ont des cerveaux simples (B1), les cerveaux détaillés sont réservés aux individus focaux et au labo. Les chiffres ci-dessus sont **provisoires** : ils seront recalibrés par l'exploration E1 (coût réel d'un neurone). Ce sont des **budgets** qui serviront de tests de performance (voir [[Stratégie de tests]]).
