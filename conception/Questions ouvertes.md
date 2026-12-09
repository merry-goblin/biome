---
tags: [pilotage]
---
# Questions ouvertes

## À valider par Alexandre (porte 1 du palier 0)
- [ ] [[Palier 0 - Fondations]] : tranches, interfaces esquissées, critères d'acceptation.
- [ ] [[ADR-0024 Aléatoire à compteur]] : Philox au lieu de PCG.

## Avant le palier 9
- [ ] Technologie de rendu 3D du visualiseur.

## À trancher plus tard
- [ ] Bruit de canal activé par défaut ou non (palier 4).
- [ ] Liste exacte des canaux par compartiment au palier 4.
- [ ] Partage de ressources entre rejets végétaux (intégration clonale).
- [ ] Vent et CO₂ dans le climat : seulement si un palier le justifie.

## Résolues
- [x] Méthode, stratégie de tests, agents : validés ([[ADR-0006 Briques indépendantes]], [[ADR-0007 Déterminisme et reproductibilité]], [[ADR-0008 Tests écrits avant le code par un agent distinct]]).
- [x] Dépôt GitHub, licence MIT, Alexandre pousse ([[ADR-0009 Dépôt GitHub et licence MIT]]).
- [x] Catch2 v3 et TOML ([[ADR-0010 Outillage de tests et format des scénarios]]).
- [x] Taille du monde paramétrable, profils ([[ADR-0011 Taille du monde paramétrable et profils]]).
- [x] Variables climatiques : rayonnement, température, précipitations, humidité ([[Modèle - Environnement]]).
- [x] Reproduction végétative : oui ([[ADR-0013 Formes de vie végétales et reproduction végétative]]).
- [x] Reproduction animale selon l'espèce ([[ADR-0017 Reproduction animale propre à chaque espèce]]).
- [x] Dépôt créé (`merry-goblin/biome`), identité des commits connue.
- [x] Corps articulés et muscles en fin de projet ([[ADR-0020 Corps articulés et muscles]]).
- [x] Tore, formes de vie végétales, neurones à compartiments, précision mixte, neuromodulateurs, sens et actions, calendrier : validés (ADR 0012 à 0016, 0018, 0019).
- [x] Le monde passera en 3D ; plan de locomotion tranché ([[ADR-0021 Trajectoire vers la 3D]]).
- [x] Moteur physique : Jolt ([[ADR-0022 Moteur physique Jolt]]).
- [x] Morphologie génétique ([[ADR-0023 Morphologie génétique]]).
