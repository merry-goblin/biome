---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0016 Neuromodulateurs génériques et progressifs

## Contexte
« Liste finale des neuromodulateurs » : quelles substances diffuses simule-t-on, et avec quels rôles ? Chacune demande une source, un déclencheur, une zone de diffusion, une vitesse d'élimination, des récepteurs et des effets.

## Décision
**Un mécanisme générique dans [[neuro]]** : un neuromodulateur est une **donnée**, pas du code. Il est décrit par :
- ses populations sources ;
- sa zone de diffusion (une ou plusieurs régions) ;
- sa constante de recapture ;
- les **types de récepteurs** qu'il active sur les compartiments cibles (effectif par compartiment, comme les canaux) ;
- les effets de chaque récepteur : gain sur certaines conductances, sur l'excitabilité, sur la consolidation des traces d'éligibilité.

**Introduction progressive**, chacune justifiée par un critère du palier :
| Palier | Neuromodulateur | Rôle | Récepteurs |
|---|---|---|---|
| P5 (B1, B2) | **Dopamine** | signal de valeur : consolide les traces d'éligibilité, donc l'apprentissage par récompense | type D1 (facilite) et type D2 (freine) |
| P9 (B4) | **Noradrénaline** | surprise, vigilance : augmente le gain, favorise l'exploration | α et β simplifiés |
| P9 (B4) | **Acétylcholine** | attention : favorise les entrées sensorielles et la plasticité des zones sensorielles | muscarinique simplifié |
| P9 (B4) | **Sérotonine** | états aversifs (douleur, danger), patience, inhibition comportementale | deux types simplifiés |

> [!note] Révision du 2026-12-11
> Paliers alignés sur l'échelle de cerveaux ([[ADR-0027 Échelle de cerveaux et amorçage]]). La récompense est d'abord **câblée en dur**, et ne devient génétique qu'une fois l'apprentissage démontré.

## Point important : la récompense n'est pas codée en dur (à terme)
Ce qui déclenche la dopamine dépend des connexions entre l'intéroception (satiété, douleur, réserves) et les populations dopaminergiques. Ces connexions sont **génétiques** : l'évolution décide de ce qui est « récompensant ». Les fondateurs reçoivent un câblage plausible (satiété → dopamine) pour démarrer.

## Conséquences
- (+) Ajouter un neuromodulateur ne demande qu'un fichier de paramètres et des tests de fidélité.
- (−) Chaque neuromodulateur ajoute des paramètres génétiques : on n'en ajoute un que si un palier en a besoin.
