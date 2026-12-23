---
tags: [adr]
statut: acceptée sous réserve de mesure
date: 2026-12-09
---
# ADR-0019 Calendrier compressé

> [!note] Précisée par T0.7
> [[T0.7 - Temps, calendrier, hash]] (porte du 2026-12-23) : jours et années sont numérotés **à partir de 0** ; la simulation commence **par défaut** le premier jour du printemps à minuit ; les quatre saisons sont égales, donc le nombre de jours par an est un **multiple de 4** ; un jour dure **au plus 24 h neuronales**. La décision ne change pas.

## Contexte
[[ADR-0003 Compression du temps écologique]] introduit un facteur K entre temps neuronal et temps écologique, sans en fixer la valeur. En réalité, un seul facteur ne suffit pas : avec 365 jours par an et une journée de quelques minutes, une année durerait une journée de calcul et les saisons seraient trop lentes par rapport à la vie d'un animal.

## Décision
Le calendrier se règle par deux paramètres : la **durée d'un jour** en temps neuronal, et le **nombre de jours par an**. Valeurs initiales :

| Grandeur | Valeur | En temps neuronal |
|---|---|---|
| Jour | — | **4 min** (K = 360) |
| Année | **24 jours** | 1 h 36 |
| Saison | 6 jours | 24 min |
| Herbacée annuelle | 1 an | 1 h 36 |
| Maturité d'un animal | ~½ an | ~48 min |
| Vie d'un animal | 1 à 3 ans (génétique) | 1 h 36 à ~5 h |
| Arbre | 20 à 100 ans | 32 à 160 h |

## Pourquoi ces valeurs
- **Un animal vit plusieurs saisons** : l'environnement change pendant sa vie, ce qui rend l'apprentissage utile.
- **Il apprend pendant des heures de temps neuronal**, ce qui est plausible biologiquement.
- **Il mange plusieurs fois par jour** : une journée de 4 minutes laisse le temps à des comportements de recherche de nourriture.
- Les paramètres des plantes et de la physiologie lente sont exprimés en **jours et en années du calendrier**, pas en secondes : ils restent valables si on change le calendrier.

## Conséquences à connaître
- **L'évolution animale est coûteuse en temps de calcul.** 100 générations ≈ 100 ans ≈ 160 h de temps neuronal. En temps réel, cela fait environ une semaine en profil `standard` ; en profil `mini` (environ ×10 plus rapide), environ 16 h. C'est le prix d'un cerveau neurophysiologique. Le GPU et les profils réduits sont les leviers.
- **Phase de pré-croissance.** Tant qu'il n'y a pas d'animaux, aucun neurone ne tourne et la végétation avance à la vitesse de l'horloge des plantes, en quelques minutes par siècle simulé. Un scénario commence donc par faire pousser la végétation seule, sauvegarde l'instantané ([[persist]]), puis introduit les animaux.
- Valeurs à recalibrer aux paliers 6 et 7, et à confirmer par l'exploration E1 (coût de calcul).
- La mise à l'échelle des processus (deux facteurs, K pour le jour et f_an pour l'année, conversion des coûts) est précisée par [[ADR-0029 Échelle du temps et des processus]].
