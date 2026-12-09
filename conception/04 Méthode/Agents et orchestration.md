---
tags: [méthode, agents]
statut: proposé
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
Décision d'Alexandre (2026-12-09) : les agents sont **définis dans le dépôt** et utilisables dans deux modes.
- **Conversation Claude reliée au PC d'Alexandre** (mode de rodage, palier 0) : l'orchestrateur travaille dans un clone du dépôt dans son propre environnement, lance chaque rôle comme un sous-agent sans contexte avec le contenu de `.claude/agents/<rôle>.md` comme consigne, et rapatrie la branche dans le dépôt local d'Alexandre.
- **Claude Code sur le PC d'Alexandre** : les mêmes fichiers sont lus directement ; la procédure se lance avec `/tranche <id>`. Il faut alors Visual Studio 2022, CMake et vcpkg en local.

Les fichiers sous `.claude/` et `.github/` ne peuvent pas être écrits par les outils distants de Claude : Alexandre les dépose lui-même.

## Fiche de tranche
Chaque tranche a sa fiche dans `conception/07 Tranches/` (gabarit `_gabarits/Gabarit tranche.md`). Chaque agent remplit sa section : spécification, plan de tests, implémentation, revue, validation, clôture. C'est le support des trois portes et la mémoire de la tranche.

## Mise en œuvre avec Claude Code
- `.claude/agents/<rôle>.md` : un fichier par agent (consigne, outils autorisés, modèle). Aucun agent ne peut lancer d'autres agents.
- `.claude/skills/tranche/SKILL.md` : la procédure de l'orchestrateur, lancée par `/tranche <id>`.
- Hooks : formatage, puis build et tests de la brique modifiée, après chaque modification.
- Git : les agents travaillent dans des branches locales et committent ; **aucun agent ne pousse** vers GitHub, c'est Alexandre qui le fait.
- **Garde-fous vérifiés en CI, indépendamment de l'outil** :
  - une PR d'implémentation ne modifie aucun fichier sous `tests/` ;
  - le graphe de dépendances respecte les couches (script dans `tools/`) ;
  - formatage et clang-tidy.
- Choix des modèles : le plus puissant pour l'architecte, le chercheur et le relecteur ; un modèle plus rapide peut suffire pour les tâches mécaniques (mise à jour du vault, corrections de formatage).

## Montée en puissance
| Phase | Paliers | Fonctionnement |
|---|---|---|
| **A. Manuel** | 0 et 1 | Alexandre appelle chaque agent à tour de rôle. On ajuste les prompts et les gabarits. |
| **B. Orchestré** | 2 à 4 | L'orchestrateur enchaîne les étapes ; Alexandre n'intervient qu'aux portes. |
| **C. Parallèle** | 4 et suivants | Plusieurs tranches en parallèle sur des briques indépendantes (par exemple `neuro` pendant `flora`), chacune dans son worktree. |

Passer à la phase suivante quand la précédente produit des tranches propres sans retouche humaine significative.
