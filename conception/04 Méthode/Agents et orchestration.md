---
tags: [méthode, agents]
statut: validé (révisé le 2026-12-11 après l'audit)
---
# Agents et orchestration

## Idée directrice
Chaque agent a **un rôle, un contexte minimal et des interdits**. La séparation des rôles apporte la qualité : les tests ne sont pas écrits par l'implémenteur, et la revue est faite par un agent qui n'a pas vu le raisonnement de l'implémenteur. Le contexte minimal apporte l'économie : un agent ne charge que la brique sur laquelle il travaille.

## Les agents
**Alexandre** est le seul humain de la chaîne : il décide aux portes, pousse, ouvre et fusionne les PR, et dépose les fichiers de `.claude/` et `.github/`. Les **agents** sont des rôles confiés à une IA, chacun avec sa consigne et sans le contexte de la conversation. L'**orchestrateur** est la session principale : là où une règle dit « un agent », elle ne le vise pas.

| Agent | Mission | Lit | Produit | Interdit | Tenu par | Modèle |
|---|---|---|---|---|---|---|
| **Architecte** | Concevoir, tenir l'architecture, définir les interfaces | vault, interfaces publiques | notes de brique et de modèle, en-têtes d'interface, critères d'acceptation, ADR | écrire de l'implémentation | consigne seule (il peut écrire dans `src/`, où il pose les squelettes) | le plus puissant (`opus`) |
| **Chercheur** | Trouver et vérifier équations et valeurs de paramètres dans la littérature, et la documentation technique des outils (Claude Code, CMake, git, compilateurs, GitHub Actions) | publications, notes de modèle, documentation des outils | fiches de référence (équation, valeurs, source exacte) et fiches de référence d'outil | inventer une référence ; marquer « vérifié » sans source consultée | consigne ; relecture de la PR par Alexandre | le plus puissant (`opus`) |
| **Rédacteur de tests** | Traduire la spécification en tests | note de brique, en-tête d'interface, fiches de référence | tests qui compilent et échouent | lire `src/` (l'implémentation) | blocage (Claude Code) ; revue | le plus puissant (`opus`) |
| **Implémenteur** | Faire passer les tests | la brique concernée, les en-têtes publics de ses dépendances | code | modifier les tests ; toucher une autre brique | tests : blocage (Claude Code), job `integrite`, revue ; autre brique : consigne et revue | celui de la session (`inherit`) |
| **Relecteur** | Revue indépendante | spécification, tests, diff | rapport de revue (bloquant ou non) | corriger lui-même : il signale | consigne seule (Write retiré ; Edit lui reste pour sa section de la fiche) | le plus puissant (`opus`) |
| **Validateur de simulation** | Lancer et interpréter les scénarios | scénarios, métriques | rapport : verdicts, courbes, hypothèses en cas d'échec | modifier les critères pour les faire passer | après la porte : job `integrite` (les scénarios sont gelés) ; avant : consigne | celui de la session (`inherit`) |
| **Greffier** | Tenir le vault à jour | diff de la branche, notes | statuts, journal, liens | changer une décision sans ADR | consigne ; relecture de la PR par Alexandre ; tests et scénarios : job `integrite` | plus rapide (`sonnet`) |
| **Orchestrateur** | Enchaîner les étapes d'une tranche | état de la tranche | transmissions entre agents, rappels de portes | sauter une porte | consigne ; la fusion reste à Alexandre (`main` protégée) | celui de la session principale |

