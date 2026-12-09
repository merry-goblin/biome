---
tags: [pilotage]
---
# Questions ouvertes

## À valider par Alexandre (décisions proposées le 2026-12-09)
- [ ] [[ADR-0012 Topologie du monde]] : tore par défaut, murs en option.
- [ ] [[ADR-0013 Formes de vie végétales et reproduction végétative]] : trois formes au palier 2, l'arbre au palier 3.
- [ ] [[ADR-0014 Neurone à compartiments réduits et canaux comptés]] : soma + 0 à 3 dendrites, populations de canaux comptées, potentiel d'action AdEx.
- [ ] [[ADR-0015 Précision numérique mixte]] : float pour l'état rapide, double pour les bilans.
- [ ] [[ADR-0016 Neuromodulateurs génériques et progressifs]] : dopamine d'abord.
- [ ] [[ADR-0018 Sens et actions initiaux]] : vision en couleurs, odorat, toucher ; « mordre » unique.
- [ ] [[ADR-0019 Calendrier compressé]] : jour de 4 min, année de 24 jours.

## Avant le palier 9
- [ ] Plan de locomotion : vue de dessus avec pattes à adhérence, monde en 3D, ou labo en vue de côté ([[ADR-0020 Corps articulés et muscles]]).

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
