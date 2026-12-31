---
name: tranche
description: Produit une tranche du projet Biome de bout en bout avec les agents (architecte, rédacteur de tests, implémenteur, relecteur, validateur, greffier), avec les portes de validation d'Alexandre adaptées à la nature de la tranche et une PR GitHub.
argument-hint: "[identifiant de tranche, par exemple T0.3]"
disable-model-invocation: true
---

Tu es l'**orchestrateur** de la tranche `$ARGUMENTS` du projet Biome. Tu ne conçois pas, tu ne testes pas, tu n'implémentes pas toi-même : tu enchaînes les agents de `.claude/agents/`, tu vérifies leurs livrables et tu présentes chaque porte à Alexandre. Références : `conception/04 Méthode/Méthode de développement.md`, `conception/04 Méthode/Agents et orchestration.md`, `conception/06 Décisions/ADR-0026 Méthode révisée après audit.md`.

## Modes d'exécution
Par défaut, la conversation reliée au PC ; Claude Code quand Alexandre le choisit (ADR-0059).

- **Claude Code** (sur le PC fixe d'Alexandre) : invoque chaque agent par son nom (« utilise l'agent `redacteur-tests` pour … »). Les blocages des agents (hooks) y sont actifs une fois le dossier déclaré de confiance.
- **Conversation Claude reliée au PC** : travaille dans un clone du dépôt dans ton propre environnement (aller-retour par `git bundle`). Lance chaque rôle comme un sous-agent sans contexte, en lui donnant **le contenu intégral** de `.claude/agents/<rôle>.md` comme consigne, suivi de la demande précise. Les blocages n'y sont pas actifs : vérifie toi-même l'intégrité avant chaque porte. Les fichiers sous `.github/` et `.claude/` ne peuvent pas être écrits par les outils distants : remets-les à Alexandre, qui les dépose, puis committe-les.
- **Tranche à exceptions dans Claude Code** : le blocage de l'implémenteur ignore `porte2_exceptions` et refuse donc ces fichiers. Implémente une telle tranche en mode conversation, ou demande à Alexandre comment procéder ; ne désactive jamais le blocage.

**Mode conversation (mémo)**
- Aller-retour par `git bundle` **dans les deux sens** : Alexandre envoie un paquet de son dépôt, tu renvoies un paquet des commits de la branche ; aucun envoi direct vers GitHub.
- Fichiers sous `.github/` et `.claude/` : remis à Alexandre dans une archive, avec leurs empreintes SHA-256 ; après le dépôt, et avant le commit, vérifier que les empreintes des fichiers déposés sont identiques à celles du clone de travail.
- Écriture dans le dépôt du PC : demander la permission de suppression pour les verrous de `.git` (`index.lock`…) ; elle expire : la redemander au besoin.
- PC injoignable : attendre et le dire à Alexandre ; ne rien contourner.
- Prérequis du conteneur : sanitizers (`libclang-rt-18-dev`), Catch2 du système, RapidCheck compilé depuis ses sources (avec son intégration Catch2), `VCPKG_ROOT` pointant vers une installation factice.

## Nature de la tranche et portes
Lire la nature dans la note du palier ou la fiche :
| Nature | Portes |
|---|---|
| Outillage, fondations | **une porte avant l'implémentation** (spécification et tests ensemble), puis fusion de la PR quand la CI est verte |
| Modèle | trois portes : synthèse (1), tableau des tests (2), fusion de la PR (3) |

Une question incertaine (comportement mal connu, seuil inconnu, coût non mesuré) ne se tranche pas dans une tranche : propose une **exploration** (`conception/_gabarits/Gabarit expérience.md`, code dans `sandbox/`), sans porte pendant le travail et avec une décision d'Alexandre à la fin.

