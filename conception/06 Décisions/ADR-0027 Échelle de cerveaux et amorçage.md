---
tags: [adr]
statut: acceptée
date: 2026-12-11
---
# ADR-0027 Échelle de cerveaux et amorçage

Précise le déploiement de [[ADR-0004 Réalisme neurophysiologique fonctionnel]], [[ADR-0014 Neurone à compartiments réduits et canaux comptés]] et [[ADR-0016 Neuromodulateurs génériques et progressifs]]. Issue de l'[[Audit 2026-12-10]] (constats A2, A3, A19, A27, A31) et des décisions d'Alexandre (Q1, Q5, Q10 : option B).

## Contexte
Le réalisme neuronal complet limite les populations à quelques dizaines ou centaines d'animaux, trop peu pour que l'évolution agisse. Et sans plan d'amorçage, les premiers animaux risquent de ne pas savoir se nourrir : on ne pourrait alors ni apprendre, ni évoluer, ni savoir pourquoi.

## Décision
**Une échelle de cerveaux**, tous derrière la même interface (sens en entrée, activations motrices en sortie) :
| Niveau | Contenu | Usage principal |
|---|---|---|
| **B0** | réflexes câblés (approche ou évitement selon la couleur et l'odeur) | écosystème jouet ; **référence permanente** des ablations |
| **B1** | neurones ponctuels simples, plasticité pilotée par la récompense (règle à trois facteurs) | populations qui évoluent |
| **B2** | AdEx, **vésicules qui s'épuisent** (Tsodyks-Markram), récepteurs AMPA/NMDA, plasticité par le calcium, dopamine | apprentissage au cours de la vie ; individus focaux |
| **B3** | compartiments dendritiques, **canaux comptés** | après mesure des coûts |
| **B4** | astrocytes, noradrénaline, acétylcholine, sérotonine | en dernier ; les astrocytes sont une hypothèse scientifique débattue |

**Règle de progression** : un niveau n'entre dans le biome que s'il fait mieux que le précédent sur une **batterie comportementale** fixe, dans le labo neuro (conditionnement classique, bandit à deux bras, inversion de contingence…).

**Amorçage**
- Les fondateurs sont **conçus à la main** : un génome qui reproduit B0 sous forme neuronale.
- La récompense (satiété, douleur → dopamine) est **câblée en dur** tant que l'apprentissage n'est pas démontré ; elle ne devient génétique qu'ensuite.
- Un **goût** est perçu au moment de la morsure : un signal immédiat, à l'échelle de la fenêtre d'éligibilité, plutôt que le seul remplissage de l'estomac.
- Une **sélection explicite** (fitness définie) est autorisée seulement pour pré-évoluer des fondateurs dans une arène simplifiée, et dans les labos. Elle est documentée comme exception ; dans le biome, seule la sélection naturelle agit.

**Profils et plafonds** : le profil de simulation fixe le niveau de cerveau des populations et des **plafonds durs** (neurones, synapses par neurone, compartiments par animal). Le génome fait varier la taille du cerveau **à l'intérieur** de ces plafonds, avec un coût énergétique croissant.

**Tests de fidélité** : les traces de référence des mécanismes neuronaux sont générées avec un simulateur établi (Brian2 ou NEST) et versionnées.

## Conséquences
- (+) Le mécanisme emblématique demandé par Alexandre (l'épuisement des neurotransmetteurs) arrive dès B2.
- (+) On sait toujours quel maillon a cédé : chaque niveau est comparé au précédent et à B0.
- (+) L'objectif final est intact : chaque niveau garde les interfaces et les données du suivant.
- (−) Le réalisme complet (B3, B4) arrive plus tard dans la feuille de route.
