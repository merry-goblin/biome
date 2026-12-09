---
tags: [brique]
couche: 1
dépend_de: [core]
statut: à spécifier
palier: 4
---
# neuro

**But.** Simuler un réseau de neurones avec une neurophysiologie fonctionnelle. La brique ignore tout du corps et de l'écosystème.

**Responsabilités**
- Neurones à **compartiments réduits** (soma + 0 à 3 dendrites) avec **populations de canaux comptées** ; potentiel d'action AdEx au soma. Voir [[ADR-0014 Neurone à compartiments réduits et canaux comptés]].
- Synapses à stock de vésicules, **effectifs de récepteurs** AMPA/NMDA/GABA par synapse, agrégation événementielle par compartiment.
- Calcium, plasticité calcique, traces d'éligibilité.
- Neuromodulateurs génériques (décrits par des données), astrocytes, homéostasie par ajustement des effectifs de canaux.
- **Énergie consommée**, fournie en sortie.
- Disposition mémoire orientée données (structures de tableaux) pour la performance.

**Interface**
- Entrée : courants ou taux pour les neurones sensoriels, à chaque pas.
- Sortie : activité des neurones moteurs, énergie consommée, observables pour l'inspection.

**Invariants**
- Stabilité numérique au pas choisi.
- Déterminisme (le bruit vient du flux aléatoire de l'entité).

**Tests clés.** Voir les tests de fidélité dans [[Modèle - Neurophysiologie]].

**Budgets.** Coût par neurone-pas et par événement synaptique, à fixer au palier 4.

**Réutilisable** pour tout projet de neurosciences computationnelles.
