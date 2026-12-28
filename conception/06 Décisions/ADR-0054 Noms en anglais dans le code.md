---
tags: [adr]
statut: acceptée
date: 2026-12-28
---
# ADR-0054 Noms en anglais dans le code

Remplace la règle « identifiants en français sans accents » de `CLAUDE.md` (règle 6). Précise [[ADR-0049 Format des mesures et des sorties]] et [[ADR-0051 Format des scénarios et des verdicts]] pour les noms qu'ils fixent.

> [!note] Statut
> Acceptée par Alexandre le 2026-12-28 : « je préfères que l'on reste sur un développement standard en anglais », puis « Je suis tes recommandations » (commentaires en français ; clés des scénarios et colonnes des CSV en anglais ; outils Python dans une seconde tranche).

## Contexte
Les noms du code sont en français depuis T0.2 (`974785e`, 2026-12-09). Cette règle n'a jamais eu d'ADR, et rien ne montre qu'elle ait été soumise à Alexandre. Il la trouve étrange : l'usage, en développement, est l'anglais.

Le changement touche 170 fichiers C++ (environ 30 000 lignes, dont 18 000 de tests ; environ 2 500 noms), puis environ 12 700 lignes de Python dans `tools/`. Il ne sera jamais aussi petit : le palier 1 ajoutera les premières briques du vivant.

## Décision
1. **En anglais, tous les noms du code** : types, fonctions, variables, constantes, fichiers source, cibles et options de CMake. **Et tous les noms des formats** : clés des scénarios (`duree_s` devient `duration_s`), clés de `verdict.toml`, colonnes et noms des séries dans les CSV, noms des métriques, options de ligne de commande.
2. **En français, tout ce qui se lit comme un texte** : commentaires, vault, modes d'emploi, messages et rapports affichés, phrases qui nomment les tests, messages de commit. Les commentaires portent les contrats détaillés, qui renvoient aux fiches du vault : une seule langue pour les deux.
3. **Le style des noms ne change pas** : `PascalCase` pour les types et les valeurs d'énumération, `snake_case` pour le reste, `_` à la fin des membres privés, espaces de noms `alife::<brique>`. Orthographe américaine (`neighbor`, `behavior`), celle des bibliothèques employées.
4. **Un seul nom anglais par notion.** Le [[Glossaire]] donne le nom employé dans le code pour les notions du projet ; T0.18 l'y ajoute.
5. **L'existant est renommé par deux tranches d'outillage, avant le palier 1**, dans cet ordre : **T0.18** pour le C++ et les formats, **T0.19** pour `tools/`. Séparées, car les outils contrôlent la première. D'ici là, un nom existant ne change pas hors de ces tranches, et un nom nouveau est en anglais.
6. **Renommer ne change aucun calcul.** Preuves exigées : les 20 états de référence, les dix comptes d'instructions et les 396 tests restent les mêmes. Une tranche de renommage ne corrige rien d'autre ; un défaut trouvé en route est noté, pas traité.
7. **Les fiches de tranche fermées et les ADR acceptés ne sont pas réécrits** : ils gardent les noms de leur époque. Les notes tenues à jour (briques, applications, modes d'emploi) suivent le code.

## Conséquences
- (+) Un développeur retrouve les noms auxquels il s'attend, et les mêmes que ceux de la bibliothèque standard, de Catch2 ou de Jolt.
- (+) Le dépôt, public, devient abordable pour quelqu'un d'autre.
- (−) Les fiches de T0.4 à T0.13 citent des noms qui n'existeront plus : une table de correspondance est livrée par T0.18.
- (−) L'historique git de chaque fichier se suit moins bien au-delà du renommage.
- (−) Un scénario ou un CSV écrit avant T0.18 ne se relit plus tel quel. Il n'en existe qu'une poignée, tous dans le dépôt ou dans `runs/`.
- (−) Deux langues dans un même fichier : noms anglais, commentaires français.

## Liens
[[Conventions de code]], [[Glossaire]], [[Palier 0 - Fondations]] (T0.18 et T0.19), [[ADR-0053 Synthèses techniques et repères dans le code]].
