---
tags: [brique]
couche: 3
dépend_de: [core, spatial, fields, sched, metrics, genetics, metabolism, neuro, neurodev, bodydev, biomech, environment, flora, fauna, interactions]
statut: à spécifier
palier: 0
---
# world

**But.** Composer l'écosystème. C'est la seule brique qui connaît l'ensemble.

**Responsabilités**
- Registre des entités, création et destruction.
- Enregistrement des systèmes dans [[sched]].
- Appel de [[interactions]] (ombrage, broutage, prédation, résolution des conflits).
- Cycle matière morte → nutriments.
- Émission des métriques.

**Invariants**
- Invariants globaux de [[Flux énergie et matière]].
- Déterminisme.

**Spécification détaillée** : tranche T0.11 de [[Palier 0 - Fondations]] (squelette et monde de particules).

**Tests clés.** Principalement des **tests de scénario** (voir [[Stratégie de tests]]), plus des tests d'intégration ciblés sur la résolution des conflits.
