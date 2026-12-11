---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0013 Formes de vie végétales et reproduction végétative

## Contexte
Alexandre veut plusieurs formes de vie dès le palier 3, et la reproduction végétative.

## Décision
- **Un seul modèle de plante**. Les formes de vie (herbacée annuelle, herbacée vivace clonale, arbuste, arbre) sont des **régions de l'espace génétique** : hauteur maximale, longévité, lignification (part de la tige qui ne respire presque pas), allocation, mode de reproduction. Aucune n'est une classe de code à part.
- **Palier 3** : trois formes fondatrices, sans évolution :
  - herbacée annuelle (cycle court, beaucoup de semences) ;
  - herbacée vivace clonale (stolons) ;
  - arbuste (haut, lent, fait de l'ombre).
- **Palier 4** : ajout de l'arbre, et activation de l'évolution (les formes peuvent alors dériver l'une vers l'autre).
- **Reproduction végétative** : un individu produit des **rejets** (stolons, drageons) à courte distance, génétiquement identiques sauf mutation somatique rare. Pas de partage de ressources entre rejets au départ (option ultérieure).

## Pourquoi trois formes dès le palier 3
- La compétition pour la lumière, qui est au cœur du projet (l'arbuste qui fait de l'ombre à l'herbacée), n'existe qu'avec des hauteurs différentes.
- Trois stratégies contrastées (rapide et nombreuse, clonale et persistante, haute et lente) donnent des **critères d'acceptation riches** : coexistence, succession, réponse à l'ombre.
- L'arbre est reporté au palier 4 parce qu'il vit des dizaines d'années simulées : les scénarios deviennent longs. Une phase de croissance sans animaux, très rapide, sera nécessaire (voir [[ADR-0019 Calendrier compressé]]).

## Conséquences
- Le génome végétal comprend un gène « mode de reproduction » (semences, rejets, ou les deux, avec des proportions).
- Les tests de fidélité sont écrits pour chaque forme fondatrice.

> [!note] Complément du 2026-12-11
> Chaque forme compte deux ou trois espèces fondatrices, et la reproduction sexuée des plantes passe par la pollinisation à partir du palier 4 ([[ADR-0032 Espèces fondatrices et pollinisation]]).
