---
tags: [brique]
couche: 2
dépend_de: [core, spatial, fields, genetics, metabolism, neuro, neurodev]
statut: à spécifier
palier: 5
---
# fauna

**But.** Faire vivre les animaux : corps, sens, actions, physiologie, reproduction, et liaison avec le cerveau.

**Responsabilités.** Voir [[Modèle - Faune]].
- **Adaptateur corps ↔ cerveau** : codage des sens en courants, décodage de l'activité motrice en actions.
- Envoi de l'énergie consommée par le cerveau vers [[metabolism]].
- Le cerveau est accessible **derrière une interface** : on peut le remplacer par un cerveau simplifié pour tester le reste.
- Le **corps** vient de [[bodydev]] (plan de corps génétique) et de [[biomech]] (physique Jolt) : une capsule paramétrique d'abord, un corps articulé au palier 10 ([[ADR-0023 Morphologie génétique]], [[ADR-0020 Corps articulés et muscles]]). Le plan de corps déclare ses capteurs et ses actionneurs ; les sorties motrices sont des activations de 0 à 1.

**Invariants**
- Conservation de l'énergie et du nutriment N.
- Aucune action sans coût énergétique.

**Tests clés**
- Intégration avec [[biomech]] : la poussée et la rotation produisent les déplacements attendus.
- Sens : sur une géométrie connue, la vision et l'odorat renvoient les valeurs attendues.
- Bilans métaboliques de la digestion.
