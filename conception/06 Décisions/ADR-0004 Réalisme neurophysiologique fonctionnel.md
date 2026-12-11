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
- (−) Coût de calcul élevé : ce réalisme ne peut pas équiper toutes les populations. Il est déployé par une échelle de cerveaux (B1 à B4), les populations qui évoluent ayant des cerveaux plus simples ([[ADR-0027 Échelle de cerveaux et amorçage]]).
- La règle de plasticité calcique reste une règle écrite, mais au niveau du calcium et non à celui des poids : c'est ce qui permet aux effets de type STDP d'émerger des protocoles de stimulation.
- (−) Risque de cerveaux non viables (silence, épilepsie) : d'où l'homéostasie, le labo neuro isolé et l'interface de cerveau remplaçable.

Voir [[Modèle - Neurophysiologie]].
