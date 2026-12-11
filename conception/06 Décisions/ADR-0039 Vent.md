---
tags: [adr]
statut: proposée
date: 2026-12-12
---
# ADR-0039 Vent

Demandé par Alexandre le 2026-12-12, pour le rendu visuel et le transport du pollen.

## Contexte
Le vent porte le pollen et les graines légères, transporte les odeurs (un animal sous le vent sent ce qui est en amont, et un prédateur a intérêt à approcher face au vent), attise et oriente le feu, accélère l'évaporation et renverse les arbres pendant les tempêtes. Il rend aussi un paysage vivant à regarder.

## Décision
- **Variable climatique** « vent » : un vecteur (vitesse et direction), composé comme les autres variables : base, cycles, bruit corrélé (rafales), événements (tempêtes). **Uniforme** sur le monde en phase 2D ; ralenti par le relief et les canopées à partir du palier 10.
- **Effets** :
  - **odeurs** : les champs d'odeur sont transportés par le vent (advection), en plus de leur diffusion ;
  - **évaporation et transpiration** : elles augmentent avec le vent ;
  - **graines** : les graines légères ou ailées (gène de **prise au vent**, en compromis avec les réserves de la graine) vont plus loin dans le sens du vent ;
  - **pollen** : le rayon de pollinisation s'étire dans le sens du vent ([[ADR-0032 Espèces fondatrices et pollinisation]]) ;
  - **feu et tempêtes** ([[ADR-0036 Feu et tempêtes]]).
- **Visualiseur** : herbes et feuillages qui ondulent, particules de pollen et de graines, fumée. C'est du rendu seulement : la simulation n'en dépend pas, et le hash d'état est inchangé.
- [[fields]] gagne un terme d'**advection** (schéma décentré amont, stable sous la condition CFL).

| Palier | Ajout |
|---|---|
| P2 | variable vent ; transport des odeurs ; évaporation ; rendu dans le visualiseur |
| P3 | graines portées par le vent |
| P4 | pollen porté par le vent ; feu et tempêtes |
| P10 | vent ralenti par le relief et les canopées |

## Ce que le modèle ne prétend pas
Pas de mécanique des fluides ni de turbulences locales : un vent uniforme, avec des rafales.

## Phénomènes attendus
- P2 : les odeurs s'étirent dans le sens du vent.
- P3 : la colonisation par les graines ailées suit le vent dominant.
- P4 : le feu avance plus vite sous le vent.
- P8 : les prédateurs qui approchent face au vent réussissent plus souvent.

## Conséquences
- (+) Un paysage vivant ; une pollinisation et une dispersion réalistes ; une stratégie olfactive à apprendre pour les animaux.
- (−) L'advection demande un schéma numérique stable ; le vent devient un paramètre de plusieurs processus, à calibrer.

## Références (à vérifier par l'agent chercheur)
- Nathan et collègues (2002) : mécanismes de la dispersion des graines à longue distance par le vent.
- Murlis, Elkinton et Cardé (1992) : les panaches d'odeur et leur usage par les insectes.

## Liens
[[Modèle - Environnement]], [[Espace 2D et champs]], [[Modèle - Flore]], [[Feuille de route]].
