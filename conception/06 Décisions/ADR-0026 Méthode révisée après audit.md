---
tags: [adr]
statut: acceptée
date: 2026-12-11
---
# ADR-0026 Méthode révisée après audit

Complète [[ADR-0008 Tests écrits avant le code par un agent distinct]] et [[ADR-0009 Dépôt GitHub et licence MIT]]. Issue de l'[[Audit 2026-12-10]] (constats A9, A10, A11, A14, A23) et des décisions d'Alexandre (Q6, Q9, Q11).

> [!warning] Modifiée depuis
> Les garde-fous des § 2 et 3 ont été précisés par [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]] (périmètre gelé, exceptions déclarées à la porte, tests comparés par leur nom et non plus comptés) et par [[ADR-0042 Garde-fous et procédure après T0.3]] (blocages élargis). Les règles en vigueur sont dans [[Méthode de développement]] et [[Agents et orchestration]]. Complétée par [[ADR-0044 Changements de documentation hors tranche]] (documentation hors tranche). Modifiée par [[ADR-0053 Synthèses techniques et repères dans le code]] : « Alexandre n'a jamais à lire de C++ » veut dire que lire le code reste facultatif, et non qu'on lui cache la technique. Le § 6 (modes d'exécution) est remplacé par [[ADR-0059 Pouvoirs de décision, phases et conversation par défaut]] : la conversation est le mode par défaut.

## Contexte
L'audit montre que trois portes sur chaque tranche pèseraient des centaines d'heures sur le temps libre d'Alexandre (1 à 2 h par jour), au risque de devenir des validations de façade ; que les interdits des agents n'étaient que des consignes ; que la CI ne voyait ni les branches ni les tags ; et qu'aucune place n'était faite à l'exploration.

## Décision
**1. La cérémonie dépend de la nature de la tranche.**
| Nature | Portes | Ce qu'Alexandre reçoit |
|---|---|---|
| Outillage, fondations | **Une porte avant l'implémentation** (spécification et tests ensemble), puis fusion de la PR quand la CI est verte | une page en français avec 3 à 5 questions fermées |
| Modèle (flore, cerveau, faune…) | **Trois portes** | porte 1 : une page de synthèse ; porte 2 : un tableau en français « critère → ce que vérifie le test » ; porte 3 : un résumé de cinq lignes |
| Exploration | **Aucune porte pendant le travail**, une décision à la fin (adopter ou abandonner) | une fiche d'expérience |

Alexandre n'a jamais à lire de C++.

**2. Une PR GitHub par tranche.**
- Les agents travaillent sur une branche ; **Alexandre la pousse** et ouvre la PR.
- `main` est protégée : CI obligatoire (Linux et Windows), fusion par Alexandre seulement. **La fusion de la PR est la porte 3.**
- Le commit validé à la porte 2 est inscrit dans la fiche de tranche (versionnée). Un job de CI échoue si un test, un critère de scénario ou l'enregistrement des tests a changé depuis ce commit, ou si le nombre de tests découverts diminue (tranche T0.3).

**3. Des garde-fous réels.** Les définitions d'agents reçoivent des blocages (hooks `PreToolUse`) livrés par T0.3 : l'implémenteur ne peut pas modifier `tests/`, `scenarios/`, les fichiers CMake ; le rédacteur ne peut pas lire `src/`. Ces blocages ne s'appliquent que dans Claude Code, une fois le dossier déclaré de confiance ; en conversation, le relecteur et le job de CI les remplacent.

**4. Une voie d'exploration** à côté de la voie de production : dossier `sandbox/` (prototypes, carnets Python), fiches d'expérience dans `conception/10 Expériences/`, paramètres versionnés. Un modèle passe en tranche de production quand son comportement est compris ; les seuils d'acceptation se fixent **après** l'exploration.

**5. Les tests de simulation en trois étages** : un scénario de fumée de moins de 10 minutes à chaque PR ; une campagne nocturne sur le PC fixe d'Alexandre, lancée par un script local ; l'acceptation d'un palier comme campagne hors CI, avec un rapport versionné. Pas de runner GitHub auto-hébergé : sur un dépôt public, du code proposé par n'importe qui pourrait s'y exécuter.

**6. Les modes d'exécution.** La conversation sert à la conception, aux audits, aux décisions et au rodage du palier 0. Claude Code, sur le PC fixe d'Alexandre une fois les outils de compilation installés, sert à produire les tranches.

**7. Des statuts d'ADR plus précis** : « proposée », « acceptée », « acceptée sous réserve de mesure » (avec le critère de confirmation écrit dans l'ADR), « remplacée ».

**8. Phase B** (enchaînement automatique entre les portes) dès que deux tranches consécutives se sont bien déroulées en phase A.

## Conséquences
- (+) Le temps d'Alexandre va aux décisions, pas aux détails ; les règles sont vérifiées par la machine.
- (−) Deux ou trois clics par tranche sur GitHub ; une protection de branche à configurer une fois.
