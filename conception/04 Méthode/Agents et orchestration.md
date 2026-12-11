---
tags: [méthode, agents]
statut: validé (révisé le 2026-12-11 après l'audit)
---
# Agents et orchestration

## Idée directrice
Chaque agent a **un rôle, un contexte minimal et des interdits**. La séparation des rôles apporte la qualité : les tests ne sont pas écrits par l'implémenteur, et la revue est faite par un agent qui n'a pas vu le raisonnement de l'implémenteur. Le contexte minimal apporte l'économie : un agent ne charge que la brique sur laquelle il travaille.

## Les agents
| Agent | Mission | Lit | Produit | Interdit |
|---|---|---|---|---|
| **Architecte** | Concevoir, tenir l'architecture, définir les interfaces | vault, interfaces publiques | notes de brique et de modèle, en-têtes d'interface, critères d'acceptation, ADR | écrire de l'implémentation |
| **Chercheur** | Trouver et vérifier équations et valeurs de paramètres dans la littérature | publications, notes de modèle | fiches de référence (équation, valeurs, source exacte) | inventer une référence ; marquer « vérifié » sans source consultée |
| **Rédacteur de tests** | Traduire la spécification en tests | note de brique, en-tête d'interface, fiches de référence | tests qui compilent et échouent | lire `src/` (l'implémentation) |
| **Implémenteur** | Faire passer les tests | la brique concernée, les en-têtes publics de ses dépendances | code | modifier les tests ; toucher une autre brique |
| **Relecteur** | Revue indépendante | spécification, tests, diff | rapport de revue (bloquant ou non) | corriger lui-même : il signale |
| **Validateur de simulation** | Lancer et interpréter les scénarios | scénarios, métriques | rapport : verdicts, courbes, hypothèses en cas d'échec | modifier les critères pour les faire passer |
| **Greffier** | Tenir le vault à jour | diff fusionné, notes | statuts, journal, liens | changer une décision sans ADR |
| **Orchestrateur** | Enchaîner les étapes d'une tranche | état de la tranche | transmissions entre agents, rappels de portes | sauter une porte |

Plus tard, si besoin : un **profileur** (performance) et un **analyste écologique** (exploration des résultats d'expériences).

## Économie de contexte
- `CLAUDE.md` racine **court** : règles globales, commandes de build et de test, carte des briques.
- `libs/<brique>/CLAUDE.md` : but, interface, invariants, commandes pour cette brique seule, liens vers les notes du vault.
- L'agent qui travaille sur [[flora]] charge : `CLAUDE.md` racine, celui de `flora`, la [[Modèle - Flore|note de modèle]], et les en-têtes publics de `metabolism`, `genetics`, `spatial`, `fields` et `core`. Il ne charge rien d'autre.
- Les rapports entre agents sont des **fichiers courts** (spécification, rapport de revue, rapport de simulation), pas des conversations complètes.

## Où tournent les agents
Décision d'Alexandre (2026-12-09), précisée le 2026-12-11 ([[ADR-0026 Méthode révisée après audit]]) : les agents sont **définis dans le dépôt** et utilisables dans deux modes, aux rôles distincts.
- **Conversation Claude reliée au PC d'Alexandre** : conception, audits, décisions, et **rodage du palier 0**. L'orchestrateur travaille dans un clone du dépôt dans son propre environnement (aller-retour par `git bundle`), lance chaque rôle comme un sous-agent sans contexte avec le contenu de `.claude/agents/<rôle>.md` comme consigne. Dans ce mode, **les réglages des agents (outils, blocages) ne s'appliquent pas** : le relecteur et le contrôle d'intégrité de la CI les remplacent.
- **Claude Code sur le PC fixe d'Alexandre**, une fois Visual Studio 2022, CMake, vcpkg et Python installés : **production des tranches**, avec `/tranche <id>`. Les blocages des agents y sont réels, une fois le dossier déclaré de confiance.

Les fichiers sous `.claude/` et `.github/` ne peuvent pas être écrits par les outils distants de Claude : Alexandre les dépose lui-même.

## Fiche de tranche
Chaque tranche a sa fiche dans `conception/07 Tranches/` (gabarit `_gabarits/Gabarit tranche.md`). Chaque agent remplit sa section : spécification, plan de tests, implémentation, revue, validation, clôture. Elle porte aussi le **commit de la porte** (tests validés), que la CI utilise pour vérifier qu'aucun test n'a changé ensuite. Les explorations ont leur propre fiche (`_gabarits/Gabarit expérience.md`).

## Ce qu'Alexandre reçoit à chaque porte
- Toujours en français, jamais de C++ à lire.
- La liste des fichiers à lire, avec leur chemin exact depuis `biome\` et, pour une note du vault, son dossier et son titre dans Obsidian.
- Une synthèse d'une page et 3 à 5 questions fermées ; à la porte 2 d'une tranche de modèle, un tableau « critère → ce que vérifie le test ».

## Mise en œuvre avec Claude Code
- `.claude/agents/<rôle>.md` : un fichier par agent (consigne, outils autorisés, modèle, blocages). Aucun agent ne peut lancer d'autres agents.
- `.claude/skills/tranche/SKILL.md` : la procédure de l'orchestrateur, lancée par `/tranche <id>`.
- **Blocages** (hooks `PreToolUse`, livrés par T0.3) : l'implémenteur ne peut pas modifier `tests/`, `scenarios/` ni les fichiers CMake ; le rédacteur de tests ne peut pas lire `src/`.
- Git : les agents travaillent sur une branche et committent ; **aucun agent ne pousse** vers GitHub. Alexandre pousse la branche, ouvre la PR et la fusionne.
- **Garde-fous vérifiés en CI, indépendamment de l'outil** (T0.3) :
  - depuis le commit de la porte, aucun test, critère de scénario, fichier CMake ni `vcpkg.json` n'a changé, et le nombre de tests découverts n'a pas diminué ;
  - le graphe de dépendances respecte les couches (vérifié par CMake) ;
  - formatage et clang-tidy.
- Choix des modèles : le plus puissant pour l'architecte, le chercheur, le rédacteur de tests et le relecteur ; un modèle plus rapide peut suffire pour les tâches mécaniques (mise à jour du vault).

## Montée en puissance
| Phase | Fonctionnement | Passage à la suivante |
|---|---|---|
| **A. Manuel** | Alexandre déclenche chaque étape. On ajuste les consignes et les gabarits. | après **deux tranches consécutives** bien déroulées |
| **B. Orchestré** | L'orchestrateur enchaîne les étapes ; Alexandre n'intervient qu'aux portes. | quand les tranches arrivent propres sans retouche significative |
| **C. Parallèle** | Plusieurs tranches en parallèle sur des briques indépendantes (par exemple `neuro` pendant `flora`), chacune dans son worktree. | — |

Un agent **expérimentateur** (balayages de paramètres, rapports d'exploration) pourra s'ajouter quand la voie d'exploration sera active.
