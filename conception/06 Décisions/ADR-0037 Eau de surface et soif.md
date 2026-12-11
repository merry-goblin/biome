---
tags: [adr]
statut: acceptée
date: 2026-12-12
---
# ADR-0037 Eau de surface et soif

Principe retenu par Alexandre le 2026-12-12, sur proposition de Claude. Les détails seront précisés à la spécification des paliers 2 et 6.

## Contexte
Jusqu'ici, un animal n'a qu'un besoin vital : l'énergie. Avec l'eau, son cerveau doit arbitrer entre deux besoins, retenir où se trouvent les points d'eau, et les prédateurs peuvent apprendre à fréquenter leurs abords. Il faut pour cela de l'eau en surface.

## Décision
- **Eau de surface** : nouveau champ ([[fields]]), la hauteur d'eau libre par case. Elle se remplit par la pluie et le ruissellement vers les **dépressions** (carte de scénario en phase 2D ; le relief les produira au palier 10) et se vide par évaporation et infiltration (selon la texture : [[ADR-0033 Texture et profondeur du sol]]). Les **mares temporaires** s'assèchent à la saison sèche.
- Les mares arrivent dès le **palier 2**, comme élément du paysage, avant que les animaux en aient besoin.
- **Plantes** : l'eau libre engorge le sol ; seules les plantes tolérantes à l'engorgement poussent sur les berges.
- **Soif (palier 6)** :
  - chaque animal a une **réserve d'eau** ; il en perd selon son activité, sa taille et la température, et en gagne en buvant et par l'eau contenue dans ses aliments ;
  - boire, c'est **mordre** de l'eau libre : pas d'action nouvelle ([[ADR-0018 Sens et actions initiaux]]) ;
  - l'intéroception reçoit le niveau de la réserve d'eau ; le goût signale l'eau à la bouche ;
  - la déshydratation tue.
- **Déplacement** : l'eau libre ralentit les animaux selon sa hauteur.
- **Bilan** : l'eau bue et perdue par les animaux entre dans la comptabilité de l'eau ([[Flux énergie et matière]]).

| Palier | Ajout |
|---|---|
| P2 | champ d'eau de surface, dépressions, mares temporaires |
| P3 | plantes de berge (tolérance à l'engorgement) |
| P6 | soif, boire, réserve d'eau des animaux |

## Phénomènes attendus
- P2 : une mare se remplit après les pluies et s'assèche à la saison sèche.
- P6 : les animaux vont boire, plus souvent quand il fait chaud.
- P7 : un animal apprend où sont les mares et y retourne directement.
- P8 : les prédateurs fréquentent davantage les abords de l'eau.

## Conséquences
- (+) Un second besoin vital, donc des arbitrages et de l'apprentissage spatial ; un paysage structuré par l'eau.
- (−) Un champ et un bilan de plus ; l'arbitrage entre faim et soif doit émerger du cerveau, sans être programmé.

## Références (à vérifier par l'agent chercheur)
- Keramati et Gutkin (2014) : apprentissage par renforcement homéostatique, qui relie la récompense au maintien de plusieurs besoins physiologiques.

## Liens
[[Modèle - Environnement]], [[Espace 2D et champs]], [[Modèle - Faune]], [[Feuille de route]].
