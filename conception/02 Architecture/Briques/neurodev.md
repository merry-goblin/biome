---
tags: [brique]
couche: 1
dépend_de: [core, genetics, neuro]
statut: à spécifier
palier: 6
---
# neurodev

**But.** Construire un réseau [[neuro]] à partir d'un génome [[genetics]]. Le génome code des règles de construction, pas des poids.

**Responsabilités**
- Populations de neurones : nombre, type, paramètres.
- Règles de connexion probabilistes entre populations, densités initiales de récepteurs.
- Placement des astrocytes et des populations neuromodulatrices.
- Câblage aux **ports** sensoriels et moteurs déclarés par le consommateur (par exemple [[fauna]]).
- Option : maturation progressive au début de la vie.
- Les règles doivent pouvoir produire des **circuits oscillants** (inhibition mutuelle et adaptation), base des générateurs de rythme de la marche ([[ADR-0020 Corps articulés et muscles]]).

**Plafonds** : le nombre de neurones, de synapses par neurone et de compartiments est borné par le profil ; le génome varie à l'intérieur de ces plafonds, avec un coût énergétique croissant ([[ADR-0027 Échelle de cerveaux et amorçage]]).

**Invariants**
- Même génome et même graine aléatoire → même réseau.

**Tests clés**
- Statistiques de connectivité conformes aux règles (sur un grand nombre de constructions).
- Ports sensoriels et moteurs toujours câblés.
