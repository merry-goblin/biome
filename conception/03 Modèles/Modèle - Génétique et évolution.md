---
tags: [modèle]
brique: "[[genetics]]"
statut: validé dans ses grandes lignes ; détaillé à chaque palier
---
# Modèle - Génétique et évolution

## Principes
- **Sélection naturelle dans le biome** : aucune fonction de fitness explicite. Ceux qui survivent et se reproduisent transmettent leurs gènes.
- **Exception documentée** : une sélection explicite est autorisée pour pré-évoluer des fondateurs dans une arène simplifiée et dans les labos (locomotion par exemple), jamais dans le biome ([[ADR-0027 Échelle de cerveaux et amorçage]]).
- **Encodage indirect** pour le cerveau : le génome code des règles de construction ([[neurodev]]), pas des poids synaptiques.
- **Évolution de la capacité d'apprendre** : les paramètres de plasticité (seuils calciques, sensibilités aux neuromodulateurs) sont génétiques. L'évolution façonne l'apprentissage, et l'apprentissage oriente l'évolution (effet Baldwin).

## Génomes
| Organisme | Contenu |
|---|---|
| Plante | quelques dizaines de gènes paramétriques (normes de réaction, semences, défenses) |
| Animal | gènes paramétriques (corps, sens, digestion, reproduction) + gènes structurés (règles de développement du cerveau) |

## Opérateurs
- Mutation gaussienne, avec un taux et une échelle propres à chaque gène.
- Duplication et suppression de règles (gènes structurés) : permet au cerveau de se complexifier.
- Recombinaison si reproduction sexuée ; chez les plantes, le père est choisi par pollinisation ([[ADR-0032 Espèces fondatrices et pollinisation]]).
- Distance génétique : base de la compatibilité reproductive, d'où l'émergence possible d'espèces. Les espèces sont détectées après coup, en regroupant les génomes ; cette analyse n'influence pas la simulation ([[ADR-0032 Espèces fondatrices et pollinisation]]).

## Garde-fous écologiques
- **Immigration** : paramètre de scénario permanent et mesuré (les immigrants sont distingués dans les métriques), pour éviter les extinctions par hasard dans des populations de taille limitée.
- **Hétérogénéité spatiale et refuges** : taches de ressources, zones abritées, murs en option.
- **Population fondatrice** : génomes conçus à la main ou tirés aléatoirement dans des plages viables.

## Tests
- Propriétés de [[genetics]] (bornes, validité).
- Scénario : sous une pression de sélection connue (par exemple une sécheresse prolongée), le trait attendu (investissement racinaire) dérive dans le bon sens sur plusieurs graines aléatoires.
