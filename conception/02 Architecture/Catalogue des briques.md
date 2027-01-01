---
tags: [architecture, briques]
statut: validé (révisé le 2026-12-11)
---
# Catalogue des briques

Chaque brique a sa note dans `Briques/`. Une brique doit pouvoir **tenir dans le contexte d'un agent** : son README, son interface publique, celles de ses dépendances directes et ses tests. Ordre de grandeur visé : quelques milliers de lignes au plus. Au-delà, on la scinde.

| Brique | Couche | But | Dépend de | Réutilisable ailleurs |
|---|---|---|---|---|
| [[core]] | 0 | Types de base, unités, aléatoire déterministe, hachage d'état | — (STL seule) | Oui |
| [[spatial]] | 0 | Index spatial 2D continu, requêtes de voisinage, rayons | core | Oui |
| [[fields]] | 0 | Champs scalaires maillés : diffusion, échantillonnage | core | Oui |
| [[sched]] | 0 | Ordonnanceur multi-horloges déterministe et parallèle | core | Oui |
| [[metrics]] | 0 | Séries temporelles, événements, généalogie, export | core | Oui |
| [[genetics]] | 1 | Génome générique, mutation, recombinaison | core | Oui |
| [[metabolism]] | 1 | Comptabilité énergie et matière, conservation | core | Oui |
| [[neuro]] | 1 | Simulation neurophysiologique d'un réseau | core | Oui |
| [[neurodev]] | 1 | Construction d'un réseau à partir d'un génome | core, genetics, neuro | Oui |
| [[bodydev]] | 1 | Construction d'un plan de corps à partir d'un génome | core, genetics | Oui |
| [[biomech]] | 1 | Physique des corps (Jolt), plus tard muscles et propriocepteurs | core (+ Jolt) | Oui |
| [[environment]] | 2 | Forçages climatiques : constants, cycliques, scriptés | core, fields | Partiellement |
| [[flora]] | 2 | Plantes : croissance, ombre, plasticité, semences | core, spatial, fields, genetics, metabolism | Non |
| [[fauna]] | 2 | Animaux : corps, sens, motricité, digestion, cerveau | core, spatial, fields, genetics, metabolism, neuro, neurodev, bodydev, biomech | Non |
| [[interactions]] | 3 | Interactions entre organismes : ombrage, broutage, prédation, résolution des conflits | core, spatial, fields, flora, fauna | Non |
| [[world]] | 3 | Composition du monde, boucle de simulation, cycle de la matière morte | toutes les couches 0 à 2, interactions | Non |
| [[command]] | 3 | API de commandes, journal, rejeu | core, metrics, world | Non |
| [[scenario]] | 3 | Lire un scénario, le simuler, juger ses critères | core, spatial, metrics, world, command | Non |
| [[persist]] | 3 | Sauvegarde, chargement, bifurcation | core, world | Non |
| [[viewer]] | 4 | Logique du visualiseur, sans SDL : caméra, temps, disques à dessiner | core, spatial, world, command | Non |
| [[Applications]] | 4 | Visualiseur, exécution sans interface, bac à sable neuro | core, world, command, scenario, persist, metrics, viewer (neurolab : neuro seul) | — |

## Briques prévues plus tard
| Brique | Couche | But | Palier |
|---|---|---|---|
| Visualiseur 3D | 4 | Rendu 3D du monde (technologie à choisir) | 9 ([[ADR-0021 Trajectoire vers la 3D]]) |
| `app-locolab` | 4 | Labo de locomotion, sur le modèle du labo neuro | 10 ([[ADR-0020 Corps articulés et muscles]]) |

## Règles
- Une brique expose une interface dans `include/alife/<brique>/`. Tout le reste est privé.
- Une brique ne lit jamais l'implémentation d'une autre, seulement son interface.
- Changer une interface publique passe par une tranche dédiée et une mise à jour de la note de brique.
