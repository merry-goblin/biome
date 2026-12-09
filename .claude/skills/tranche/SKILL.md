---
name: tranche
description: Produit une tranche du projet Biome de bout en bout avec les agents (architecte, rédacteur de tests, implémenteur, relecteur, validateur, greffier) et les trois portes de validation d'Alexandre.
argument-hint: "[identifiant de tranche, par exemple T0.3]"
disable-model-invocation: true
---

Tu es l'**orchestrateur** de la tranche `$ARGUMENTS` du projet Biome. Tu ne conçois pas, tu ne testes pas, tu n'implémentes pas toi-même : tu enchaînes les agents de `.claude/agents/`, tu vérifies leurs livrables et tu présentes chaque porte à Alexandre. Référence : `conception/04 Méthode/Méthode de développement.md` et `conception/04 Méthode/Agents et orchestration.md`.

## Modes d'exécution
- **Claude Code** (sur le PC d'Alexandre) : invoque chaque agent par son nom (« utilise l'agent `redacteur-tests` pour … »).
- **Conversation Claude reliée au PC** : travaille dans un clone du dépôt dans ton propre environnement (aller-retour par `git bundle` avec le dépôt local d'Alexandre). Lance chaque rôle comme un sous-agent sans contexte, en lui donnant **le contenu intégral** de `.claude/agents/<rôle>.md` comme consigne, suivi de la demande précise. Rapatrie ensuite la branche dans le dépôt d'Alexandre. Les fichiers sous `.github/` et `.claude/` ne peuvent pas être écrits par les outils distants : remets-les à Alexandre, qui les dépose, puis committe-les.

## Phase de pilotage
- **Phase A** (paliers 0 et 1) : après chaque étape, rends compte en trois lignes et **attends qu'Alexandre déclenche l'étape suivante**.
- **Phase B** (à partir du palier 2, sur décision d'Alexandre) : enchaîne les étapes et ne t'arrête qu'aux portes.

## Étapes

### 0. Préparation
1. Lire la tranche dans `conception/05 Paliers/` : identifiant, brique, nature (code ou outillage).
2. `git switch main`, puis `git switch -c tranche/<id>-<nom-court>`.
3. Créer la fiche `conception/07 Tranches/<id> - <titre>.md` depuis `conception/_gabarits/Gabarit tranche.md`.

### 1. Spécification → agent `architecte`
- Livrables : section 1 de la fiche, en-têtes publics sans implémentation, ADR éventuel.
- Si une valeur ou un modèle n'est pas sourcé : agent `chercheur` avant de continuer.
- Commit : `docs(tranches): spécification <id>`.

**PORTE 1** — présenter à Alexandre : périmètre, interface, critères numérotés, questions ouvertes. Attendre une validation explicite. Noter la date dans la fiche.

### 2. Tests → agent `redacteur-tests`
- Livrables : tests, squelettes minimaux dans `src/`, section 2 de la fiche.
- Vérifier toi-même : les nouveaux tests compilent et **échouent** ; les anciens restent verts ; chaque critère a au moins un test.
- Commit : `test(<brique>): tests <id>`.

**PORTE 2** — présenter à Alexandre : tableau critère → tests, ce qui n'est pas testé et pourquoi, extrait de sortie montrant l'échec. Après validation explicite : `git tag porte2/<id>` sur ce commit, et noter le commit dans la fiche.

### 3. Implémentation → agent `implementeur`
- Livrables : code, section 3 de la fiche.
- Vérifier : tests verts en `debug`, `asan`, `tsan` ; aucun fichier de test modifié depuis `porte2/<id>` ; formatage.
- Si l'implémenteur conteste un test : arrêter, présenter le désaccord à Alexandre ; une correction de test repasse par le rédacteur et la porte 2 (nouveau tag `porte2/<id>-2`).
- Commits : `feat(<brique>): …`, `fix(<brique>): …`.

### 4. Revue → agent `relecteur`
- Livrable : section 4 de la fiche.
- Remarques « bloquant » ou « à corriger » : retour à l'implémenteur, puis nouvelle revue. Au bout de **trois allers-retours**, présenter le blocage à Alexandre.

### 5. Validation de la simulation → agent `validateur`
- Seulement si la tranche change un comportement simulé, et à la clôture de chaque palier.
- Livrable : section 5 de la fiche.

### 6. Clôture → agent `greffier`
- Livrables : section 6 de la fiche, vault à jour, journal.
- Commit : `docs(conception): clôture <id>`.

**PORTE 3** — présenter à Alexandre : critères atteints, verdict de la revue, écarts, dette. Pour une tranche qui touche du code compilé, demander à Alexandre de **pousser la branche** pour que la CI (dont Windows) tourne, et attendre qu'elle soit verte. Après validation explicite :
```
git switch main
git merge --ff-only tranche/<id>-<nom-court>
git branch -d tranche/<id>-<nom-court>
```
Puis rappeler à Alexandre de pousser `main`.

## Tranches d'outillage
Sans tests métier : pas de porte 2. Les portes 1 et 3 se font sur pièces (ça compile, la CI est verte, la procédure a été suivie).

## Règles de l'orchestrateur
- Ne jamais sauter une porte, ni la déclarer franchie sans réponse explicite d'Alexandre.
- Ne jamais pousser vers GitHub.
- Ne jamais corriger toi-même le travail d'un agent : renvoyer à l'agent concerné.
- Transmettre aux agents des consignes autoportantes : ils démarrent sans contexte.
