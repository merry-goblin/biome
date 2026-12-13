---
tags: [adr]
statut: acceptée
date: 2026-12-08
---
# ADR-0008 Tests écrits avant le code par un agent distinct

> [!note] Complétée le 2026-12-11
> Cérémonie selon la nature de la tranche, PR GitHub, commit de la porte inscrit dans la fiche, blocages réels des agents : voir [[ADR-0026 Méthode révisée après audit]].

## Contexte
Le code sera produit en grande partie par des agents IA. Un agent qui écrit le code et ses tests a tendance à valider sa propre implémentation plutôt que la spécification.

## Décision
Pour chaque tranche : spécification validée → tests écrits par un agent rédacteur qui ne voit pas l'implémentation → code écrit par un agent implémenteur qui n'a pas le droit de modifier les tests → revue par un agent à contexte vierge. Trois portes de validation humaine. Les PR d'implémentation qui modifient des tests sont rejetées en CI.

## Conséquences
- (+) Les tests reflètent la spécification ; qualité plus stable.
- (−) Plus d'étapes par tranche ; il faut des tranches petites pour garder un rythme.
- Exception encadrée : les branches d'exploration (*spike*), jetées après usage.

Voir [[Méthode de développement]] et [[Agents et orchestration]].
