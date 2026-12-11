---
tags: [adr]
statut: acceptée
date: 2026-12-12
---
# ADR-0033 Texture et profondeur du sol

Principe retenu par Alexandre le 2026-12-12, sur proposition de Claude. Les détails seront précisés à la spécification du palier 2.

## Contexte
La texture du sol (parts de sable, de limon et d'argile) et sa profondeur décident :
- de l'eau que le sol garde : un sable retient deux à trois fois moins d'eau utile qu'un limon ;
- de la vitesse de drainage, et du risque d'engorgement (argile en saison humide) ;
- de la richesse : l'argile et l'humus retiennent les nutriments, le sable les laisse partir avec l'eau ;
- de la résistance du sol aux changements de pH ([[ADR-0031 Acidité du sol]]) ;
- de l'enracinement : sur un sol mince posé sur la roche, seules des plantes basses tiennent, et les grandes plantes y sont plus vite renversées par le vent.

## Décision
- Une **carte de sol** de scénario donne pour chaque case du maillage sa **texture** (parts de sable, limon, argile) et sa **profondeur** (de la roche affleurante au sol profond).
- Texture et profondeur fixent des **paramètres par case** des champs existants : réserve d'eau utile, vitesse de drainage, part du nutriment emportée par l'eau ([[ADR-0035 Azote en cycle ouvert]]), pouvoir tampon du pH. Rien de nouveau n'évolue : la carte est lue, pas simulée.
- **Profondeur et racines** : la profondeur plafonne la biomasse racinaire utile et l'ancrage des plantes hautes ([[ADR-0036 Feu et tempêtes]]).
- **Engorgement** : quand l'eau dépasse la capacité du sol, les racines manquent d'air. Chaque plante a un gène de **tolérance à l'engorgement**, qui a un coût.
- **Humus (palier 4)** : la matière morte décomposée enrichit le sol en matière organique, ce qui augmente sa réserve d'eau et sa rétention des nutriments. Le sol se construit au fil de la succession.

| Palier | Ajout |
|---|---|
| P2 | carte de texture et de profondeur ; réserve d'eau, drainage, lessivage, pouvoir tampon par case |
| P3 | plafond racinaire selon la profondeur ; tolérance à l'engorgement |
| P4 | humus ; ancrage des plantes hautes face aux tempêtes |

## Ce que le modèle ne prétend pas
Pas de couches de sol, pas d'écoulement vertical détaillé, pas de structure du sol (agrégats, tassement). Une case a une seule réserve d'eau.

## Phénomènes attendus
- P2 : après une pluie, le sable sèche plus vite que l'argile.
- P3 : des plantes résistantes à la sécheresse sur le sable, des plantes tolérantes à l'engorgement dans les zones humides, pas d'arbustes sur la roche affleurante.
- P4 : sous une végétation ancienne, la réserve d'eau du sol augmente.

## Conséquences
- (+) Une hétérogénéité de paysage réaliste et peu coûteuse ; un axe de niche de plus (sécheresse et engorgement).
- (−) Une carte de plus par scénario ; quelques paramètres de conversion à calibrer.

## Références (à vérifier par l'agent chercheur)
- Saxton et Rawls (2006) : rétention d'eau estimée à partir de la texture et de la matière organique (fonctions de pédotransfert).

## Liens
[[Modèle - Environnement]], [[Espace 2D et champs]], [[Modèle - Flore]], [[Feuille de route]].
