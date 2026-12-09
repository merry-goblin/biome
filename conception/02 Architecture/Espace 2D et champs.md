---
tags: [architecture, espace]
statut: validé
---
# Espace 2D et champs

## Taille et topologie
- Taille du monde et taille des cellules des champs : **paramètres de scénario**, avec des profils `mini`, `standard`, `grand` à densités constantes. Voir [[ADR-0011 Taille du monde paramétrable et profils]].
- **Tore par défaut** (pas d'effets de bord, essentiel pour les petits mondes), **murs en option**. Voir [[ADR-0012 Topologie du monde]].
- Contrainte : côté du monde ≥ 2 × portée maximale de perception.

## Organismes : espace continu
- Positions réelles, en mètres. Les organismes sont représentés par des disques : rayon de canopée et rayon racinaire pour les plantes, rayon corporel pour les animaux.
- Les requêtes de voisinage passent par [[spatial]] (hachage spatial uniforme).

## Grandeurs diffuses : champs maillés
« Continu » s'applique aux organismes. Les grandeurs qui diffusent sont calculées sur un **maillage grossier** (cellule de 0,5 à 2 m, à calibrer) et échantillonnées par interpolation bilinéaire en position continue. Les organismes ne sont jamais contraints par ce maillage.

| Champ | Usage |
|---|---|
| Eau du sol | plantes (absorption), pluie, évaporation |
| Nutriments du sol | plantes |
| Matière morte | décomposition vers nutriments ; odeur de charogne |
| Odeurs (une par catégorie) | odorat des animaux ; diffusion et décroissance |
| Lumière au sol | germination, plantules |

## Lumière et ombre
- Chaque plante a une hauteur et une canopée (disque avec un indice foliaire).
- La lumière reçue vaut la lumière incidente multipliée par la transmission (Beer-Lambert) de chaque canopée **plus haute** qui la recouvre, pondérée par la surface de recouvrement.
- Le calcul se fait sur l'horloge des plantes, ce qui le rend peu coûteux.

## Vision
Lancer de rayons dans un cône, à travers l'index spatial (en tore, les rayons franchissent les bords de raccord). Chaque rayon renvoie une proximité et trois canaux de couleur. Voir [[Modèle - Faune]].

## À décider plus tard
Relief, cours d'eau, gradients de milieu (hors périmètre pour l'instant).
