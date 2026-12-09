---
tags: [modèle]
brique: "[[genetics]]"
statut: proposé
---
# Modèle - Génétique et évolution

## Principes
- **Sélection naturelle uniquement** : aucune fonction de fitness explicite. Ceux qui survivent et se reproduisent transmettent leurs gènes.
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
- Recombinaison si reproduction sexuée.
- Distance génétique : base de la compatibilité reproductive, d'où l'émergence possible d'espèces.

## Garde-fous écologiques
- Option d'**immigration** : réintroduction ponctuelle d'individus ou de semences pour éviter une extinction totale pendant la mise au point.
- **Population fondatrice** : génomes conçus à la main ou tirés aléatoirement dans des plages viables.

## Tests
- Propriétés de [[genetics]] (bornes, validité).
- Scénario : sous une pression de sélection connue (par exemple une sécheresse prolongée), le trait attendu (investissement racinaire) dérive dans le bon sens sur plusieurs graines aléatoires.
