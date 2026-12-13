---
tags: [adr]
statut: acceptée sous réserve de mesure
date: 2026-12-09
---
# ADR-0014 Neurone à compartiments réduits et canaux comptés

## Contexte
Alexandre veut connaître, pour les dendrites d'un neurone, **les canaux et récepteurs présents (type et nombre)**, afin de calculer les changements de polarisation, sans une variable par canal.

## Options
| Option | État par neurone | Pas de temps | Coût des neurones (relatif) | Ce qui devient possible |
|---|---|---|---|---|
| **A. Neurone ponctuel** (AdEx) | ~3 variables | 1 ms | 1 | adaptation, détection de coïncidence NMDA **globale** au neurone |
| **B. Compartiments réduits** (soma + 1 à 3 compartiments dendritiques), canaux comptés par type | ~6 à 10 variables par compartiment | 0,25 à 0,5 ms | ~5 à 10 | intégration **non linéaire par branche**, plateaux NMDA, pics calciques dendritiques, calcium local donc plasticité propre à chaque branche, potentiel d'action rétropropagé atténué |
| **C. Morphologie détaillée** (Hodgkin-Huxley, dizaines de compartiments) | des centaines de variables | 0,025 ms | > 500 | tout, mais hors budget |

Coût global estimé de B par rapport à A : **×3 à ×5**, et non ×5 à ×10, parce que le coût des synapses (dominant en A) reste inchangé grâce au traitement événementiel. À mesurer par l'exploration E1.

> [!warning] Révision du 2026-12-11
> **Confirmation** : l'exploration E1 mesure le coût réel ; la décision est confirmée si les budgets des profils sont tenus. **Déploiement** : ces neurones forment le niveau B3 de l'échelle de cerveaux, au palier 9 ([[ADR-0027 Échelle de cerveaux et amorçage]]). **Bruit de canal** : à appliquer sur la conductance, pas sur la fraction ouverte, et désactivé par défaut ([[Audit 2026-12-10]], A5).

## Décision : option B, avec populations de canaux
**Morphologie.** Un soma et 0 à 3 compartiments dendritiques (nombre fixé par le génome, par type de neurone), reliés par une conductance axiale. Avec 0 dendrite, on retrouve le neurone ponctuel : c'est le réglage du profil `mini`.

**Canaux : une population par type et par compartiment.** Pour chaque compartiment *c* et chaque type de canal *k* :
- un **effectif** `N[c][k]` (le nombre de canaux présents) ;
- une **variable d'ouverture** partagée `x[c][k]` (fraction ouverte, une ou deux variables selon le canal) ;
- la conductance vaut `N × γ_k × x`, où γ_k est la conductance unitaire du type ;
- le courant vaut `g × (E_k − V)`, avec E_k le potentiel d'inversion.

On a donc l'information « type et nombre » sans une variable par canal.

**Bruit de canal (option).** Avec peu de canaux, l'ouverture fluctue. Une approximation de Langevin ajoute un bruit d'amplitude ∝ √(x(1−x)/N). L'effectif a alors un effet propre : un compartiment à 20 canaux est bruyant, un compartiment à 2 000 canaux ne l'est pas.

**Récepteurs synaptiques.** Chaque synapse a ses propres effectifs de récepteurs (AMPA, NMDA). Ce sont les variables plastiques : la potentialisation à long terme correspond à l'insertion de récepteurs AMPA. Leurs conductances s'agrègent dans le compartiment cible, de façon **événementielle** : une libération ajoute `N_AMPA × …` à la conductance du compartiment, qui décroît ensuite exponentiellement. Le blocage Mg²⁺ des NMDA dépend du voltage du compartiment, donc s'applique à la somme.

**Potentiel d'action : phénoménologique au soma.** Les canaux Na⁺/K⁺ rapides imposent un pas de 0,02 à 0,05 ms, soit 10 à 50 fois plus de calcul. Le déclenchement reste donc décrit par AdEx. Les effectifs Na⁺/K⁺ du soma servent à calculer le seuil, la raideur de déclenchement et le **coût énergétique** de chaque potentiel d'action (le Na⁺ entré doit être repompé). Tous les canaux plus lents sont explicites.

**Plasticité intrinsèque.** L'homéostasie ajuste lentement les **effectifs de canaux** en fonction du calcium moyen, comme le fait la régulation de l'expression des canaux dans un vrai neurone.

## Conséquences
- (+) Exactement l'information souhaitée (type et nombre), une polarisation calculée à partir des courants, et des dendrites qui calculent réellement.
- (+) Un neurone à dendrites vaut à peu près un petit réseau à deux couches : on peut avoir **moins de neurones** pour une puissance comparable.
- (−) Coût ×3 à ×5 : échelle visée revue à la baisse en profil `standard`, ou plus de neurones grâce au GPU plus tard.
- (−) Intégration plus délicate : couplage entre compartiments résolu de façon implicite, variables d'ouverture intégrées par une méthode exponentielle (Rush-Larsen). Pas de temps à valider dans le labo neuro.
- Voir le détail dans [[Modèle - Neurophysiologie]].
