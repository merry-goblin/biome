---
tags: [architecture, énergie]
statut: validé (révisé le 2026-12-11)
---
# Flux d'énergie et de matière

## Trois monnaies
1. **Énergie**, en joules (équivalent biomasse ou carbone). Système **ouvert** : elle entre par le soleil et sort sous forme de chaleur (respiration).
2. **Nutriment limitant générique « N »**. Système **ouvert et comptabilisé** : il entre par la fixation biologique et le dépôt atmosphérique, sort par lessivage et par le feu, et circule entre les deux ([[ADR-0035 Azote en cycle ouvert]]).
3. **Eau**. Elle entre par la pluie et sort par évaporation, transpiration et drainage ; elle passe aussi par l'eau de surface et par les animaux qui boivent ([[ADR-0037 Eau de surface et soif]]).

L'acidité du sol (pH) n'est pas une monnaie : c'est un état du sol, hors des invariants de conservation ([[ADR-0031 Acidité du sol]]).

## Schéma
```mermaid
flowchart LR
  Soleil((Soleil)) -->|photosynthèse| Plantes
  Pluie((Pluie)) --> EauSol[Eau du sol]
  EauSol -->|absorption| Plantes
  NutSol[Nutriments du sol] -->|absorption racinaire| Plantes
  Plantes -->|consommation| Herbivores
  Herbivores -->|prédation| Carnivores
  Plantes -->|mort, litière| MM[Matière morte]
  Herbivores -->|mort, déjections| MM
  Carnivores -->|mort, déjections| MM
  MM -->|décomposition| NutSol
  Plantes -->|respiration| Chaleur((Chaleur))
  Herbivores -->|respiration, cerveau| Chaleur
  Carnivores -->|respiration, cerveau| Chaleur
  Plantes -->|transpiration| Atmo((Atmosphère))
  Air((Air)) -->|fixation| Plantes
  NutSol -->|lessivage| Draine((Eau drainée))
  Pluie -->|ruissellement| Mares[Eau de surface]
  Mares -->|boire| Herbivores
```

## Invariants (à tester)
- **Nutriment N** : la variation de la somme sol + matière morte + tous les organismes égale les entrées moins les sorties déclarées, à ε près, à chaque pas.
- **Énergie** : Δ stocks = entrées solaires − chaleur − pertes comptabilisées, à ε près.
- **Aucun flux sans source et sans destination déclarées** : [[metabolism]] l'impose par construction.
- **Aucune quantité négative.**

## Pourquoi c'est important
Sans cycle fermé, le sol s'épuise et l'écosystème s'effondre lentement, ce qui est difficile à diagnostiquer. Sans comptabilité stricte, une erreur de signe crée de l'énergie « gratuite » et fausse toute l'évolution.
