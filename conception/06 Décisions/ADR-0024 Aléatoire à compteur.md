---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0024 Aléatoire à compteur

> [!note] Précisée par T0.6
> [[T0.6 - Aléatoire à compteur]] (porte du 2026-12-23) : l'« instant » de la décision est le **numéro de pas** de l'horloge à laquelle appartient l'usage ; le coût d'un tirage sera mesuré en T0.8. La décision ne change pas.

> [!note] Précisée par T0.8
> [[T0.8 - Index spatial et topologie]] : coûts mesurés sous Cachegrind (Linux, Clang), en instructions par tirage : `mot` 67, `uniforme` 151, `entier` 86, `normale` 486 ; ouverture d'un flux puis `mot` : 219. Les deux coûts signalés par T0.6 (contrôles de `normale`, division d'`entier`) ne justifient aucun changement. La décision ne change pas.

## Contexte
[[ADR-0007 Déterminisme et reproductibilité]] exige des résultats identiques quel que soit le nombre de threads. La conception initiale prévoyait un générateur PCG avec un flux par entité : chaque entité porte alors un état qui évolue à chaque tirage, qu'il faut sauvegarder, et dont l'avancement dépend de l'ordre des tirages.

## Décision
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
