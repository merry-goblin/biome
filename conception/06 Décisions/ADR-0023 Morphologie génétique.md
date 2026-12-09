---
tags: [adr]
statut: proposée
date: 2026-12-09
---
# ADR-0023 Morphologie génétique

## Contexte
Le corps commence comme une forme simple, mais doit devenir un **vrai modèle dont la forme évolue par mutation**.

## Décision proposée
La morphologie est produite par une nouvelle brique `bodydev` (couche 1), symétrique de [[neurodev]] : à partir du génome, elle construit un **plan de corps** (données pures). [[ADR-0022 Moteur physique Jolt|biomech]] en fait ensuite des corps physiques. Le plan de corps déclare ses capteurs et ses actionneurs, auxquels [[neurodev]] câble le cerveau.

### Phase 1 (palier 5) : corps simple paramétrique
Un seul segment (capsule), dont les gènes fixent :
- longueur, rayon, densité (donc masse et inertie) ;
- taille et position de la bouche ;
- nombre, position et orientation des yeux, écartement des narines ;
- **couleur du corps**, visible par les autres : camouflage et signaux deviennent possibles.

### Phase 2 (palier 10) : corps articulé, encodage génératif
Inspiré des créatures virtuelles de Karl Sims (1994) :
- Le génome contient un **graphe orienté de types de segments**. Chaque nœud porte une forme, des dimensions, un type d'articulation avec ses limites, des muscles et des capteurs. Chaque arête porte une position d'attache, une orientation, une échelle, une **symétrie** et une limite de **récursion**.
- Le développement **déroule** ce graphe en arbre de segments. Un seul nœud récursif donne une queue segmentée ; une arête symétrique donne une paire de pattes.
- Chaque segment apporte son **module nerveux local** (motoneurones de ses muscles, propriocepteurs) : le système nerveux grandit avec le corps.
- Mutations : paramètres d'un nœud ou d'une arête, ajout ou suppression de nœud ou d'arête, **duplication** (qui permet la segmentation).
- Contrôles de viabilité à la naissance : pas d'auto-intersection, masse et nombre de segments bornés. Construire un corps coûte de l'énergie, proportionnellement à sa masse.

## Ordre des paliers proposé
**La 3D d'abord (palier 9), puis les corps articulés (palier 10).** Apprendre à marcher a besoin de la gravité et du sol : faire les corps articulés en 2D obligerait à les refaire en 3D.

## Conséquences
- (+) La forme du corps devient un objet d'évolution au même titre que le cerveau.
- (+) Le passage de la phase 1 à la phase 2 ne change pas l'interface : un corps simple est un plan de corps à un seul segment.
- (−) L'espace génétique grandit beaucoup au palier 10 : il faudra des populations fondatrices viables et une phase d'évolution de la locomotion éventuellement guidée par des scénarios dédiés.
