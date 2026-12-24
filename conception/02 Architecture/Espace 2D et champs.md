---
tags: [architecture, espace]
statut: validé
---
# Espace 2D et champs

## Taille et topologie
- Taille du monde et taille des cellules des champs : **paramètres de scénario**, avec des profils `mini`, `standard`, `grand` à densités constantes. Voir [[ADR-0011 Taille du monde paramétrable et profils]].
- **Tore par défaut** (pas d'effets de bord, essentiel pour les petits mondes), **murs en option**. Voir [[ADR-0012 Topologie du monde]].
- Contrainte, en tore : plus petit côté > 2 × (plus grande portée des regards et des cônes + plus grand rayon), vérifiée à la création de l'index ([[ADR-0046 Taille minimale du monde en tore]]). Pour l'odorat, qui passe par les champs : côté ≥ 2 × sa portée ([[ADR-0012 Topologie du monde]]).

## Préparer la 3D
Voir [[ADR-0021 Trajectoire vers la 3D]].
- Axes : **Z vers le haut**, sol = plan XY. Positions en `Vec3`, z = altitude du sol (0 tant qu'il est plat).
- L'index spatial reste horizontal ; les champs restent des grilles sur la surface du sol ; l'altitude deviendra un champ.
- L'ombrage se calcule selon une direction de soleil, verticale en phase 2D.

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
| pH du sol | tolérance des plantes, vitesse de décomposition ; revient vers la roche mère, abaissé par la litière acide ([[ADR-0031 Acidité du sol]]) |
| Odeurs (une par catégorie) | odorat des animaux ; diffusion, transport par le vent ([[ADR-0039 Vent]]) et décroissance |
| Lumière au sol | germination, plantules |
| Eau de surface | mares temporaires, plantes de berge, soif des animaux ([[ADR-0037 Eau de surface et soif]]) |

Les propriétés du sol (texture, profondeur, roche mère) sont des **cartes par case**, lues et non simulées ([[ADR-0033 Texture et profondeur du sol]]).

## Lumière et ombre
- Chaque plante a une hauteur et une canopée (disque avec un indice foliaire).
- La lumière reçue vaut la lumière incidente multipliée par la transmission (Beer-Lambert) de chaque canopée **plus haute** qui la recouvre, pondérée par la surface de recouvrement.
- Le calcul se fait sur l'horloge des plantes, ce qui le rend peu coûteux.

## Vision
Lancer de rayons dans un cône, à travers l'index spatial (en tore, les rayons franchissent les bords de raccord). Chaque rayon renvoie une proximité et trois canaux de couleur. Voir [[Modèle - Faune]].

## À décider plus tard
Cours d'eau. Les mares arrivent au palier 2 ([[ADR-0037 Eau de surface et soif]]) ; le relief au palier 10.
