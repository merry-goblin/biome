---
tags: [adr]
statut: proposée
date: 2027-01-02
---
# ADR-0061 Plusieurs scénarios courts par palier

> Proposée à la spécification de T1.3 ; à trancher par Alexandre à la porte (question 2).

Précise [[ADR-0058 Scénarios courts et longs d'un palier]], point 1 (« un scénario court par palier »). Issue de la spécification de [[T1.3 - Deux mondes, et le temps en jours]] (question 2).

## Contexte
T1.3 livre le mécanisme des scénarios courts : un test par fichier, en Release seulement, et un garde-fou. Le seul scénario court prévu au palier 1, celui de l'écosystème, n'arrive qu'en T1.6. D'ici là, aucun scénario du dépôt n'emploierait ce mécanisme, ni les dates en jours.

Options :
- (A) permettre plusieurs scénarios courts par palier, et ajouter dès T1.3 un scénario de particules en jours, `scenarios/p1/calendar.toml` ;
- (B) s'en tenir à un seul, et n'essayer le mécanisme que sur des exemples de test jusqu'à T1.6.

## Décision
Option A.
1. Un palier a **au moins un** scénario court, et un de plus seulement s'il vérifie un calcul ou un chemin qu'aucun autre ne couvre. Chacun le dit dans son commentaire de tête.
2. Les règles d'ADR-0058 valent pour chacun : quelques secondes, Release seulement, 1 et 16 threads, son test ctest, ses états de référence. Que chaque règle du monde serve au moins une fois s'exige de l'ensemble des scénarios courts d'un même monde, pas de chacun.
3. `p1/calendar.toml` vérifie les dates en jours, `start_day` et `profile` sur le monde de particules. Il **reste** quand le scénario court de l'écosystème arrive en T1.6 : leurs mondes sont différents.

## Conséquences
- (+) Le mécanisme et les dates en jours sont essayés de bout en bout dès T1.3.
- (+) En T1.6, si les états de l'écosystème changent et pas ceux de `p1_calendar`, la cause n'est pas dans le calcul des dates.
- (−) Une table de plus à tenir dans chaque fichier de `scenarios/reference/`, et 0,3 s de calcul par passage en Release (mesuré sous Linux).
- (−) « Un de plus » peut se répéter : chaque ajout se justifie à une porte.

## Liens
[[ADR-0058 Scénarios courts et longs d'un palier]] · [[ADR-0052 États de référence et campagne sur un ordinateur]] · [[ADR-0045 Sobriété et durée des tests]] · [[scenario]]