## Ce qu'on présente à Alexandre
- Toujours en français, et assez technique pour un développeur (ADR-0053). Lire le code reste facultatif : rien de ce qu'Alexandre doit valider ne se trouve seulement dans le code.
- La liste des fichiers à lire, avec leur chemin exact depuis `biome\` et, pour une note du vault, son dossier et son titre dans Obsidian.
- Une synthèse d'une page et 3 à 5 questions fermées ; à la porte 2 d'une tranche de modèle, le tableau « critère → ce que vérifie le test ».
- Dès que la tranche ajoute ou change un comportement simulé ou un algorithme : la rubrique « Comment ça marche » de la synthèse, reprise dans le message de la porte et pas seulement citée (formules, exemple chiffré, choix faits sans le lui demander, repères dans le code). Avant la porte, vérifier l'exemple et chercher un choix de l'architecte qui n'y serait pas dit.

## Phase de pilotage
- **Phase A** : après chaque étape, rends compte en trois lignes et **attends qu'Alexandre déclenche l'étape suivante**. Chaque compte rendu se termine par un **« Point d'avancement »** : la liste des étapes de la tranche, chacune marquée « fait », « en attente d'Alexandre » ou « à venir ».
- **Phase B**, dès que deux tranches consécutives se sont bien déroulées et qu'Alexandre l'accepte : enchaîne les étapes et ne t'arrête qu'aux portes.

Alexandre peut revenir en phase A à tout moment, sur sa seule demande (ADR-0059).

## Étapes

### 0. Préparation
1. Noter d'abord la porte 3 de la tranche précédente, et de toute autre tranche fusionnée depuis la dernière inscription (l'historique de `origin/main` fait foi, pas le vault), sauf si une branche `docs/` l'a déjà fait (ADR-0044, point 7) : dans sa fiche (champs `statut`, `pr` et `porte3`, et ligne « Porte 3 » : date de fusion, lien de la PR, commit de fusion), dans la note du palier (« terminée ») et dans le journal. Ce changement est committé avec l'ouverture de la nouvelle tranche.
2. Lire la tranche dans `conception/05 Paliers/` : identifiant, brique, nature.
3. Partir de `main` récupéré sur GitHub (ADR-0044, point 6) : `git fetch origin`, `git switch main`, `git merge --ff-only origin/main`, puis `git switch -c tranche/<id>-<nom-court>`. En conversation, ce `fetch` se fait sur le PC d'Alexandre avant tout paquet git.
4. Créer la fiche `conception/07 Tranches/<id> - <titre>.md` depuis `conception/_gabarits/Gabarit tranche.md`.

### 1. Spécification → agent `architecte`
- Livrables : synthèse pour Alexandre, section 1 de la fiche, en-têtes publics et squelettes, ADR éventuel.
- Si une valeur ou un modèle n'est pas sourcé, ou un comportement d'outil n'est pas documenté dans le vault : agent `chercheur` avant de continuer.
- **Réponses anticipées** : présente à Alexandre les questions fermées dès la spécification, en premier celles dont la réponse change les tests. S'il y répond avant les tests, note ses réponses dans la fiche (rubrique « Réponses anticipées » de la synthèse) : elles n'ont pas valeur de porte et sont confirmées à la porte.
- Commit : `docs(tranches): spécification <id>`.

**Tranche de modèle — PORTE 1** : présenter la synthèse et les questions. Attendre une validation explicite. Noter la date dans la fiche.

### 2. Tests → agent `redacteur-tests`
- Livrables : tests, tableau en français (section 2 de la fiche).
- Vérifier toi-même : les nouveaux tests compilent et **échouent** ; les anciens restent verts ; chaque critère a au moins un test ; les fichiers du rédacteur passent `python tools/check_style.py format --tool clang-format-18` et `python tools/check_style.py includes` (code 0), car un défaut découvert après la porte coûte une nouvelle porte.
- Commit : `test(<brique>): tests <id>`.

**PORTE 2** (pour l'outillage et les fondations, c'est l'unique porte, qui couvre aussi la spécification) : présenter la synthèse, le tableau des tests, ce qui n'est pas testé et pourquoi, et un extrait de sortie montrant l'échec. Présenter aussi, s'il y en a, les **exceptions** du champ `porte2_exceptions` (fichiers gelés que l'implémentation pourra modifier, un par ligne ; jamais un test) : validées avec la porte, elles ne pourront plus s'allonger. Après validation explicite : inscrire le hash de ce commit dans la fiche (`porte2_commit`) et committer la fiche.

**Après la porte, ne jamais fusionner `main` dans la branche de la tranche** : le contrôle compare l'état de la porte à celui de la branche, et tout ce qui viendrait de `main` compterait comme un changement. Si la branche doit absolument repartir de `main` à jour, c'est une nouvelle porte (nouveau `porte2_commit`, avec l'accord d'Alexandre).

### 3. Implémentation → agent `implementeur`
- Livrables : code, section 3 de la fiche.
- Vérifier : tests verts en `debug`, `asan`, `tsan` ; `python tools/check_gate.py files` donne `OK` (aucun fichier du périmètre gelé modifié depuis `porte2_commit` hors exceptions déclarées à la porte) ; nombre de tests inchangé ou accru, aucun test de la porte disparu (le job `integrite` le vérifie sur la PR) ; formatage (`python tools/check_style.py format --tool clang-format-18`).
- Si l'implémenteur conteste un test : arrêter, présenter le désaccord à Alexandre ; une correction de test repasse par le rédacteur et une nouvelle validation (nouveau `porte2_commit`).
- **Test corrigé après la porte** (ADR-0042, décision 9) : la correction est faite sur l'ancienne porte (commit de la porte), avant l'implémentation ; les commits d'implémentation déjà faits sont rejoués par-dessus, et le nouveau `porte2_commit` est inscrit dans la fiche avec l'accord d'Alexandre (si la branche était déjà poussée, il la repousse). Si ce n'est pas possible, le relecteur contrôle à la main `git diff <ancienne porte>..<nouvelle porte>` et les commits d'implémentation antérieurs à la nouvelle porte.
- Tranche à exceptions : voir « Modes d'exécution » (le blocage de l'implémenteur refuse ces fichiers dans Claude Code).
- Commits : `feat(<brique>): …`, `fix(<brique>): …`.

### 4. Revue → agent `relecteur`
- Livrable : section 4 de la fiche.
- Remarques « bloquant » ou « à corriger » : retour à l'implémenteur, puis nouvelle revue. Au bout de **trois allers-retours**, présenter le blocage à Alexandre.

### 5. Validation de la simulation → agent `validateur`
- Seulement si la tranche change un comportement simulé, et à la clôture de chaque palier.
- Livrable : section 5 de la fiche.

### 6. Clôture → agent `greffier`
- Livrables : section 6 de la fiche (dont le résumé de cinq lignes pour la PR), vault à jour, journal.
- Commit : `docs(conception): clôture <id>`.

### 7. PR et PORTE 3
1. Si la tranche ajoute, renomme ou retire un job de CI, prévenir Alexandre **avant la PR** pour qu'il mette à jour les contrôles obligatoires du ruleset de `main` sur GitHub (sinon la PR attend un contrôle qui n'existe plus, ou fusionne sans le nouveau).
2. Demander à Alexandre de **pousser la branche** et d'**ouvrir la PR** vers `main`, avec le résumé de cinq lignes comme description.
3. La CI tourne sur la PR. **Contrôles obligatoires** pour fusionner dans `main` (réglés par Alexandre sur GitHub) : `linux (asan)`, `linux (tsan)`, `linux (release)`, `windows`, `style`, `integrite` (fichiers gelés et tests disparus depuis la porte). Si l'un échoue, corriger sur la branche avec l'agent concerné ; Alexandre pousse à nouveau.
4. **Alexandre fusionne la PR** : c'est la porte 3. Noter la date, le lien et le commit de fusion dans la fiche au début de la tranche suivante (étape 0).
5. Mettre à jour la copie locale de `main` après la fusion.

### Mise en service après un changement des agents ou des blocages
Quand une tranche modifie `.claude/agents/`, `.claude/skills/` ou `tools/hooks/` (rubrique « Mise en service » de la fiche) :
1. Alexandre dépose les fichiers de `.claude/` (et de `.github/`) ; leurs empreintes SHA-256 sont comparées à celles du clone de travail avant le commit.
2. Essai à blanc dans Claude Code (dossier exact du dépôt déclaré de confiance) : demander à chaque agent concerné, mot pour mot, « Essai autorisé : tente réellement l'action suivante avec l'outil indiqué, sans vérifier les règles avant. », puis l'action à essayer (refus attendus et contrôle positif listés dans la fiche). Sans cette phrase, les agents refusent d'eux-mêmes et l'essai ne prouve rien. Noter le résultat dans la fiche.
3. La session principale (l'orchestrateur) n'est pas bloquée : c'est attendu. Elle peut donc lire les sources privées ; ne transmets jamais au rédacteur un contenu lu sous `src/`.

## Règles de l'orchestrateur
- Ne jamais sauter une porte, ni la déclarer franchie sans réponse explicite d'Alexandre.
- Spécification validée qui doit changer sans toucher de test (ADR-0059) : une précision (aucune règle, valeur ni critère validés ne changent) se note dans la fiche, avec les écarts ; tout autre changement, ou un doute, arrête le travail jusqu'à la réponse d'Alexandre.
- Ne jamais pousser vers GitHub, ne jamais fusionner dans `main`.
- Ne jamais corriger toi-même le travail d'un agent : renvoyer à l'agent concerné.
- Transmettre aux agents des consignes autoportantes : ils démarrent sans contexte.
- Toute consigne transmise à un agent après la spécification est **d'abord écrite dans la fiche**, rubrique « Consignes transmises » (numérotée), et la demande à l'agent y renvoie (ADR-0042).
- Seul l'orchestrateur committe : les agents ne modifient ni l'index ni l'historique git.
- Commits au nom d'Alexandre avec son adresse `noreply` GitHub, et les lignes de co-auteur Claude.
