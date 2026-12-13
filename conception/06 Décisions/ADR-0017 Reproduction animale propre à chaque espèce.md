---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0017 Reproduction animale propre à chaque espèce

## Contexte
Sexuée, asexuée, ou les deux ? Alexandre : selon l'espèce.

## Décision
- Le **mode de reproduction est un gène** : asexué (clone avec mutations), sexué (deux parents, recombinaison) ou facultatif (avec une probabilité de chaque mode).
- Les populations fondatrices reçoivent le mode de leur « espèce ». Ce gène mute rarement, ce qui permet à un mode de céder la place à l'autre.
- **Reproduction sexuée** : il faut un partenaire compatible (distance génétique sous un seuil, lui aussi génétique) et que les deux le veuillent (action « se reproduire »). Le coût énergétique est partagé selon un gène d'investissement parental.
- **L'espèce n'est pas une étiquette du code.** Elle sert à nommer les fondateurs et à l'analyse : les métriques regroupent les individus par proximité génétique.

## Conséquences
- (+) On peut comparer les deux modes dans un même monde, et observer la formation d'espèces.
- (−) Le génome animal gagne quelques gènes ; les scénarios précisent le mode des fondateurs.

> [!note] Complément du 2026-12-11
> Le même principe s'applique désormais à la flore, avec la pollinisation ; nombre d'espèces fondatrices et détection des espèces : [[ADR-0032 Espèces fondatrices et pollinisation]].
