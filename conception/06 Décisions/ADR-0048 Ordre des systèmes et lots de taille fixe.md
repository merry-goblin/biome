---
tags: [adr]
statut: acceptée
date: 2026-12-24
---
# ADR-0048 Ordre des systèmes et lots de taille fixe

Précise [[ADR-0007 Déterminisme et reproductibilité]] et [[ADR-0025 Déterminisme sur une même plateforme]] pour l'ordonnanceur ([[sched]]). Issue de la spécification de [[T0.9 - Horloges, phases, parallélisme]] (questions Q1 à Q3) et du constat A7 de l'[[Audit 2026-12-10]].

> [!note] Statut
> Acceptée par Alexandre le 2026-12-24, à la porte de T0.9 (questions Q1 à Q3 de la fiche).

## Contexte
Un résultat doit être identique au bit près avec 1 ou 16 threads. Le vault dit comment, mais avec des phrases qui se contredisent prises ensemble : « on lit l'état t et on écrit l'état t+1 », comme si toute la simulation avançait d'un bloc ; « une priorité fixe l'ordre à instant égal », ce qui n'aurait alors pas de sens ; « ordre de fusion fixé par identifiant d'entité », et ailleurs « dans l'ordre des lots ». De plus, le critère du palier « un système sous-cyclé donne le même résultat que sur l'horloge fine » est faux si le système du corps passe après celui du cerveau (essais L6, L8 et L10 de [[Lots déterministes et tâches de Jolt]]).

Options pour l'ordre à instant égal :
- **A. Les uns après les autres.** Chaque système voit ce que les précédents viennent d'écrire.
- **B. Tous à la fois.** Chacun lit l'état d'avant. L'ordre ne compte plus, mais tout l'état est en double, et deux systèmes qui écrivent la même donnée au même instant sont en conflit.

## Décision
Option A, avec ces règles.
1. **Une horloge est une période** ; son pas n commence à n × période. Avancer jusqu'à T fait tous les pas qui commencent **avant** T, et aucun de ceux qui commencent à T : l'état de l'ordonnanceur est un seul nombre, l'instant atteint, et une commande datée de T s'applique avant les systèmes de T.
2. **Entre systèmes, à instant égal** : l'un après l'autre, par priorité croissante, puis dans l'ordre des inscriptions, quelles que soient leurs horloges. Chacun lit ce que les précédents viennent d'écrire.
3. **Dans un système** : tous les lots d'une boucle lisent l'état d'avant la boucle. Le double tampon ne concerne donc que l'état qu'un système écrit **et** que d'autres entités lisent dans la même boucle.
4. **Lots de taille fixe.** Un lot est un intervalle d'éléments rangés dans un ordre fixe, celui des identifiants sauf raison écrite. Un résultat partiel appartient à un lot, jamais à un thread, et les partiels se réunissent dans l'ordre des lots. Pour une liste, c'est l'ordre des identifiants ; pour une somme en flottant, le résultat dépend de la taille de lot.
5. **La taille de lot fait partie de la simulation** : constante du code, choisie par chaque système. La changer revient à changer le modèle, et impose de refaire les hash de référence.
6. **Mêmes lots avec un seul thread.** Aucun raccourci.
7. **Erreurs** : tous les lots sont exécutés, l'erreur du plus petit numéro de lot ressort, et l'ordonnanceur s'arrête pour de bon.
8. **Sous-cyclage** : égal au calcul direct sur l'horloge fine à la condition que tout système qui écrit ses entrées ou lit ses sorties ait une période multiple de la sienne et passe avant lui (les autres conditions, internes au système, sont dans la fiche, table S). En pratique, **le cerveau passe en dernier**. C'est aussi l'ordre des causes : s'il passait avant, le corps agirait sur une activité cérébrale qui n'a pas encore eu lieu.

## Conséquences
- (+) Une seule copie de l'état ; le double tampon reste local à un système.
- (+) Le résultat, l'erreur éventuelle et l'état qu'elle laisse ne dépendent pas du nombre de threads.
- (+) Un instantané n'aura qu'un instant à garder pour l'ordonnanceur.
- (−) L'ordre des systèmes fait partie du modèle : déplacer une priorité change les résultats. Il se décide et s'écrit dans [[world]].
- (−) Sur l'ordre de lecture et d'écriture, `sched` ne vérifie rien : il ne sait pas ce que lit ou écrit un système. Restent la revue, ThreadSanitizer et la comparaison des hash.
- (−) Régler la taille de lot pour la vitesse change les résultats au dernier chiffre : à faire tôt, par système.

## Liens
[[ADR-0007 Déterminisme et reproductibilité]] · [[ADR-0015 Précision numérique mixte]] · [[ADR-0022 Moteur physique Jolt]] · [[ADR-0025 Déterminisme sur une même plateforme]] · [[Horloges et ordonnancement]] · [[Lots déterministes et tâches de Jolt]] · [[T0.9 - Horloges, phases, parallélisme]]
