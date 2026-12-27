---
tags: [adr]
statut: acceptée
date: 2026-12-26
---
# ADR-0052 États de référence et campagne sur un ordinateur

> Acceptée par Alexandre le 2026-12-27, à la porte de T0.13 (questions Q1 à Q3 de la fiche).

Prolonge [[ADR-0025 Déterminisme sur une même plateforme]], [[ADR-0047 Coût des benchmarks comparé au commit de la porte]] (point 5) et [[ADR-0051 Format des scénarios et des verdicts]]. Issue de la spécification de [[T0.13 - Acceptation du palier]] (questions Q1 à Q3).

## Contexte
Deux dérives passent sous les contrôles actuels.
- **Le résultat change sans qu'on l'ait voulu.** Les critères d'un scénario disent que l'énergie est conservée ; ils ne disent pas que la simulation est la même qu'hier. Un ordre de calcul changé par mégarde ne se voit pas.
- **Le programme ralentit peu à peu.** La CI refuse une hausse de plus de 10 % par tranche, en nombre d'instructions. Une hausse de 9 % à chaque tranche passe toujours, et rien ne dit combien de temps prend vraiment une simulation, ni ce que rapportent plusieurs threads.

Pour la première, il faut inscrire les états finaux dans le dépôt. Le danger est qu'un tel nombre change pour une raison qui n'est pas une faute : les fonctions `sin` ou `exp` donnent un dernier chiffre différent selon la version de la bibliothèque C et selon le processeur ([[Campagne de nuit sous Windows]], RC10).

Pour la seconde, il faut un ordinateur stable et une mémoire. Options envisagées : chronométrer les benchmarks existants (leur partie utile dure de 0,4 à 12 millisecondes, et lancer le programme en prend déjà deux) ; appliquer un test statistique à treize nuits de mesures ; ou chronométrer une vraie simulation et montrer le tableau.

## Décision
1. **Les états finaux de chaque scénario de palier sont inscrits dans le dépôt**, un fichier par système (`scenarios/reference/`), et comparés à chaque passage de la CI. Une différence fait échouer.
2. **Un état de référence ne se refait que si la tranche l'a annoncé à sa porte** (`porte2_exceptions`) et qu'Alexandre l'a validé. Sinon, c'est une régression.
3. **Seulement pour un calcul dont l'arrondi est fixé par la norme** : les quatre opérations, la racine carrée, le reste d'une division, les conversions. Un monde qui appelle une fonction mathématique n'a pas d'état de référence en CI ; ses garanties se vérifient à l'intérieur d'un même passage (deux exécutions, plusieurs nombres de threads). Le palier 1 dira ce qu'il faut de plus.
4. **Linux et Windows ne sont pas comparés entre eux** par un test. S'ils s'accordent, on le constate.
5. **Le temps réel se mesure sur une simulation entière**, `scenarios/vitesse/`, par `tools/campagne.py`, lancé à la main sur l'ordinateur d'Alexandre : le meilleur de plusieurs lancements, avec un nombre croissant de threads. Les benchmarks restent comptés en instructions, en CI.
6. **La campagne signale un ralentissement, elle ne le juge pas** : plus de 10 % par rapport au meilleur temps des trois premières campagnes du même ordinateur et du même compilateur. Un état final différent, lui, est un échec.
7. **L'historique reste sur l'ordinateur** (`runs/`, hors de git). Les chiffres à garder vont dans le rapport de fin de palier, avec les comptes d'instructions de la CI.

## Conséquences
- (+) Un changement involontaire du moindre chiffre se voit à la première PR.
- (+) Une dérive lente se voit, puisque sa référence ne bouge pas, et un parallélisme qui ne servirait plus à rien aussi.
- (+) Aucun nombre à surveiller tous les jours, aucune alerte qui bloque.
- (−) Changer la simulation exprès demande une ligne de plus à la porte, et de recopier une table par système.
- (−) Le point 3 ne couvrira sans doute pas le premier écosystème, qui emploiera des exponentielles.
- (−) L'historique se perd avec le disque ; changer de compilateur ou d'ordinateur en commence un autre.
- (−) Une première campagne faite sur un ordinateur occupé donne une référence trop indulgente ; les deux suivantes la corrigent.

## Liens
[[T0.13 - Acceptation du palier]] · [[Campagne de nuit sous Windows]] · [[Compiler sous Windows avec Visual Studio 2026]] · [[Stratégie de tests]] · [[ADR-0025 Déterminisme sur une même plateforme]] · [[ADR-0026 Méthode révisée après audit]] · [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]] · [[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]] · [[ADR-0047 Coût des benchmarks comparé au commit de la porte]] · [[ADR-0051 Format des scénarios et des verdicts]]
