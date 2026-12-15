---
tags: [adr]
statut: acceptée
date: 2026-12-15
---
# ADR-0042 Garde-fous et procédure après T0.3

Complète [[ADR-0026 Méthode révisée après audit]] et [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]]. Issue de la spécification de [[T0.14 - Ajustements des agents]], qui intègre les leçons de [[T0.3 - Garde-fous]], première tranche produite par les agents.

> [!note] Statut
> Proposée le 2026-12-14 avec la spécification de T0.14, acceptée le 2026-12-15 à la clôture de T0.14. La partie A reprend des décisions déjà validées par Alexandre à la porte de T0.3 (2026-12-14) mais restées sans ADR ; la partie B correspond aux questions Q1 à Q5 de la fiche, réponses anticipées d'Alexandre du 2026-12-14 (toutes selon les recommandations de l'architecte), confirmées à la porte du 2026-12-14.
> Suivi : commit de la porte de T0.14 `22311b2772dee6e3a6dfd2d59520933918c8a33d` ; implémentation dans `tools/hooks/garde_chemins.py`, `tools/verifier_style.py`, `cmake/AlifeBrick.cmake` et les définitions sous `.claude/`.

## Contexte
T0.3 a livré les garde-fous (contrôle de la porte, blocages des agents, style) et a été produite de bout en bout par les agents, en phase A, en mode conversation. Son déroulement et ses deux revues ont fait apparaître :
- des décisions prises à la porte de T0.3 sans ADR (prérequis Python, traitement de PowerShell et de Monitor, refus en cas de panne du blocage, ajustements des agents reportés) ;
- des limites des blocages du rédacteur de tests : des commandes courantes atteignent les sources privées sans refus (recherche récursive sur `libs` ou sur le dépôt, `git grep`, `git show <révision>:libs/…/src/…`), alors qu'aucune CI ne rattrape une lecture ;
- des formes de chemin Windows que le blocage ne reconnaît pas (préfixe `\\?\`, partage administratif `\\localhost\c$`, noms courts `BIOME~1`), et un refus gênant (`python -B <script>` refusé à l'implémenteur) ;
- des réglages de formatage et d'analyse de sous-dossier (`libs/core/.clang-tidy`) qui peuvent désactiver une vérification sans être gelés ni signalés ;
- des trous de procédure : fichiers de tests mal formatés découverts après la porte, commit de la porte refait après le commit d'implémentation, consignes transmises à un agent écrites nulle part, réponses d'Alexandre données avant les tests sans cadre, particularités du mode conversation, formulation de l'essai à blanc, suivi de l'avancement difficile en phase A.

## Décision

**A. Décisions de T0.3, validées à sa porte et consignées ici**
1. **Python 3.10 ou plus** est nécessaire pour configurer le projet avec ses tests (`BIOME_BUILD_TESTS`) : les tests des garde-fous se lancent avec tous les autres par la même commande, et le contrôle « aucun test disparu » les couvre.
2. **PowerShell est traité comme Bash** par les blocages des agents (même champ de commande, mêmes jetons).
3. **Monitor est toujours refusé** à l'implémenteur et au rédacteur de tests (son champ de commande n'est pas documenté).
4. **Une panne du blocage refuse l'action** : le script sort avec le code 2 dans tous ses cas d'erreur, et l'en-tête de l'agent déclare `onFailure: block` pour le cas où Python ne démarre pas.
5. **Les ajustements des agents passent par une PR séparée** de la tranche qui les révèle : c'est la tranche T0.14.

**B. Décisions nouvelles (T0.14)**
6. **Blocages du rédacteur élargis** (Q1) : dans une commande, chaque jeton est examiné comme un chemin, la partie qui suit un `:` aussi (forme `<révision>:<chemin>` de git), et une recherche récursive sans dossier explicite est jugée sur le dossier courant. Quelques refus en trop sont acceptés (un motif de recherche égal à `libs`, un dossier écrit sans `/`) ; l'agent les évite en écrivant le dossier visé avec un `/`.
7. **Formes de chemin Windows par refus par défaut** (Q2) : les préfixes `\\?\` et `\\.\` sont retirés ; un partage administratif `\\<hôte>\<lettre>$\…` est lu comme le lecteur local, quel que soit l'hôte ; un nom court peut correspondre à un segment de la racine qu'il abrège plausiblement, et un chemin du dépôt qui contient un nom court est refusé aux deux agents. Le blocage reste textuel, sans lecture du disque.
8. **Réglages de formatage et d'analyse à la racine seulement** (Q3) : un fichier `.clang-format`, `.clang-tidy` (ou `_clang-format`, `_clang-tidy`) suivi hors de la racine et hors de `sandbox/` fait échouer le contrôle de format de la CI. L'ADR-0041 n'est pas modifiée : le périmètre gelé reste celui qu'elle définit.
9. **Test corrigé après la porte** (Q4) : la correction est faite sur le commit de la porte, avant l'implémentation ; les commits d'implémentation déjà faits sont rejoués par-dessus, et le nouveau commit de la porte est réinscrit dans la fiche avec l'accord d'Alexandre (ADR-0041, § 4). Le commit de la porte reste ainsi un ancêtre de toute l'implémentation, que le contrôle automatique couvre entièrement. Si ce n'est pas possible, le relecteur contrôle à la main les changements antérieurs à la nouvelle porte.
10. **Réponses anticipées et consignes écrites** (Q5) : Alexandre peut répondre aux questions fermées de l'architecte avant la rédaction des tests ; ses réponses sont notées dans la fiche, n'ont pas valeur de porte et sont confirmées à la porte. Toute consigne transmise à un agent après la spécification est d'abord écrite dans la fiche (rubrique « Consignes transmises »), puis transmise par renvoi.
11. **Les agents ne modifient ni l'index ni l'historique git** : seul l'orchestrateur committe (règle écrite dans les définitions d'agents, non bloquée par un hook).
12. **Le chercheur couvre aussi la documentation technique des outils** (Claude Code, CMake, git, compilateurs, GitHub Actions), sous forme de fiches de référence d'outil, sur le modèle de [[Hooks de Claude Code]].

## Conséquences
- (+) Les lectures accidentelles des sources privées par le rédacteur les plus courantes sont refusées, alors qu'aucune CI ne les détecterait.
- (+) Le contrôle de la porte couvre de nouveau toute l'implémentation quand un test est corrigé après la porte.
- (+) Les échanges avec Alexandre et entre agents laissent une trace dans la fiche, que la revue et la clôture peuvent vérifier.
- (−) Refus en trop pour le rédacteur (motifs de recherche, dossiers écrits sans `/`) et pour un chemin Windows contenant un nom court ; contournement simple, indiqué dans le message de refus et dans la définition de l'agent.
- (−) Rejouer l'implémentation sur une porte refaite change les hashes des commits ; si la branche était déjà poussée, Alexandre la repousse.
- Les blocages restent une heuristique : globs non protégés, variables, changements de dossier dans la commande, motif de recherche qui contient `/` ; la CI reste le juge pour l'implémenteur, et la revue pour le rédacteur.

## Liens
[[ADR-0026 Méthode révisée après audit]] · [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]] · [[T0.3 - Garde-fous]] · [[T0.14 - Ajustements des agents]] · [[Hooks de Claude Code]]
