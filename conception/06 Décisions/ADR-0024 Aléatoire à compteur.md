---
tags: [adr]
statut: proposée
date: 2026-12-09
---
# ADR-0024 Aléatoire à compteur

## Contexte
[[ADR-0007 Déterminisme et reproductibilité]] exige des résultats identiques quel que soit le nombre de threads. La conception initiale prévoyait un générateur PCG avec un flux par entité : chaque entité porte alors un état qui évolue à chaque tirage, qu'il faut sauvegarder, et dont l'avancement dépend de l'ordre des tirages.

## Décision proposée
Un **générateur à compteur** (Philox4x32-10, famille Random123) : chaque tirage est une **fonction pure** de (graine globale, identifiant d'entité, usage, instant, rang du tirage).

## Pourquoi
- **Aucun état** : rien à sauvegarder dans les instantanés, rien à synchroniser entre threads.
- **Indépendant de l'ordre d'exécution** : une entité obtient les mêmes nombres, qu'elle soit traitée en premier ou en dernier, par un thread ou un autre.
- **Flux séparés par usage** : ajouter un tirage pour la mutation ne décale pas ceux du mouvement. Une modification locale ne change pas tous les résultats de la simulation.
- Générateur éprouvé (utilisé notamment dans des bibliothèques de calcul scientifique et d'apprentissage automatique), qui passe les batteries de tests statistiques usuelles.

## Conséquences
- (+) Déterminisme multithread presque gratuit, instantanés plus simples ([[persist]]).
- (−) Un tirage coûte un peu plus qu'un PCG ; négligeable devant le reste. À vérifier au benchmark.
- Remplace la mention de PCG dans [[core]].
