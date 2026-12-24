---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0012 Topologie du monde : tore par défaut

> [!note] Modifiée par ADR-0046
> [[ADR-0046 Taille minimale du monde en tore]] (porte de T0.8, 2026-12-24) : en tore, le plus petit côté dépasse strictement 2 × (plus grande portée des regards et des cônes + plus grand rayon), annoncés à la création de l'index. La contrainte sur l'odorat ne change pas.

## Contexte
Faut-il un monde fermé par des murs, ou un tore (ce qui sort à droite revient à gauche) ?

## Options
| | Murs | Tore |
|---|---|---|
| Effets de bord | **Oui** : une plante en bordure a moins de voisines, donc plus de lumière ; une proie se fait coincer dans un angle ; les odeurs s'accumulent contre les murs | **Aucun** : chaque point du monde est équivalent |
| Petit monde | La part de la bordure **augmente** quand le monde rétrécit (rapport périmètre/surface) : en profil `mini`, une grande partie des organismes vit près d'un bord | Sans effet |
| Réalisme | Une île, une vallée close | Aucun lieu réel n'est un tore, mais le tore imite une parcelle au milieu d'un milieu plus vaste |
| Complexité | Collisions avec les murs | Distances et rayons « enroulés », affichage qui boucle |

## Décision
**Tore par défaut**, **murs en option**. La topologie est un paramètre de scénario, prise en charge dès la conception par [[spatial]] et [[fields]] (bords périodiques ou réfléchissants).

## Pourquoi
- Avec des tailles de monde variables, et notamment petites, les effets de bord fausseraient les expériences et les tests de scénario.
- Les murs restent utiles plus tard pour des scénarios particuliers (île, refuge, barrière géographique favorisant la séparation d'espèces).

## Conséquences
- Contrainte : côté du monde ≥ 2 × la portée maximale de vision et d'odorat. Sinon, un animal pourrait se voir lui-même.
- Tests N2 : sur un tore, une translation de tout le monde ne change aucun résultat.
- Le visualiseur affiche le monde « déroulé », avec un repère sur les bords de raccord.
