---
tags: [modèle]
brique: "[[environment]]"
statut: validé dans ses grandes lignes ; détaillé à chaque palier
---
# Modèle - Environnement

## Variables climatiques
Ce sont les grandeurs que l'environnement produit au fil du temps et que les organismes subissent. Liste retenue :

| Variable | Unité | Effets principaux |
|---|---|---|
| Rayonnement incident | W/m² | photosynthèse, lumière au sol, vision (luminosité) |
| Température de l'air | °C | vitesses métaboliques (Q10), germination, stress |
| Précipitations | mm/jour | eau du sol |
| Humidité de l'air | % | évaporation, transpiration |

Plus tard, si un palier le justifie : **vent** (dispersion des semences, transport des odeurs), **CO₂** (photosynthèse), température du sol. Le relief arrive avec le passage en 3D, au palier 10.

## Composition d'une variable
`valeur(t) = base + Σ cycles(t) + bruit(t) + événements(t)`
- **Base** : constante, ou dérive lente scriptée (réchauffement progressif).
- **Cycles** : jour/nuit et saisons. Sinusoïdes, ou profils tabulés plus réalistes (le rayonnement est nul la nuit et ne peut pas être une simple sinusoïde).
- **Bruit** : processus stochastique corrélé dans le temps (par exemple Ornstein-Uhlenbeck), tiré de la graine aléatoire.
- **Événements** : sécheresse, vague de froid, pluie exceptionnelle, avec date, durée et intensité.

## Couplage aux champs
- Pluie → eau du sol (avec infiltration et ruissellement simplifiés).
- Évaporation ∝ température et humidité, prélevée sur l'eau du sol.
- Rayonnement → lumière au sol après ombrage (voir [[Espace 2D et champs]]).
- Roche mère → pH du sol, qui y revient à la vitesse de son pouvoir tampon ; la litière acide l'abaisse ; en option, la pluie le lessive lentement. Le pH règle la décomposition et la tolérance des plantes ([[ADR-0031 Acidité du sol]]).

## Rôle pour l'apprentissage
L'apprentissage n'est avantageux que si l'environnement **varie pendant la vie** d'un animal, de façon en partie prévisible. Les cycles et les événements sont donc le moteur de l'intérêt d'apprendre. Les durées de cycle se calibrent par rapport à la durée de vie (voir [[Horloges et ordonnancement]]).

## Tests de fidélité envisagés
- Période, amplitude et phase des cycles.
- Statistiques du bruit (moyenne, variance, autocorrélation).
- Bilan hydrique : pluie − évaporation − absorption − drainage = Δ eau du sol.
- pH du sol : sans litière, il revient vers celui de la roche mère avec la constante de temps du pouvoir tampon.
