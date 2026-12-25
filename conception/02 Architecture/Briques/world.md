---
tags: [brique]
couche: 3
dépend_de: [core, spatial, fields, sched, metrics, genetics, metabolism, neuro, neurodev, bodydev, biomech, environment, flora, fauna, interactions]
statut: en cours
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

**Livré au palier 0** ([[T0.11 - Monde de particules, commandes, rejeu]]) : le **monde de particules**, factice et sans biologie, qui vérifie le déterminisme, la conservation et le rejeu. Il ne dépend que de `core`, `spatial`, `sched` et `metrics` ; la liste en tête de note est la cible.
- `particules.hpp`, dans `libs/world/include/alife/world/` : `MondeParticules`, `Depart`, `Parametres`, `Particule`, `Reponse`, `Refus`.
- Ordre à chaque instant : les commandes de cet instant (par [[command]], entre deux avancements), puis les systèmes **mesure**, **mouvement** et **échange**. Sans registre, pas de mesure.
- Un réservoir paie les particules ajoutées et reçoit l'énergie des particules retirées : le total ne change jamais, aux arrondis près.
- Il est gardé après le palier 0, pour distinguer une faute de la machine d'une faute de la biologie (question 4 de la fiche).

**Spécification détaillée** : tranche T0.11 de [[Palier 0 - Fondations]].

**Tests clés.** Principalement des **tests de scénario** (voir [[Stratégie de tests]]), plus des tests d'intégration ciblés sur la résolution des conflits.
