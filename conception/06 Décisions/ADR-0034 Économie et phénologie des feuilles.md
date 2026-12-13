---
tags: [adr]
statut: acceptée
date: 2026-12-12
---
# ADR-0034 Économie et phénologie des feuilles

Principe retenu par Alexandre le 2026-12-12, sur proposition de Claude. Les détails seront précisés à la spécification du palier 3.

## Contexte
Partout dans le monde, les plantes se placent sur un même compromis : des feuilles fines, bon marché et vite rentables mais de courte durée, ou des feuilles épaisses, coûteuses et durables (le **spectre économique des feuilles**). Ce seul compromis explique en grande partie la vitesse de croissance, la résistance au froid et à la sécheresse, l'attrait pour les herbivores et la vitesse de décomposition de la litière. S'y ajoute la phénologie : perdre ses feuilles à la mauvaise saison (caduque) ou les garder (persistante).

## Décision
- Un gène de **masse foliaire par surface** (feuilles fines ↔ épaisses) fixe ensemble, par des relations tirées de la littérature : coût de construction, durée de vie des feuilles, photosynthèse par unité de masse, résistance au gel et à la sécheresse, dureté pour les herbivores, vitesse de décomposition de la litière.
- **Phénologie** : une norme de réaction déclenche la chute des feuilles et le débourrement selon la température, la durée du jour ou la sécheresse. Une plante caduque passe la mauvaise saison sur ses réserves ([[ADR-0030 Métabolisme DEB et allométrie]]) ; une persistante garde ses feuilles mais subit le gel et la sécheresse selon sa résistance.
- Une plante sans feuilles n'intercepte presque plus de lumière : le sol sous les caduques s'éclaire à la mauvaise saison.
- L'**acidité de la litière** reste un gène distinct ([[ADR-0031 Acidité du sol]]) : en réalité, elle tient surtout aux composés phénoliques, pas seulement à l'épaisseur des feuilles.
- À partir du palier 4, la couleur génétique des feuilles peut changer avant leur chute : l'automne devient visible.

| Palier | Ajout |
|---|---|
| P3 | masse foliaire par surface et phénologie ; espèces fondatrices caduques et persistantes |
| P4 | évolution de ces traits ; couleurs d'automne |

## Phénomènes attendus
- P3 : sous les arbustes caducs, la lumière revient au sol en hiver et des herbacées de printemps en profitent avant le débourrement.
- P3 : à la sécheresse, les feuilles épaisses résistent mieux ; en sol riche et lumineux, les feuilles fines poussent plus vite.
- P6 et suivants : les herbivores mangent davantage les feuilles tendres.

## Conséquences
- (+) Un seul trait relie de façon cohérente croissance, résistance, herbivorie et sol ; les saisons deviennent visibles.
- (−) Les relations entre traits sont à calibrer ; un processus de dommages par le gel s'ajoute.

## Références (à vérifier par l'agent chercheur)
- Wright et collègues (2004) : le spectre économique mondial des feuilles.
- Cornwell et collègues (2008) : les traits des espèces contrôlent la vitesse de décomposition des litières.

## Liens
[[Modèle - Flore]], [[Feuille de route]].
