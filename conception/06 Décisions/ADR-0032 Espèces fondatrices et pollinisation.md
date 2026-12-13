---
tags: [adr]
statut: acceptée
date: 2026-12-11
---
# ADR-0032 Espèces fondatrices et pollinisation

Issue d'une question d'Alexandre à la porte de la révision (2026-12-11) : trois formes de vie, est-ce trois espèces seulement ? Même question pour la faune.

## Contexte
- Une **forme de vie** est une stratégie : une région de l'espace génétique (hauteur, longévité, mode de reproduction…). Voir [[ADR-0013 Formes de vie végétales et reproduction végétative]].
- Une **espèce** est un groupe d'individus qui peuvent se reproduire entre eux. Pour la faune, c'est déjà prévu : compatibilité par distance génétique, et l'espèce n'est pas une étiquette du code ([[ADR-0017 Reproduction animale propre à chaque espèce]]).
- **Lacune relevée** : pour la flore, rien ne dit d'où vient le père d'une semence. Sans pollinisation, une semence « sexuée » n'est qu'un clone muté : pas de recombinaison, pas d'isolement reproductif, donc pas d'espèces au sens biologique.
- Le nombre d'espèces qui peuvent coexister dépend des effectifs : une espèce a besoin d'une population viable, de quelques dizaines d'individus au moins.

## Décision
1. **Forme de vie et espèce sont distinctes.** Chaque forme peut compter plusieurs espèces, fondatrices ou apparues par évolution. Ni l'une ni l'autre n'est une étiquette du code.
2. **Fondateurs de la flore** : au palier 3, deux ou trois espèces fondatrices par forme de vie (six à neuf en tout), qui diffèrent sur les axes de niche : tolérance à l'ombre, à la sécheresse et au pH ([[ADR-0031 Acidité du sol]]). Au palier 4, au moins deux espèces d'arbres, dont une à litière acide.
3. **Fondateurs de la faune** : au palier 6, deux ou trois espèces d'herbivores (par exemple une petite et rapide, une grande et lente) ; au palier 8, une ou deux espèces de carnivores. Herbivore ou carnivore reste une conséquence des traits digestifs.
4. **Pollinisation de la flore (palier 4)** : le père d'une semence est une plante voisine **en fleur**, dans un **rayon de pollinisation** (vent), compatible (distance génétique sous le seuil), tirée avec une probabilité qui décroît avec la distance. La **période de floraison** et le **taux d'autofécondation** sont génétiques ; sans père disponible, la plante s'autoféconde ou ne produit pas de semence. La pollinisation par les animaux viendra plus tard, si un palier le justifie.
5. **Nouvelles espèces** : avec l'évolution (palier 4 pour la flore, palier 6 pour la faune), des espèces peuvent apparaître par isolement reproductif : distance génétique, floraisons décalées, sols différents.
6. **Détection** : les espèces sont reconnues après coup, en regroupant les génomes par distance génétique et par les croisements observés (généalogie de [[metrics]]). Le visualiseur colore les organismes par espèce détectée et trace le nombre d'espèces au fil du temps. Cette analyse n'influence jamais la simulation.

## Ordres de grandeur
- **Flore** (environ 10 000 plantes en profil `standard`) : quelques dizaines d'espèces peuvent coexister.
- **Faune** (50 à 150 animaux en `standard`, chiffres provisoires) : trois à six espèces ; davantage en `grand`. La faune restera moins diverse que la flore, à cause du coût des cerveaux. L'exploration E1 précisera ces chiffres.

## Phénomènes attendus
- P3 : des espèces fondatrices de même forme coexistent en se partageant les niches (ombre, sécheresse, pH).
- P4 : des populations voisines sur des sols contrastés divergent, jusqu'à décaler leur floraison (comme à Park Grass, voir [[ADR-0031 Acidité du sol]]) ; le nombre d'espèces détectées évolue.

## Conséquences
- (+) Une flore diverse, et la formation d'espèces observable chez les plantes comme chez les animaux.
- (+) La pollinisation coûte peu : une requête de voisinage par reproduction sexuée, sur l'horloge des plantes.
- (−) Trois gènes végétaux de plus (période de floraison, autofécondation, seuil de compatibilité).
- (−) Plus de génomes fondateurs à concevoir et à tester.

> [!note] Complément du 2026-12-12
> Le rayon de pollinisation s'étire dans le sens du vent ([[ADR-0039 Vent]]).

## Liens
[[Modèle - Flore]], [[Modèle - Faune]], [[Modèle - Génétique et évolution]], [[Feuille de route]].
