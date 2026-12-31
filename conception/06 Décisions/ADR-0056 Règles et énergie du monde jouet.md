---
tags: [adr]
statut: acceptée
date: 2026-12-30
---
# ADR-0056 Règles et énergie du monde jouet

> Acceptée par Alexandre le 2026-12-30, à la validation de la spécification du palier 1 ; le point 7 vient de sa réponse à la question 4.

Fixe les règles provisoires de [[flora]], [[fauna]] et [[interactions]] au palier 1. Issue de la spécification du [[Palier 1 - Écosystème jouet]], qui donne les formules et les valeurs de départ. Les points 1, 5 et 7 suivent les réponses d'Alexandre du 2026-12-30 (questions 1, 2 et 4 de cette note).

## Contexte
Le premier écosystème arrive avant [[metabolism]] et [[genetics]] (palier 3) et avant [[fields]] (palier 2). Il lui faut pourtant des naissances, sinon rien n'oscille, et une énergie comptée sans faute.

Options pour l'énergie : (A) un registre de flux dans `world` ; (B) une version minimale de `metabolism`, dont la forme serait devinée avant qu'[[ADR-0030 Métabolisme DEB et allométrie]] soit tranchée ; (C) aucun compte, seulement des stocks, donc aucun contrôle.

## Décision
1. **Reproduction** : un herbivore se reproduit seul. Assez âgé et assez de réserves, il donne une part fixe de son énergie à une copie de lui-même, et en perd une autre en chaleur. Rien n'est créé.
2. **Part non broutable** : une fraction de chaque plante ne se mange pas. Une plante ne meurt donc jamais au palier 1.
3. **Partage** : quand la demande dépasse ce qui reste, chaque animal reçoit la même proportion de sa demande.
4. **Registre de flux** (option A), privé à `world`. Trois comptes : soleil reçu, chaleur, matière morte. Chaque calcul rend ses flux avec leur source et leur destination. À chaque mesure : plantes + animaux + chaleur + matière morte − soleil = total du départ, à la tolérance près.
5. **Aucune immigration.** Une extinction est un résultat.
6. **Aucune fonction mathématique** dont l'arrondi n'est pas fixé par la norme : quatre opérations et racine carrée seulement. Les états de référence d'[[ADR-0052 États de référence et campagne sur un ordinateur]] (point 3) restent donc possibles.
7. **Aveugles la nuit, sans sommeil.** Quand la lumière est nulle, les rayons de vision ne rendent rien ; le goût reste. Rien d'autre ne change : ni l'entretien, ni la vitesse de broutage. `world` donne la lumière en paramètre à [[fauna]], qui ne dépend pas d'[[environment]]. Le sommeil sera étudié plus tard ([[Questions ouvertes]]).

Ces règles valent pour le palier 1. Les points 1 à 4 seront remplacés aux paliers 3 et 6, derrière les mêmes interfaces ; le principe du point 4, « aucun flux sans source ni destination », reste.

## Conséquences
- (+) Une énergie qui apparaît ou disparaît sans être notée se voit à la mesure suivante.
- (+) La CI peut comparer les états finaux du monde jouet, comme ceux des particules.
- (−) Un flux noté dans le mauvais compte passe le contrôle : il faut des tests de formule.
- (−) Le point 6 exclut les sinus et les exponentielles : lumière en parabole, repousse calculée pas à pas. Un monde plus riche devra sans doute y renoncer.
- (+) Le point 7 n'ajoute aucune règle au cerveau : un animal erre la nuit parce qu'il ne voit rien.
- (−) Le point 7 ralentit la population : dans l'essai, un tiers de naissances en moins et un cycle de 23 jours au lieu de 14. La vitesse de broutage reste à régler (E5).
- (−) La part non broutable est une convention, pas un fait mesuré ([[Dynamique plantes-herbivores]]).

## Liens
[[Flux énergie et matière]] · [[Dynamique plantes-herbivores]] · [[ADR-0017 Reproduction animale propre à chaque espèce]] · [[ADR-0027 Échelle de cerveaux et amorçage]] · [[ADR-0029 Échelle du temps et des processus]]
