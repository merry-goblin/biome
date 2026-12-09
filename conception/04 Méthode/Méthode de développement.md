---
tags: [méthode]
statut: proposé
---
# Méthode de développement

## Principes
1. **Spécifier, tester, puis coder.** Pas une ligne de code sans note de conception validée et sans tests écrits au préalable.
2. **Celui qui code n'écrit pas les tests.** Un agent qui écrit le code et ses tests a tendance à écrire des tests qui confirment son code plutôt que la spécification. Les rôles sont séparés : voir [[Agents et orchestration]].
3. **Deux questions distinctes** : le code est-il correct ? la simulation est-elle réussie ? Elles ont des familles de tests différentes : voir [[Stratégie de tests]].
4. **Des briques indépendantes**, dépendances en graphe acyclique, chacune tenant dans le contexte d'un agent. Voir [[Catalogue des briques]].
5. **Le déterminisme est obligatoire.** Même graine aléatoire et même scénario donnent le même résultat, quel que soit le nombre de threads. Sans cela, on n'a ni tests de simulation fiables ni débogage possible.
6. **Des petites tranches.** Une tranche est une capacité testable, livrée dans une PR courte.
7. **L'humain valide aux portes, pas à chaque ligne** : la spécification, le plan de tests, la fusion. C'est là que le temps humain a le plus d'effet.
8. **Le vault fait partie du produit.** Il est mis à jour à chaque fusion, et toute décision donne lieu à un ADR.

## Cycle de vie d'une tranche
```mermaid
flowchart TD
  A[1. Spécification<br/>architecte] --> P1{Porte 1<br/>Alexandre valide la spec}
  P1 --> B[2. Tests rouges<br/>rédacteur de tests]
  B --> P2{Porte 2<br/>plan de tests validé}
  P2 --> C[3. Implémentation<br/>implémenteur]
  C --> D[4. Revue à contexte vierge<br/>relecteur]
  D -->|corrections| C
  D --> E[5. Validation simulation<br/>validateur, si comportement]
  E -->|écart| C
  E --> F[6. Mise à jour du vault<br/>greffier]
  F --> P3{Porte 3<br/>fusion}
```

1. **Spécification** (architecte) : mise à jour de la note de brique ou de modèle, esquisse de l'interface publique (en-tête), critères d'acceptation.
2. **Porte 1** : Alexandre valide la spécification.
3. **Tests** (rédacteur de tests) : unitaires, propriétés, fidélité, et scénario s'il s'agit d'un palier. Les tests compilent et **échouent**.
4. **Porte 2** : validation rapide du plan de tests, par Alexandre ou par le relecteur.
5. **Implémentation** (implémenteur) : fait passer les tests **sans les modifier**.
6. **Revue** (relecteur à contexte vierge) : conformité à la spécification, conventions, performance, lisibilité. Boucle avec l'implémenteur, avec un nombre maximal d'itérations avant de remonter à l'humain.
7. **Validation de la simulation** (validateur), si la tranche change un comportement : scénarios sur plusieurs graines, rapport.
8. **Documentation** (greffier) : statuts, journal, ADR.
9. **Porte 3** : fusion.

## Fiche de tranche
Chaque tranche a une fiche dans `conception/07 Tranches/`, remplie par chaque agent à son étape (voir [[Agents et orchestration]]). Les portes se décident sur cette fiche.

## Exceptions encadrées
- **Exploration (*spike*)** : pour tester une idée ou un modèle, une branche `spike/…` sans tests est autorisée. Elle est **jetée**. Ses enseignements vont dans le vault, puis une vraie tranche est spécifiée.
- **Réglage de paramètres** : ce n'est pas du code. Les jeux de paramètres sont des **données versionnées**, validées par les tests de scénario.
- **Si un test est faux** : l'implémenteur ne le corrige pas. Il le signale, et la correction repasse par le rédacteur de tests et la porte 2.

## Definition of Done d'une tranche
- [ ] Note de conception à jour et liée
- [ ] Tests écrits avant le code, tous verts
- [ ] Aucun fichier de test modifié dans la PR d'implémentation (vérifié en CI)
- [ ] Sanitizers, avertissements et clang-tidy sans erreur
- [ ] Budgets de performance respectés
- [ ] Déterminisme vérifié (hash d'état)
- [ ] Revue faite par un agent distinct de l'implémenteur
- [ ] Vault et journal mis à jour

## Definition of Done d'un palier
Tous les critères d'acceptation du palier ([[Feuille de route]]) passent en tests de scénario, sur l'ensemble des graines aléatoires de référence.

## Gestion de configuration
- Git sur **GitHub** ([[ADR-0009 Dépôt GitHub et licence MIT]]) ; branche principale protégée ; une branche et une PR par tranche.
- **Alexandre fait les `push`.** Claude gère le dépôt local : création et changement de branche, `add`, `commit`, `merge`.
- Commits conventionnels : `feat(flora): …`, `test(neuro): …`, `docs(vault): …`.
- Worktrees git pour faire travailler des agents en parallèle sur des briques indépendantes.
- CI sur deux cibles : **Linux/Clang** (sanitizers complets) et **Windows/MSVC** (la plateforme de développement).
