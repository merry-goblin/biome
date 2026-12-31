---
tags: [méthode]
statut: validé (révisé le 2026-12-11 après l'audit)
---
# Méthode de développement

Voir aussi [[ADR-0008 Tests écrits avant le code par un agent distinct]] et [[ADR-0026 Méthode révisée après audit]].

## Principes
1. **Spécifier, tester, puis coder.** Pas de code de production sans spécification validée et sans tests écrits au préalable.
2. **Celui qui code n'écrit pas les tests.** Un agent qui écrit le code et ses tests a tendance à écrire des tests qui confirment son code plutôt que la spécification. Les rôles sont séparés : voir [[Agents et orchestration]].
3. **Deux questions distinctes** : le code est-il correct ? la simulation est-elle réussie ? Elles ont des familles de tests différentes : voir [[Stratégie de tests]].
4. **Des briques indépendantes**, dépendances en graphe acyclique, chacune tenant dans le contexte d'un agent. Voir [[Catalogue des briques]].
5. **Le déterminisme est obligatoire** sur une même machine : même graine aléatoire et même scénario donnent le même résultat, quel que soit le nombre de threads ([[ADR-0025 Déterminisme sur une même plateforme]]).
6. **Des petites tranches.** Une tranche est une capacité testable, livrée dans une PR courte.
7. **Une cérémonie proportionnée au risque.** Le temps d'Alexandre va aux décisions, pas aux détails. Lire le code reste facultatif pour lui ; les formules, les valeurs et les choix des agents, eux, lui sont montrés ([[ADR-0053 Synthèses techniques et repères dans le code]]).
8. **Explorer avant de construire.** Ce qui est incertain passe d'abord par la voie d'exploration ; les seuils d'acceptation se fixent après.
9. **Le vault fait partie du produit.** Il est mis à jour à chaque fusion, et toute décision donne lieu à un ADR ; un choix de pilotage est consigné dans le journal et la note du palier (définitions au [[Glossaire]], [[ADR-0044 Changements de documentation hors tranche]]).

## Quelle note fait foi
| Pour savoir… | La source |
|---|---|
| ce qui est décidé, et pourquoi | les ADR acceptés ; un ADR complété ou modifié porte en tête un encadré qui renvoie au suivant |
| comment on travaille | cette note, [[Agents et orchestration]], `CLAUDE.md`, les consignes d'agents et la procédure `tranche` : ils appliquent les ADR |
| quels fichiers sont gelés après la porte | `tools/check_gate.py`, seul endroit où la liste est définie ([[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]]) |
| l'état d'une tranche | la note de son palier ; pour la fusion, l'historique de `main` sur GitHub ([[ADR-0044 Changements de documentation hors tranche]], point 7) |
| la spécification d'une tranche, son commit de la porte, ses exceptions et ses consignes | sa fiche (`07 Tranches`) |
| comment marche une simulation | la note de la brique ou du modèle, tenue à jour après la tranche ([[ADR-0053 Synthèses techniques et repères dans le code]]) |

Le [[Journal de conception]], les audits et les fiches des tranches closes racontent ce qui s'est passé : ils ne fixent pas la règle en vigueur.

**En cas de divergence** : un texte qui contredit un ADR accepté est corrigé par une branche `docs/`. Pour toute autre contradiction, ou si la conception est muette, demander à Alexandre plutôt que deviner.

## Qui propose, qui décide
| Sujet | Propose ou écrit | Décide ou valide | Trace |
|---|---|---|---|
| Décision (règle durable) | architecte ou orchestrateur, ADR « proposée » | Alexandre | ADR, [[Décisions]] |
| Spécification, critères et nature d'une tranche | architecte, d'après la note du palier | Alexandre, à la porte | fiche |
| Précision d'une spécification validée | architecte ou orchestrateur | notée, vue par Alexandre à la fusion ([[ADR-0059 Pouvoirs de décision, phases et conversation par défaut]]) | fiche, écarts |
| Autre changement d'une spécification validée | architecte ou orchestrateur | Alexandre, avant de continuer | fiche |
| Test à corriger après la porte | rédacteur de tests | Alexandre, nouvelle porte | `porte2_commit` |
| Exceptions au périmètre gelé | architecte | Alexandre, à la porte ; la liste ne s'allonge plus | `porte2_exceptions` |
| Destinations de la dette | greffier ou orchestrateur | Alexandre (porte 3) | journal, note du palier |
| Tranche « livrée », puis « terminée » | greffier, puis orchestrateur | Alexandre, en fusionnant la PR | fiche, note du palier, journal |
| Ordre des tranches, passage de phase | Claude propose | Alexandre (choix de pilotage) | journal, note du palier |
| Palier terminé | rapport de campagne du palier | Alexandre, qui le déclare | journal, note du palier |

## Natures de tranche et portes
| Nature | Exemples | Portes | Ce qu'Alexandre reçoit |
|---|---|---|---|
| **Outillage** | dépôt, CI, agents | une porte avant l'implémentation, puis fusion de la PR | une page en français, 3 à 5 questions fermées |
| **Fondations** | `core`, `spatial`, `sched` | une porte « spécification et tests » avant l'implémentation, puis fusion de la PR quand la CI est verte | une page en français, 3 à 5 questions fermées |
| **Modèle** | flore, cerveau, faune, interactions | trois portes | porte 1 : une page de synthèse ; porte 2 : un tableau en français « critère → ce que vérifie le test » ; porte 3 : un résumé de cinq lignes et la fusion de la PR |
| **Exploration** | mesure de coût, prototype, calibrage | aucune pendant le travail ; une décision à la fin | une fiche d'expérience : hypothèse, protocole, résultat, proposition |

## Cycle d'une tranche de modèle
```mermaid
flowchart TD
  A[1. Spécification<br/>architecte] --> P1{Porte 1<br/>synthèse validée}
  P1 --> B[2. Tests rouges<br/>rédacteur de tests]
  B --> P2{Porte 2<br/>tableau des tests validé}
  P2 --> C[3. Implémentation<br/>implémenteur]
  C --> D[4. Revue à contexte vierge<br/>relecteur]
  D -->|corrections| C
  D --> E[5. Validation simulation<br/>validateur, si comportement]
  E -->|écart| C
  E --> F[6. Mise à jour du vault<br/>greffier]
  F --> P3{Porte 3<br/>fusion de la PR par Alexandre}
```
Pour l'outillage et les fondations, les portes 1 et 2 sont regroupées en une seule, avant l'implémentation. Dans toutes les natures, la page de synthèse est suivie de « Comment ça marche » dès que la tranche touche à un comportement simulé ou à un algorithme.

1. **Spécification** (architecte) : note de brique ou de modèle, interface publique (en-têtes et squelettes qui lèvent « non implémenté »), critères d'acceptation, synthèse en français avec sa rubrique « Comment ça marche » ([[ADR-0053 Synthèses techniques et repères dans le code]]).
2. **Porte 1** : Alexandre valide la synthèse.
3. **Tests** (rédacteur de tests) : unitaires, propriétés, fidélité, et scénario s'il s'agit d'un palier. Ils compilent et **échouent**. Le rédacteur produit le tableau en français.
4. **Porte 2** : Alexandre valide le tableau ; le commit des tests est inscrit dans la fiche de tranche.
5. **Implémentation** (implémenteur) : fait passer les tests **sans les modifier**.
6. **Revue** (relecteur à contexte vierge). Boucle avec l'implémenteur, trois allers-retours au plus avant de remonter à Alexandre.
7. **Validation de la simulation** (validateur), si la tranche change un comportement.
8. **Clôture** (greffier) : statuts, journal, ADR.
9. **Porte 3** : Alexandre pousse la branche, la CI tourne sur la PR, il la fusionne.

## La voie d'exploration
- Dossier `sandbox/` : prototypes C++, carnets Python (par exemple Brian2 pour le neuro). Pas de cérémonie, pas d'exigence de qualité de production.
- Chaque exploration a une **fiche d'expérience** dans [[Expériences]] : hypothèse, protocole, résultat, décision.
- Un modèle passe en tranche de production quand son comportement est compris. Les enseignements et les seuils trouvés alimentent la spécification.
- Le **réglage de paramètres** n'est pas du code : les jeux de paramètres sont des données versionnées, validées par les tests de scénario.

## Si un test est faux
L'implémenteur ne le corrige pas. Il le signale ; la correction repasse par le rédacteur de tests et la porte 2, et le nouveau commit de la porte est inscrit dans la fiche. Quand c'est possible, la correction est faite sur l'ancien commit de la porte, avant l'implémentation, et l'implémentation est rejouée par-dessus : le contrôle automatique couvre alors toute l'implémentation ; sinon le relecteur contrôle à la main les changements antérieurs à la nouvelle porte ([[ADR-0042 Garde-fous et procédure après T0.3]], décision 9).

## Échanges avec les agents et avec Alexandre
- **Réponses anticipées** : Alexandre peut répondre aux questions fermées avant la rédaction des tests ; ses réponses sont notées dans la fiche, n'ont pas valeur de porte et sont confirmées à la porte.
- **Consignes écrites** : toute consigne transmise à un agent après la spécification est d'abord écrite dans la fiche (rubrique « Consignes transmises »), puis transmise par renvoi ; le relecteur vérifie que les consignes citées y figurent.
- **Git** : aucun agent ne modifie l'index ni l'historique ; seul l'orchestrateur committe.
- **Clôture** : chaque élément de la « Dette identifiée » a une destination (une tranche, un ADR ou « sans suite »).
- Détail dans [[ADR-0042 Garde-fous et procédure après T0.3]].

## Après la porte : le périmètre gelé
[[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]], vérifié par `tools/check_gate.py` (job `integrite` de la CI, relecteur) :
- Depuis le commit de la porte, aucun fichier gelé ne change : tests et benchmarks, scénarios (sauf rapports), `tools/`, `cmake/`, fichiers CMake, presets, `vcpkg*.json`, réglages de formatage et d'analyse, `.github/`, `.claude/`. Le contrôle compare l'état de la porte à celui de la tête de branche : un fichier modifié puis restauré à l'identique passe.
- Une tranche, quelle que soit sa nature, dont le travail porte sur des fichiers gelés les déclare un par un à la porte (`porte2_exceptions` dans la fiche) ; la liste ne s'allonge plus ensuite. Un test n'est jamais une exception.
- Aucun test présent à la porte ne disparaît : la CI compile le commit de la porte et la tête, et compare les **noms** des tests.
- On ne fusionne pas `main` dans la branche après la porte (sinon nouvelle porte, avec l'accord d'Alexandre).

### Comment `integrite` reconnaît une branche de tranche
Reporté de [[T1.1 - Outils, dette et CI]] ([[ADR-0053 Synthèses techniques et repères dans le code]]). Motif exact d'une branche de tranche : `tools/README.md`, « `check_gate.py` ».

- **Pourquoi** : sur une PR, le job `integrite` demande à `check_gate.py` le commit de la porte. Aucune réponse veut dire « pas une branche de tranche » : le job saute ses contrôles et finit vert. Un nom vide donnerait la même réponse : une variable mal nommée dans `ci.yml` suffirait à éteindre le contrôle sans que rien ne se voie.
- **Règle** : un `--branch` vide, ou fait de blancs, est une erreur d'usage : une ligne `ERREUR …`, rien sur la sortie standard, code 2. L'étape s'arrête, le job est rouge. Sans `--branch`, la branche courante sert.

| Nom reçu par l'étape | Réponse |
|---|---|
| absent ou vide | `ERREUR`, rouge |
| `docs/x`, `main` | `SANS OBJET`, vert |
| `tranche/T0.19-noms-outils` | commit de la porte, contrôles faits |
| `refs/pull/20/merge`, `tranche/T1.1` | `SANS OBJET`, vert : **ce défaut n'est pas vu** |

- **Ce que cela ne prouve pas** : la dernière ligne du tableau. L'étape a été rejouée sous Linux avec `bash -e`, pas sur GitHub avec un nom vide.
- **Choix** : des blancs seuls comptent comme un nom vide, git n'admettant pas un tel nom. Le refus est dans `check_gate.py` seul, pas dans `ci.yml`.

| Quoi | Fichier | Fonction |
|---|---|---|
| l'appel fait par `integrite` | `.github/workflows/ci.yml` | étape « Commit de la porte » |
| le refus du nom vide | `tools/check_gate.py` | `_gate_command`, `elif not branch.strip()` |
| la ligne `ERREUR` et le code 2 | `tools/check_gate.py` | `main`, `except ConfigurationError` |
| le motif d'une branche de tranche | `tools/check_gate.py` | `slice_id` (`slice_id("")` rend `None`) |
| les tests | `tools/tests/test_porte_fichiers.py` | `test_C4_T11_nom_de_branche_vide`, `test_C4_T11_branche_nommee_hors_tranche` |

## Definition of Done d'une tranche
- [ ] Fiche de tranche complète et liée
- [ ] Tests écrits avant le code, tous verts
- [ ] Aucun fichier gelé modifié depuis le commit de la porte, hors `porte2_exceptions` déclarées à la porte, et aucun test disparu (`check_gate.py`, vérifié en CI par le job `integrite`)
- [ ] Sanitizers, avertissements (conversion comprise), formatage, inclusions et clang-tidy sans erreur (CI)
- [ ] Budgets de performance respectés
- [ ] Déterminisme vérifié (hash d'état, 1 contre N threads)
- [ ] Revue faite par un agent distinct de l'implémenteur
- [ ] Vault et journal mis à jour
- [ ] PR fusionnée par Alexandre

## Definition of Done d'un palier
Les phénomènes attendus sont observés ([[ADR-0028 Réalisme jugé sur des phénomènes observables]]) et les critères d'acceptation passent dans une campagne d'acceptation, avec un rapport versionné. Le palier est ensuite terminé quand Alexandre le déclare (à partir du palier 1, [[ADR-0059 Pouvoirs de décision, phases et conversation par défaut]]).

## Gestion de configuration
- Git sur **GitHub** ([[ADR-0009 Dépôt GitHub et licence MIT]]) ; `main` **protégée** : contrôles obligatoires `linux (asan)`, `linux (tsan)`, `linux (release)`, `windows`, `style` et `integrite` (réglés à la main par Alexandre), fusion par Alexandre seulement.
- Une branche et une PR par tranche. Claude crée la branche et committe ; **Alexandre pousse** la branche, ouvre la PR et la fusionne.
- Hors tranche, une correction de documentation passe par une branche `docs/<nom>`, une PR et une entrée de journal ; elle ne change jamais une décision sans ADR ([[ADR-0044 Changements de documentation hors tranche]], pas à pas dans « Travail hors tranche » ci-dessous).
- Commits conventionnels en français (`feat(flora): …`, `test(neuro): …`, `docs(conception): …`), au nom d'Alexandre avec son adresse `noreply` GitHub.
- CI sur deux cibles : **Linux/Clang** (sanitizers complets) et **Windows/MSVC** (la plateforme d'Alexandre), ce dernier en Release puis en Debug (T0.15, [[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]]).

## Travail hors tranche
Règles : [[ADR-0044 Changements de documentation hors tranche]]. Pas à pas :
1. **Qui.** La session principale (Claude), qui tient le rôle d'orchestrateur : elle seule committe. Elle peut confier une vérification à un agent existant, dans les limites de sa définition ; aucun agent ne committe ni ne pousse.
2. **Partir de `main` à jour** : `git fetch origin`, `main` avancé sur `origin/main`, puis `git switch -c docs/<nom>` (ADR-0044, point 6).
3. **Porte 3 en retard** : si une tranche a été fusionnée sans que sa porte 3 soit inscrite, l'inscrire d'abord (point 7).
4. **Corriger** seulement les fichiers permis (points 3 et 4). Pendant une tranche ouverte, ne toucher ni sa fiche ni sa rubrique dans la note du palier (point 8).
5. **S'arrêter** devant une décision : sans ADR décidé par Alexandre, ne rien changer et lui demander (point 5). Un ADR accepté ne se réécrit pas (point 9).
6. **Fichiers de `.claude/`** : préparés par la session, déposés par Alexandre ; leurs empreintes SHA-256 sont vérifiées avant le commit (`.claude/skills/tranche/SKILL.md`, « Modes d'exécution »). Avant ce commit, et avant tout commit qui touche `CLAUDE.md` ou le gabarit de tranche, lancer `python tools/tests/test_agents.py` et `python tools/tests/test_agents_textes.py` : ces tests vérifient l'en-tête des agents et des expressions obligatoires de ces textes, et la CI les relance.
7. **Clore** : une entrée datée au [[Journal de conception]], un commit `docs(conception): …` au nom d'Alexandre. Alexandre pousse la branche et ouvre la PR, qui attend les six contrôles obligatoires ; il la fusionne.
