---
tags: [adr]
statut: acceptée
date: 2026-12-11
---
# ADR-0028 Réalisme jugé sur des phénomènes observables

Issue de la décision d'Alexandre (Q8, sur recommandation de Claude).

## Décision
Le réalisme se juge à deux niveaux :
1. **Fidélité des mécanismes** : chaque mécanisme, testé isolément, reproduit un comportement connu de la biologie (test de fidélité). Exemple : la fréquence de décharge d'un neurone baisse pendant une stimulation prolongée, quand ses vésicules s'épuisent.
2. **Phénomènes dans le biome** : chaque palier liste des **phénomènes observables** attendus, chacun attribué à un mécanisme par une expérience de contrôle (ablation, comparaison avec B0). Exemples : les plantes s'étiolent sous les arbres ; un herbivore évite une plante toxique après quelques bouchées, mais plus quand la plasticité est désactivée.

La présence d'un mécanisme ne suffit pas : c'est le phénomène observé, et expliqué, qui compte. Alexandre doit pouvoir le vérifier de ses yeux dans le visualiseur, et les métriques le confirmer.

## Conséquences
- Chaque palier de la [[Feuille de route]] a une section « Phénomènes attendus ».
- Le visualiseur doit permettre de voir ces phénomènes (inspecteurs, courbes, comparaison de deux simulations).
