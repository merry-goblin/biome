---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0011 Taille du monde paramétrable et profils

> [!note] Modifiée par ADR-0046
> [[ADR-0046 Taille minimale du monde en tore]] (porte de T0.8, 2026-12-24) : en tore, le plus petit côté dépasse strictement 2 × (plus grande portée des regards et des cônes + plus grand rayon), annoncés à la création de l'index. La contrainte sur l'odorat ne change pas.

## Contexte
Alexandre veut une taille de monde variable, pour pouvoir aussi tourner sur une petite configuration.

## Décision
- Taille du monde, taille des cellules des champs, nombre de compartiments par neurone et effectifs initiaux sont des **paramètres de scénario**, jamais des constantes du code.
- Des **profils** prêts à l'emploi fixent des valeurs cohérentes :

| Profil | Monde | Animaux | Neurones par animal | Plantes | Usage |
|---|---|---|---|---|---|
| `mini` | 30 × 30 m | 10 à 20 | 100 à 300, ponctuels | ~1 000 | CI, portable, débogage |
| `standard` | 100 × 100 m | 50 à 150 | 300 à 1 000 | ~10 000 | expériences courantes |
| `grand` | 250 × 250 m | 200 à 300 | 500 à 2 000 | ~50 000 | machine puissante, GPU plus tard |

Valeurs indicatives, à recalibrer avec les benchmarks.

> [!note] Révision du 2026-12-11
> Les effectifs sont **provisoires** : ils seront recalibrés par l'exploration E1 sur la machine de référence (PC fixe d'Alexandre, 6 cœurs). Chaque profil fixe aussi le **niveau de cerveau** des populations et des **plafonds durs** (neurones, synapses par neurone, compartiments) ; le génome varie à l'intérieur ([[ADR-0027 Échelle de cerveaux et amorçage]]). Les critères écologiques (prédateurs, coexistence) se jugent en profil `standard` ou `grand`, jamais en `mini`.

## Principe
On garde **constantes les densités** (plantes et animaux par m²) et on fait varier la surface. Les comportements restent comparables d'un profil à l'autre. Seule la taille des populations change, et donc le risque d'extinction par hasard.

## Conséquences
- (+) Les tests de scénario tournent en CI sur le profil `mini`.
- (−) Un petit monde amplifie le hasard démographique : les critères d'acceptation précisent le profil sur lequel ils s'appliquent.
- Contrainte : le côté du monde doit valoir au moins deux fois la plus grande portée de perception (voir [[ADR-0012 Topologie du monde]]).