### Comment les interdits sont tenus
La colonne « Tenu par » distingue un **blocage** (hook qui refuse l'appel), un **job de CI**, la **revue** et la simple **consigne**. Les blocages et les listes d'outils des en-têtes ne valent que dans Claude Code : en conversation, il reste la consigne, la CI et la revue.

Trois interdits valent pour tous les agents :
- ne pas écrire dans git (index ni historique) : consigne seule ([[ADR-0042 Garde-fous et procédure après T0.3]], point 11) ;
- ne pas lancer d'autre agent : outil retiré dans l'en-tête (`disallowedTools: Agent`) ;
- ne pas pousser ni fusionner : consigne ; `main` est protégée (contrôles obligatoires, fusion par Alexandre).

Le job `integrite` ne juge que les branches de tranche : sur une branche `docs/`, il répond « sans objet ».

## L'orchestrateur
C'est la session principale (Claude). Procédure complète : `.claude/skills/tranche/SKILL.md`. Hors tranche : [[Méthode de développement]], « Travail hors tranche ».

- **Il fait** : créer la branche ; lancer les agents avec une demande autoportante ; vérifier lui-même chaque livrable ; écrire dans la fiche le commit de la porte, les « Consignes transmises » et la ligne « Porte 3 » ; passer une tranche à « terminée » ; committer, lui seul.
- **Il ne fait pas** : sauter une porte, ni la dire franchie sans réponse explicite d'Alexandre ; corriger lui-même le travail d'un agent ; transmettre au rédacteur de tests un contenu lu sous `src/` ; pousser ou fusionner dans `main`.
- **Il s'arrête et demande** : à chaque porte (en phase A, après chaque étape) ; quand l'implémenteur conteste un test ; après trois allers-retours de revue ; quand il hésite entre décision et choix de pilotage ; quand une spécification validée doit changer au-delà d'une précision ; dans Claude Code, pour implémenter une tranche à exceptions.
- **PC injoignable** : il attend, le dit, et ne contourne rien.
- **Il n'est pas bloqué** : il peut lire `src/`. La séparation des contextes repose alors sur sa discipline.
- **En conversation**, il ne lance des sous-agents qu'avec l'accord d'Alexandre, qui vaut pour la discussion où il est donné.

Plus tard, si besoin : un **profileur** (performance) et un **analyste écologique** (exploration des résultats d'expériences).

**Rapports du validateur** : `biome-headless` écrit `report.md` et `verdict.toml` ([[Applications]]). Le validateur les copie avec Bash dans `scenarios/rapports/` et les annote avec Edit. Il n'a pas besoin de Write ([[T0.12 - Scénarios et app-headless]]).

**Campagne et rapport de palier** ([[T0.13 - Acceptation du palier]]) : à la clôture d'un palier, le validateur lance `tools/campaign.py`, regarde les séries de toutes les graines et écrit `scenarios/rapports/palier-<n>.md`. La section 5 de la fiche renvoie à ce rapport.

## Économie de contexte
- `CLAUDE.md` racine **court** : règles globales, commandes de build et de test, carte des briques.
- `libs/<brique>/CLAUDE.md` : but, interface, invariants, commandes pour cette brique seule, liens vers les notes du vault.
- L'agent qui travaille sur [[flora]] charge : `CLAUDE.md` racine, celui de `flora`, la [[Modèle - Flore|note de modèle]], et les en-têtes publics de `metabolism`, `genetics`, `spatial`, `fields` et `core`. Il ne charge rien d'autre.
- Les rapports entre agents sont des **fichiers courts** (spécification, rapport de revue, rapport de simulation), pas des conversations complètes.

## Où tournent les agents
Les agents sont **définis dans le dépôt** (décision du 2026-12-09) et utilisables dans deux modes ([[ADR-0059 Pouvoirs de décision, phases et conversation par défaut]]).
- **Conversation Claude reliée au PC d'Alexandre**, le mode **par défaut** : conception, audits, décisions et production des tranches. L'orchestrateur travaille dans un clone du dépôt dans son propre environnement (aller-retour par `git bundle`), lance chaque rôle comme un sous-agent sans contexte avec le contenu de `.claude/agents/<rôle>.md` comme consigne. Dans ce mode, **les réglages des agents (outils, blocages) ne s'appliquent pas** : le relecteur et le contrôle d'intégrité de la CI les remplacent.
- **Claude Code sur le PC fixe d'Alexandre**, une fois Visual Studio, CMake, vcpkg et Python installés, **quand Alexandre le choisit**, avec `/tranche <id>`. Les blocages des agents y sont réels, une fois le dossier déclaré de confiance.

Dans tous les modes (règle 7 de `CLAUDE.md`), les fichiers sous `.claude/` et `.github/` sont préparés par les agents et déposés par Alexandre.

## Fiche de tranche
Chaque tranche a sa fiche dans `conception/07 Tranches/` (gabarit `_gabarits/Gabarit tranche.md`). Chaque agent remplit sa section : spécification, plan de tests, implémentation, revue, validation, clôture. Elle porte aussi le **commit de la porte** (tests validés), que la CI utilise pour vérifier qu'aucun test n'a changé ensuite. Les explorations ont leur propre fiche (`_gabarits/Gabarit expérience.md`).

## Ce qu'Alexandre reçoit à chaque porte
- Toujours en français. Lire le code reste facultatif : rien de ce qu'il doit valider ne se trouve seulement dans le code.
- La liste des fichiers à lire, avec leur chemin exact depuis `biome\` et, pour une note du vault, son dossier et son titre dans Obsidian.
- Une synthèse d'une page et 3 à 5 questions fermées ; à la porte 2 d'une tranche de modèle, un tableau « critère → ce que vérifie le test ».
- Dès que la tranche ajoute ou change un comportement simulé ou un algorithme, la rubrique **« Comment ça marche »** de la synthèse : pourquoi, règles avec formules et exemple chiffré, ce que le contrôle ne prouve pas, choix faits sans le lui demander, repères dans le code ([[ADR-0053 Synthèses techniques et repères dans le code]]). Exemple : [[world]], « Comment marche le monde de particules ».

## Mise en œuvre avec Claude Code
- `.claude/agents/<rôle>.md` : un fichier par agent (consigne, outils autorisés, modèle, blocages). Aucun agent ne peut lancer d'autres agents.
- `.claude/skills/tranche/SKILL.md` : la procédure de l'orchestrateur, lancée par `/tranche <id>`.
- **Blocages** (hooks `PreToolUse` dans l'en-tête des agents, script `tools/hooks/guard_paths.py`, livrés par T0.3) : l'implémenteur ne peut pas écrire dans le périmètre gelé (tests, scénarios, fichiers CMake, `tools/`, `.github/`, `.claude/`…) ni citer un fichier gelé dans une commande shell ; le rédacteur de tests ne peut pas lire `src/`, y compris par un jeton nu (`libs`), la forme `<révision>:<chemin>` ou une recherche récursive sans dossier précis (T0.14, [[ADR-0042 Garde-fous et procédure après T0.3]]) ; les chemins Windows détournés (préfixes, partages administratifs, noms courts) sont reconnus pour les deux agents. Un échec du blocage lui-même refuse l'appel. Conditions : Claude Code 2.1.295 ou plus, session interactive dans le **dossier exact du dépôt** déclaré de confiance (sinon les blocages sont ignorés sans message) ; essai à blanc à la mise en service. Heuristique pour les commandes shell : la CI reste le juge pour l'implémenteur, la revue pour le rédacteur (limites dans `tools/README.md`). Dans une tranche à exceptions (champ `porte2_exceptions` non vide), le blocage de l'implémenteur ignore ces exceptions : la procédure prévoit alors l'implémentation en mode conversation, ou une question à Alexandre (`.claude/skills/tranche/SKILL.md`, « Modes d'exécution »).
- Git : les agents travaillent sur une branche ; **seul l'orchestrateur committe** (les agents ne modifient ni l'index ni l'historique) ; **aucun agent ne pousse** vers GitHub. Alexandre pousse la branche, ouvre la PR et la fusionne. Hors tranche : [[ADR-0044 Changements de documentation hors tranche]].
- **Garde-fous vérifiés en CI, indépendamment de l'outil** (T0.3) :
  - depuis le commit de la porte, aucun fichier du périmètre gelé n'a changé (hors `porte2_exceptions`) et aucun test n'a disparu, noms comparés (`check_gate.py`, job `integrite`, [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]]) ;
  - le graphe de dépendances respecte les couches et le `src/` d'une brique reste privé (vérifié par CMake) ;
  - options flottantes et avertissements de conversion sur tout le code, graine fixe de RapidCheck et de Catch2 ;
  - formatage, inclusions et clang-tidy (`check_style.py`), et aucun réglage de formatage ou d'analyse hors de la racine (T0.14) ;
  - l'intégration Catch2 de RapidCheck est présente quand une brique a des tests (T0.14).
- Choix des modèles (colonne « Modèle », tirée de l'en-tête de `.claude/agents/<rôle>.md`) : le plus puissant pour l'architecte, le chercheur, le rédacteur de tests et le relecteur ; un modèle plus rapide peut suffire pour les tâches mécaniques (mise à jour du vault).

## Montée en puissance
| Phase | Fonctionnement | Passage à la suivante |
|---|---|---|
| **A. Manuel** | Alexandre déclenche chaque étape. On ajuste les consignes et les gabarits. T0.3 est la première tranche produite ainsi (2026-12-14) ; T0.14 en tire les ajustements des agents (PR #3 fusionnée le 2026-12-15). | après **deux tranches consécutives** bien déroulées, avec l'accord d'Alexandre |
| **B. Orchestré** | L'orchestrateur enchaîne les étapes ; Alexandre n'intervient qu'aux portes. Adoptée par Alexandre le 2026-12-15, à partir de T0.4. | critère fixé par Alexandre quand deux briques indépendantes seront à produire en même temps |
| **C. Parallèle** | Plusieurs tranches en parallèle sur des briques indépendantes (par exemple `neuro` pendant `flora`), chacune dans son worktree. | — |

**Ce que change chaque phase.** En phase A, l'orchestrateur rend compte après chaque étape et attend. En phase B, il enchaîne les étapes et s'arrête aux portes et dans les cas de la rubrique « L'orchestrateur » ; le rédacteur de tests peut alors travailler sur les réponses recommandées, que la porte confirme ou change. La phase C garde les portes et mène plusieurs tranches à la fois.

**Retour en arrière.** Alexandre revient en phase A quand il veut, sur sa seule demande ([[ADR-0059 Pouvoirs de décision, phases et conversation par défaut]]).

Un agent **expérimentateur** (balayages de paramètres, rapports d'exploration) pourra s'ajouter quand la voie d'exploration sera active.
