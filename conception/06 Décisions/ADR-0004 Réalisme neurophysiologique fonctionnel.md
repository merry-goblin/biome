---
tags: [adr]
statut: acceptée
date: 2026-12-08
---
# ADR-0004 Réalisme neurophysiologique fonctionnel

## Contexte
Alexandre veut que l'apprentissage émerge de la neurophysiologie (neurotransmetteurs, récepteurs, canaux, astrocytes) plutôt que d'une règle hebbienne écrite.

## Décision
Neurones AdEx avec quelques canaux optionnels, synapses à stock de vésicules, récepteurs AMPA/NMDA/GABA, plasticité calcique avec traces d'éligibilité, neuromodulateurs diffus, astrocytes, homéostasie, coût énergétique. Pas de Hodgkin-Huxley complet ni de simulation moléculaire.

## Conséquences
- (+) Les phénomènes voulus (autorégulation par épuisement, détection de coïncidence, apprentissage par récompense) émergent des mécanismes.
- (−) Coût de calcul élevé : l'échelle est limitée à 100–300 animaux de 200 à 2 000 neurones.
- (−) Risque de cerveaux non viables (silence, épilepsie) : d'où l'homéostasie, le labo neuro isolé et l'interface de cerveau remplaçable.

Voir [[Modèle - Neurophysiologie]].
