---
tags: [modèle]
brique: "[[flora]]"
statut: validé dans ses grandes lignes ; détaillé à chaque palier
---
# Modèle - Flore

## Formes de vie
Un seul modèle ; les formes de vie sont des régions de l'espace génétique (hauteur maximale, longévité, lignification, allocation, mode de reproduction). Voir [[ADR-0013 Formes de vie végétales et reproduction végétative]].

| Forme | Palier | Stratégie |
|---|---|---|
| Herbacée annuelle | P3 | cycle court, beaucoup de semences |
| Herbacée vivace clonale | P3 | persistante, rejets (stolons) |
| Arbuste | P3 | haut, lent, fait de l'ombre |
| Arbre | P4 | très haut, très long, domine la lumière |

## Représentation d'une plante
- Position (continue), hauteur, rayon de canopée, indice foliaire, rayon racinaire.
- Compartiments [[metabolism]] : feuilles, tige (structure, hauteur), racines, réserves, organes reproducteurs.
- Âge, stade (semence, plantule, adulte, sénescent), état de stress.

## Processus (horloge plantes)
1. **Lumière reçue** : incident × transmission des canopées plus hautes qui la recouvrent (Beer-Lambert). Voir [[Espace 2D et champs]].
2. **Photosynthèse** : réponse saturante à la lumière (hyperbole non rectangulaire ou Michaelis-Menten), limitée par l'eau et la température.
3. **Respiration de maintenance** ∝ biomasse vivante, modulée par la température (Q10).
4. **Absorption** d'eau et de nutriment N dans les champs, dans le rayon racinaire, **en concurrence** avec les racines voisines (partage proportionnel à la biomasse racinaire).
5. **Allocation** du gain net entre feuilles, tige, racines, réserves et reproduction, selon les **normes de réaction** génétiques.
6. **Reproduction sexuée** : semences avec un noyau de dispersion, banque de semences dans le sol, germination conditionnelle (eau, température, lumière au sol).
7. **Reproduction végétative** : rejets (stolons, drageons) à courte distance, génétiquement identiques sauf mutation somatique rare. Pas de partage de ressources entre rejets au départ.
8. **Dommages** : herbivorie (perte de biomasse), sécheresse.
9. **Sénescence et mort** : la biomasse part dans la matière morte.

## Plasticité phénotypique : les normes de réaction
Le génome code des **fonctions environnement → allocation**, pas une forme fixe. Exemples :
- lumière faible → plus d'investissement dans la tige (**étiolement**) ;
- sol sec → plus de racines ;
- herbivorie subie → plus de défenses (défense induite).

La plasticité est ainsi elle-même héritable et soumise à l'évolution. Voir [[ADR-0005 Plantes évolutives activables]].

## Défenses
- Toxicité : réduit l'efficacité de digestion ou cause des dommages à l'herbivore. Coût énergétique.
- Épines : coût de consommation accru pour l'herbivore. Coût structurel.
- Elles créent une **coévolution** avec les herbivores.

## Cadre métabolique et échelle de temps
- Budgets énergétiques selon la théorie DEB, et relations allométriques hauteur, diamètre et coût de la tige ([[ADR-0030 Métabolisme DEB et allométrie]]).
- La croissance, la reproduction et le vieillissement sont référencés à l'**année** : les taux journaliers de la littérature sont multipliés par le facteur annuel, pour qu'une année simulée produise la croissance d'une année réelle ([[ADR-0029 Échelle du temps et des processus]]).

## Paramètres génétiques (quelques dizaines)
Seuils et pentes des normes de réaction, hauteur maximale, lignification, densité foliaire, taille et nombre de semences, distance de dispersion, conditions de germination, **mode de reproduction** (part semences / rejets, distance des rejets), investissement en défenses, **couleur** (à partir de P4), longévité. Les durées sont exprimées en jours et années du calendrier ([[ADR-0019 Calendrier compressé]]).

## Tests de fidélité envisagés
- Croissance sigmoïde (logistique) en pleine lumière, sans concurrence.
- Étiolement : à l'ombre, hauteur plus grande et biomasse plus faible.
- Sol sec : rapport racines/parties aériennes plus élevé.
- Deux plantes : la plus haute réduit la croissance de la plus basse dans la proportion prévue.
- Conservation de l'énergie et de N.

## Références (à compléter par l'agent chercheur)
- Modèles forestiers à trouées : JABOWA (Botkin et collègues, 1972), SORTIE (Pacala et collègues, 1996).
- Budgets énergétiques dynamiques (Kooijman, 2010).
- Normes de réaction et plasticité végétale : à documenter.

## Points ouverts
- Partage de ressources entre rejets d'un même individu (intégration clonale) : option ultérieure.
