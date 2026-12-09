---
tags: [brique]
couche: 0
dépend_de: [core]
statut: à spécifier
palier: 0
---
# metrics

**But.** Rendre la simulation observable. Les tests de scénario reposent sur cette brique.

**Responsabilités**
- Séries temporelles : populations, biomasse, énergie, stocks des champs, traits moyens.
- Journal d'événements : naissance, mort (avec sa cause), reproduction, prédation.
- Généalogie : parents de chaque individu, pour reconstruire la phylogénie.
- Instantanés échantillonnés d'individus (états internes, activité neuronale résumée).
- Export CSV, et un format binaire compact pour les longues simulations.
- Budget mémoire : agrégation et sous-échantillonnage configurables.

**Invariants**
- L'observation ne modifie jamais la simulation : activer ou non les métriques laisse le hash d'état identique.

**Spécification détaillée** : tranche T0.10 de [[Palier 0 - Fondations]].

**Tests clés**
- Séries exactes sur un système factice.
- Hash d'état identique avec et sans métriques.
