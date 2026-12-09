---
tags: [pilotage, paliers]
statut: proposé
---
# Feuille de route

Chaque palier a des **critères d'acceptation** qui deviendront des tests de scénario (N4/N5, voir [[Stratégie de tests]]) avant toute implémentation. Les seuils chiffrés sont indicatifs et seront fixés à la porte 1 de chaque palier.

```mermaid
flowchart LR
  P0[P0 Fondations] --> P1[P1 Environnement]
  P1 --> P2[P2 Flore plastique]
  P2 --> P3[P3 Flore évolutive]
  P0 --> P4[P4 Labo neuro]
  P3 --> P5[P5 Herbivores évolutifs]
  P4 --> P5
  P5 --> P6[P6 Apprentissage]
  P6 --> P7[P7 Carnivores]
  P7 --> P8[P8 Interaction et perturbations]
  P8 --> P9[P9 Passage en 3D]
  P9 --> P10[P10 Corps articulés et marche]
```
Le palier 4 ne dépend que des fondations : il peut avancer **en parallèle** des paliers 1 à 3.

## P0 — Fondations
Spécification détaillée, tranche par tranche : [[Palier 0 - Fondations]].

Briques : [[core]], [[spatial]], [[sched]], [[metrics]], squelettes de [[world]] et [[command]], app-headless, CI.
- [ ] Hash d'état identique avec 1, 2, 8 et 16 threads sur un monde d'entités factices.
- [ ] Index spatial = recherche exhaustive (propriétés).
- [ ] Rejeu d'un journal de commandes avec hash identique.
- [ ] CI verte sur Linux/Clang (avec sanitizers) et Windows/MSVC ; vérification du graphe de dépendances active.
- [ ] Les agents de la phase A sont définis et ont produit au moins une tranche complète.

## P1 — Environnement et champs
Briques : [[fields]], [[environment]] ; premier app-viewer.
- [ ] Cycles jour/nuit et saisons conformes (période, amplitude, phase).
- [ ] Diffusion conforme à la solution analytique ; conservation.
- [ ] Bilan hydrique fermé sur 1 an écologique.
- [ ] Un scénario de sécheresse fait baisser l'eau du sol puis la laisse se reconstituer.

## P2 — Flore plastique (trois formes de vie, sans évolution)
Briques : [[metabolism]], [[flora]], [[persist]].
- [ ] Chaque forme seule (herbacée annuelle, vivace clonale, arbuste) atteint un équilibre de biomasse dans au moins 95 % des graines.
- [ ] Les trois formes ensemble : l'arbuste réduit la croissance des herbacées sous sa canopée dans la proportion prévue.
- [ ] La vivace clonale colonise par rejets (agrégats mesurables), l'annuelle par semences (dispersion plus large).
- [ ] Étiolement : dans une zone ombragée, hauteur relative supérieure d'au moins X %.
- [ ] Sol sec : rapport racines/parties aériennes supérieur d'au moins X %.
- [ ] Cycle du nutriment N fermé à ε près sur toute la durée.
- [ ] Sauvegarde puis rechargement transparents.

## P3 — Flore multi-espèces et évolutive
Briques : [[genetics]] ; évolution des plantes activable.
- [ ] Ajout de l'arbre : succession reproductible (herbacées → arbustes → arbres) après une perturbation, en pré-croissance sans animaux.
- [ ] Sous sécheresse prolongée, l'investissement racinaire moyen augmente au fil des générations (évolution activée), mais pas sans évolution (contrôle).

## P4 — Labo neuro (isolé)
Briques : [[neuro]] ; app-neurolab.
- [ ] Tous les tests de fidélité de [[Modèle - Neurophysiologie]] passent, en `float` et en `double`.
- [ ] Pas de temps validé (0,25 ou 0,5 ms) pour les neurones à compartiments.
- [ ] Plateau NMDA déclenché par des entrées groupées sur une branche, pas par les mêmes entrées dispersées.
- [ ] Un réseau aléatoire de 1 000 neurones reste dans une plage d'activité saine sans réglage manuel (homéostasie).
- [ ] Un circuit minimal apprend une association stimulus → récompense via la dopamine, et ne l'apprend pas sans dopamine (ablation).
- [ ] Budget de performance atteint (à fixer), coût réel des compartiments mesuré et profils recalibrés.

## P5 — Herbivores évolutifs
Briques : [[neurodev]], [[fauna]], `bodydev` (corps paramétrique), `biomech` (Jolt, verrou 2D). Voir [[ADR-0023 Morphologie génétique]] et [[ADR-0022 Moteur physique Jolt]].
- [ ] Une population d'herbivores reste viable pendant N jours dans au moins X % des graines (avec un cerveau de test, puis avec un cerveau évolué).
- [ ] Le temps moyen pour trouver de la nourriture diminue au fil des générations.
- [ ] Les herbivores n'éradiquent pas la flore (rétroaction des défenses ou de la démographie).
- [ ] La forme du corps (taille, allongement, position des yeux) dérive de façon mesurable sous une pression de sélection connue.

## P6 — Apprentissage au cours de la vie
- [ ] Dans un environnement variable, l'efficacité d'alimentation d'un individu **augmente au cours de sa vie**.
- [ ] **Ablation** : la plasticité désactivée donne des performances significativement plus faibles.
- [ ] Dans un environnement parfaitement stable, l'avantage de la plasticité diminue (cohérence avec la théorie).

## P7 — Carnivores et chaîne trophique complète
- [ ] Coexistence des trois niveaux pendant N jours dans au moins X % des graines.
- [ ] Oscillations proies/prédateurs observables.
- [ ] Émergence de comportements de fuite chez les herbivores (distance de fuite mesurable, en hausse sous prédation).

## P8 — Interaction et perturbations
- [ ] Outils démiurge complets dans app-viewer, tous passant par [[command]].
- [ ] Bifurcation d'expériences à partir d'un instantané.
- [ ] Étude de réponse à une perturbation (changement climatique progressif).
- [ ] Évaluation d'un passage sur GPU de [[neuro]] si les budgets l'exigent.

## P9 — Passage en 3D
Voir [[ADR-0021 Trajectoire vers la 3D]].
- [ ] Relief : champ d'altitude, eau qui s'écoule vers le bas.
- [ ] Gravité ; verrou `Plane2D` levé dans `biomech` : les corps simples reposent sur le relief.
- [ ] Ombrage selon la direction du soleil (heure, saison) ; tests de fidélité sur des ombres portées connues.
- [ ] Vision en élévation (rayons 3D).
- [ ] Visualiseur 3D (technologie à choisir).
- [ ] Les scénarios des paliers 2 à 7, rejoués sur sol plat, donnent des résultats statistiquement équivalents à ceux de la phase 2D.

## P10 — Corps articulés évolutifs et marche
Voir [[ADR-0020 Corps articulés et muscles]] et [[ADR-0023 Morphologie génétique]]. Application : `app-locolab`.
- [ ] Labo de locomotion : une articulation motorisée suit une consigne ; puis une paire de muscles antagonistes reproduit les courbes force-longueur et force-vitesse de référence.
- [ ] Un graphe morphologique se déroule en corps viable (symétries, récursion) ; mutations toujours viables ou rejetées proprement.
- [ ] Un circuit oscillant issu de [[neurodev]] produit un rythme stable sans entrée rythmique.
- [ ] Des corps articulés apprennent à se déplacer : la vitesse moyenne augmente au cours de la vie (plasticité) et au fil des générations (évolution) ; l'ablation de la plasticité réduit le gain au cours de la vie.
- [ ] Coût de calcul mesuré et profils recalibrés.
