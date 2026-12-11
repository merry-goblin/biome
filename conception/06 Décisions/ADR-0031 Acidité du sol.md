---
tags: [adr]
statut: acceptée
date: 2026-12-11
---
# ADR-0031 Acidité du sol

Issue d'une remarque d'Alexandre à la porte de la révision (2026-12-11).

## Contexte
Avec la lumière, l'eau et les nutriments, l'acidité du sol (pH) est l'un des principaux facteurs qui décident quelles plantes poussent où :
- en sol acide (pH inférieur à 5 environ), l'aluminium devient soluble et toxique pour les racines ;
- en sol calcaire, le fer et le phosphore deviennent peu disponibles (chlorose) ;
- les espèces se spécialisent : **calcifuges** (bruyère, châtaignier, myrtille) ou **calcicoles** (buis) ;
- les décomposeurs travaillent mal en sol acide : la litière s'accumule et rend moins de nutriments ;
- les plantes modifient elles-mêmes le pH : une litière acide (aiguilles de conifères, bruyères) acidifie le sol en quelques décennies, ce qui favorise les espèces qui la tolèrent (**construction de niche**).

Pour la simulation, c'est un **second axe de niche**, indépendant de la lumière et de l'eau : plus d'espèces peuvent coexister, des paysages contrastés apparaissent, et la succession gagne une rétroaction réaliste.

Options envisagées :
- A. Pas de pH.
- B. pH statique, carte fixée par le scénario.
- C. pH dynamique, avec rétroaction des plantes.
- D. Chimie détaillée (ions H⁺, Al³⁺, Ca²⁺, disponibilité de chaque élément).

## Décision
Option C, introduite par étapes. La chimie détaillée (D) est exclue.
- **Champ « pH du sol »** sur le maillage des champs ([[fields]]), borné à [3,5 ; 8,5]. Chaque cellule tend vers le pH de sa **roche mère** (carte de scénario : uniforme, gradient ou taches), à une vitesse fixée par son **pouvoir tampon** (fort sur calcaire, faible sur granite ou sable).
- **Effets du pH** :
  - la vitesse de décomposition de la matière morte dépend du pH : maximale vers 6 à 7, faible en sol très acide ;
  - chaque plante a une **courbe de tolérance** génétique (optimum et largeur) qui multiplie son absorption racinaire. Plus la tolérance est large, plus son maximum est bas : le généraliste paie sa polyvalence. Sans ce coût, l'évolution mènerait à une tolérance sans limite.
- **Rétroaction des plantes** : chaque plante a un gène d'**acidité de la litière** ; sa litière, en se décomposant, abaisse le pH de la cellule. En option de scénario, le lessivage par la pluie acidifie lentement les sols peu tamponnés.
- Le pH est un **état du sol**, pas une monnaie : il n'entre pas dans les invariants de conservation ([[Flux énergie et matière]]).
- Il est mis à jour sur l'horloge des plantes, en temps écologique ([[ADR-0029 Échelle du temps et des processus]]).

| Palier | Ajout |
|---|---|
| P2 | champ pH, carte de roche mère, pouvoir tampon ; décomposition dépendante du pH |
| P3 | courbe de tolérance des espèces fondatrices |
| P4 | acidité de la litière (rétroaction) ; évolution de la tolérance |

## Ce que le modèle ne prétend pas
Il ne simule ni les ions ni la disponibilité séparée de chaque élément : la courbe de tolérance résume leurs effets. Le nutriment reste unique (« N »).

## Phénomènes attendus
- P2 : la litière s'accumule sur sol acide.
- P3 : sur un gradient de pH, les espèces fondatrices se répartissent en bandes, calcicoles d'un côté, calcifuges de l'autre.
- P4 : sous des plantes à litière acide, le sol s'acidifie et le sous-bois change ; des populations voisines sur des sols contrastés divergent (écotypes).

## Conséquences
- (+) Un axe de niche de plus, des paysages contrastés, une rétroaction plantes-sol pour la succession.
- (+) Coût faible : un champ, trois gènes, deux courbes.
- (−) Quelques paramètres de plus à calibrer (calibrage de la flore, exploration E4).
- (−) L'acidification par la litière prend des décennies : scénarios longs, pré-croissance nécessaire.

## Références (à vérifier par l'agent chercheur)
- Truog (1946) : disponibilité des nutriments selon le pH du sol.
- Ellenberg et collègues (1991) : valeurs indicatrices « R » (réaction du sol) des plantes d'Europe centrale, pour calibrer les optimums.
- Kochian, Hoekenga et Piñeros (2004) : toxicité de l'aluminium en sol acide.
- Expérience de Park Grass (Rothamsted) : divergence de populations d'*Anthoxanthum odoratum* entre parcelles chaulées et non chaulées (Snaydon, 1970 ; Silvertown et collègues, 2005).

> [!note] Complément du 2026-12-12
> Le pouvoir tampon dépend aussi de la texture et de l'humus ([[ADR-0033 Texture et profondeur du sol]]) ; les cendres du feu relèvent le pH ([[ADR-0036 Feu et tempêtes]]).

## Liens
[[Modèle - Environnement]], [[Modèle - Flore]], [[Espace 2D et champs]], [[Feuille de route]], [[ADR-0032 Espèces fondatrices et pollinisation]].
