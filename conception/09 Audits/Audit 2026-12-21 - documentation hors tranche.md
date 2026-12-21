---
tags: [audit]
date: 2026-12-21
auteur: auditeur indépendant (agent IA sans contexte de conception)
perimetre: commit 2c04b9f (branche docs/clarte-vault) et deux consignes de .claude préparées ; travail hors tranche
---
# Audit 2026-12-21 - documentation hors tranche

Second audit de clarté, demandé par Alexandre après [[Audit 2026-12-21 - clarté du vault]] : un agent sait-il faire évoluer la documentation hors d'une tranche sans deviner ni être refusé ? Suites : décisions d'Alexandre du 2026-12-22, qui complètent [[ADR-0044 Changements de documentation hors tranche]] (voir [[Journal de conception]], 2026-12-22).

Instantané audité : copie de la branche `docs/clarte-vault` (commit `2c04b9f`) avec les versions préparées de `.claude/agents/greffier.md` et `.claude/skills/tranche/SKILL.md`. Les chemins partent de la racine du dépôt.

## 1. Verdict

Le cas simple est bien couvert : corriger une faute dans le vault. La branche `docs/<nom>`, l'entrée de journal, la PR, le push et la fusion par Alexandre sont concordants dans `CLAUDE.md`, la méthode et l'ADR-0044. Dès qu'on sort de ce cas, un agent doit deviner. Le mot « décision » n'est défini nulle part, et le journal lui-même consigne des « décisions d'Alexandre » sans ADR. Le statut « terminée » et l'état de `main` ne peuvent pas être établis hors d'une tranche. Aucune procédure ni aucun rôle n'est écrit pour ce travail : les agents et le skill ne parlent que des tranches. Verdict : **clair pour la forme, insuffisant pour les frontières**. Il y a 2 constats bloquants, 5 gênants et 4 mineurs.

## 2. Parcours

J'ai suivi le parcours d'un agent qui reçoit une demande de correction et qui cherche ce qu'il a le droit de faire.

1. **`CLAUDE.md`**. À la rubrique « Git », j'ai trouvé tout de suite la ligne sur `docs/<nom>`, avec une entrée de journal, « jamais de décision sans ADR » et un renvoi à ADR-0044. **Premier obstacle** : cette ligne ne dit pas ce qu'une branche `docs/` peut toucher. Elle ne donne pas non plus le chemin de l'ADR, qu'il faut chercher par son numéro.
2. **`conception/00 Accueil.md`** ne mentionne ni le travail hors tranche, ni ADR-0044. Pour atteindre la règle depuis l'accueil, il faut trois lectures : Accueil, puis « Méthode de développement » (dernière rubrique, « Gestion de configuration »), puis ADR-0044. On peut aussi passer par l'index « Décisions ».
3. **`conception/06 Décisions/ADR-0044 Changements de documentation hors tranche.md`** est la seule source complète : branche et PR, journal, ce qui est autorisé (§ 3), ce qui est interdit (§ 4), « pas de décision cachée » (§ 5). Elle est nette sur ces points. **Deuxième obstacle** : le § 5 repose sur la différence entre corriger un texte et changer une décision, mais cette différence n'est définie nulle part.
4. **Agents et skill** (`.claude/agents/*.md`, `.claude/skills/tranche/SKILL.md`). J'y cherchais qui exécute le travail hors tranche, qui committe et comment les fichiers de `.claude/` sont déposés. Une recherche de `docs/`, « hors tranche » et ADR-0044 ne donne **aucun résultat** dans ces fichiers. Le greffier, qui est l'agent naturel pour ce travail, n'intervient qu'« à la clôture d'une tranche ».
5. **Statuts**. La note du palier, le journal et la fiche de T0.15 disent tous « livrée le 2026-12-21, en attente de la fusion de la PR ». Rien dans le dépôt ne permet de savoir si la PR a été fusionnée depuis, ni qui doit l'écrire hors d'une tranche. **Troisième obstacle.**
6. **CI** : j'ai comparé `.github/workflows/ci.yml` (job `integrite`), `tools/README.md`, la fiche de T0.3 (tableau des sorties, critère C14) et ADR-0044. Ces sources concordent.

## 3. Tableau des cas

| # | Cas | Ce que l'agent doit faire | Où c'est écrit | Niveau | Risque de refus |
|---|---|---|---|---|---|
| 1 | Faute et lien cassé dans `conception/03 Modèles/` | Créer une branche `docs/<nom>`, corriger, ajouter une entrée datée au journal, committer `docs(conception): …`. Alexandre pousse, ouvre la PR et la fusionne, ce qui vaut validation | `CLAUDE.md` « Git » ; Méthode « Gestion de configuration » ; ADR-0044 § 1 à 3 | **directe** (la base de départ et l'auteur du commit hors tranche sont flous, voir D2 et D3) | Faible. Les six contrôles obligatoires tournent ; `integrite` répond « sans objet » |
| 2 | Le glossaire et une note de méthode donnent deux sens à un terme | Si un des deux sens est fixé par un ADR ou une règle en vigueur, aligner l'autre (§ 5 « aligne un texte »). Sinon, choisir est une décision : demander à Alexandre | ADR-0044 § 5 ; `CLAUDE.md` l. 3 (« demander plutôt que deviner ») ; encadré d'ADR-0026 | **ambiguë** : aucun ordre de priorité entre les sources, « décision » non définie | Alexandre (décision cachée) |
| 3 | Une consigne d'agent contredit la méthode | Préparer le texte aligné sur `docs/` (autorisé « quand il applique une décision déjà prise »). Alexandre dépose le fichier, puis commit et journal | ADR-0044 § 3 ; `CLAUDE.md` règle 7 ; dépôt et empreintes : seulement `SKILL.md`, « Mode conversation » | **dispersée**. La frontière avec une tranche d'outillage n'est pas claire (D5) | Alexandre ; aucun contrôle de la CI |
| 4 | Passer une tranche fusionnée à « terminée » | Procédure écrite : l'orchestrateur le fait à l'ouverture de la tranche suivante (fiche, note du palier, journal). Sur `docs/` : rien n'est écrit | `SKILL.md` étape 0.1 ; `greffier.md` Mission 1 ; Glossaire | **ambiguë** | Alexandre, et conflit avec l'ouverture de la tranche suivante. La fusion n'est pas vérifiable depuis le dépôt |
| 5 | Décision d'Alexandre prise en conversation | Écrire un ADR (gabarit, numéro suivant, ligne dans l'index), ajouter une entrée au journal, sur `docs/`. Le statut à donner n'est pas dit : le gabarit met « proposée » | ADR-0044 § 5 ; Méthode, principe 9 ; `Décisions.md` | **contradictoire** (D1) | Alexandre : ADR superflu, ou décision consignée sans ADR |
| 6 | Un ADR accepté décrit une règle qui n'est plus appliquée | Ne pas corriger en silence : signaler à Alexandre. S'il tranche, écrire un nouvel ADR ou marquer l'ancien « remplacée » ou « modifiée » | `CLAUDE.md` l. 3 ; ADR-0044 § 5 ; statuts dans `Décisions.md` ; pratique de l'encadré « Modifiée depuis » (ADR-0026) | **ambiguë** (D6) | Alexandre |
| 7 | Phrase de `tools/README.md` | Interdit sur `docs/` : il faut une tranche, d'outillage, avec une exception de porte puisque `tools/` est gelé | ADR-0044 § 4 ; `CLAUDE.md` règle 2 | **directe** dans ADR-0044, **introuvable** depuis `CLAUDE.md` seul | Alexandre à la relecture. Aucune CI ne bloque ce changement sur `docs/` |
| 8 | Changer `model:` d'un agent | Une tranche (en-tête d'agent), avec `.claude/agents/<rôle>.md` en exception de porte. Alexandre dépose le fichier ; mettre à jour la colonne « Modèle » | ADR-0044 § 4 ; Agents et orchestration, « Choix des modèles » ; `architecte.md` § 5 ; `SKILL.md` « Modes d'exécution » | **directe** pour la tranche, **ambiguë** sur la nécessité d'un ADR | Alexandre. En Claude Code, le blocage de l'implémenteur refuse `.claude/` |
| 9 | Connaître l'état de `main` et des tranches | Rien n'est écrit hors tranche. `SKILL.md` dit « partir de `main` à jour » sans dire comment. Le vault est en retard par construction | `SKILL.md` 0.3, 7.5, mémo « bundle » | **introuvable** (D2) | Branche partie d'un état périmé, conflits, affirmations fausses sur les statuts |
| 10 *(ajouté)* | Corriger `README.md` à la racine ou `libs/<brique>/README.md` | Ni autorisé (§ 3) ni interdit (§ 4) | ADR-0044 § 3 et 4 | **introuvable** (D4) | Alexandre |
| 11 *(ajouté)* | Ouvrir une branche `docs/` pendant une tranche en cours (journal, note du palier, fiche) | Rien n'est écrit. La tranche ne peut pas fusionner `main` après sa porte | ADR-0041 § 4 ; `SKILL.md` | **introuvable** (D7) | Conflit sur la PR de la tranche, donc nouvelle porte |
| 12 *(ajouté)* | Essai à blanc après un changement de texte d'agent fait par `docs/` | « Mise en service » n'est prévue que pour une tranche | `SKILL.md` « Mise en service » | **ambiguë** (D5) | Faible |

### Questions transverses

**T1. La frontière entre corriger et décider.** ADR-0044 § 5 l'énonce : `docs/` « corrige, précise ou aligne », elle ne change pas une décision. Mais rien ne dit ce qui est une décision. Le journal du 2026-12-15 et celui du 2026-12-21 rangent sous « Décisions d'Alexandre » des choix qui n'ont pas d'ADR : passage en phase B, place de T0.15, sens de « livrée » et « terminée », critères de P9 à P11. Ces choix sont pourtant appliqués dans les consignes d'agents. **Je juge que la frontière n'est pas assez nette pour qu'un agent s'arrête au bon moment** (D1).

**T2. `integrite` hors tranche.** **Constaté : concordant.** `ci.yml` (étape « Commit de la porte ») affiche `SANS OBJET` et saute les étapes suivantes quand `check_porte2.py commit` n'écrit rien. `tools/README.md` le dit (« Branche hors tranche : `SANS OBJET`, code 0 »), le critère C14 de la fiche de T0.3 aussi, et ADR-0044 le reprend dans son contexte et ses conséquences. Deux manques mineurs (D8) : on ne dit pas qu'une PR `docs/` attend aussi les cinq autres contrôles, qui sont des compilations complètes ; et ce qui fait d'une branche une « branche de tranche » n'est défini que par un exemple.

**T3. Cohérence des règles sur les branches.** Là où elles existent (`CLAUDE.md`, Méthode, ADR-0044), elles concordent. Les consignes d'agents, `SKILL.md` et le glossaire **n'en disent rien**. Elles se heurtent à une règle répétée partout : « seul l'orchestrateur committe ». Or l'orchestrateur est défini comme le rôle qui enchaîne les étapes d'une tranche (D3).

**T4. « Livrée » et « terminée ».** Les définitions concordent dans le glossaire, `greffier.md` (Mission 1) et `SKILL.md` (0.1) : le greffier écrit « livrée », l'orchestrateur écrit « terminée » à l'ouverture de la tranche suivante. Trois écarts subsistent. Hors tranche, personne n'écrit « terminée » (D2). Les endroits à mettre à jour ne sont pas listés de la même façon par le greffier et par le skill. Et l'historique de T0.2 ne suit pas la définition (D11).

## 4. Constats

### D1 — « Décision » n'est pas définie, et le journal contredit la règle « toute décision a un ADR » (bloquant)

- **Passage A** : `conception/04 Méthode/Méthode de développement.md`, « Principes », 9 : « toute décision donne lieu à un ADR ». Même règle dans `CLAUDE.md`, « Git » (« jamais de décision sans ADR ») et dans ADR-0044 § 5.
- **Passage B** : `conception/Journal de conception.md`, entrée du 2026-12-21 : « Décisions d'Alexandre : […] l'accord d'Alexandre pour passer en phase B est écrit dans [[Agents et orchestration]], pas dans ADR-0026 ; une tranche est « livrée » à la clôture et « terminée » à la fusion […] ». Voir aussi l'entrée du 2026-12-15 (« passage en phase B », « T0.15 placée juste après T0.4 »).
- **Constat** : le glossaire définit « ADR », pas « décision ». Le dépôt montre donc deux pratiques : des décisions avec ADR, et des décisions de pilotage ou de procédure sans ADR.
- **Jugement** : dans le cas 5 (et les cas 2 et 6), un agent qui lit la règle à la lettre écrira un ADR que la pratique ne demande pas. Un agent qui suit les précédents fera exactement ce que § 5 interdit. Dans les deux cas, son travail peut être refusé.
- **Recommandation** : dans ADR-0044 § 5, ou dans une rubrique « Travail hors tranche » de la Méthode, définir ce qui demande un ADR (architecture, modèle, règle de méthode, périmètre) et ce qui relève du pilotage, consigné dans le journal ou la note du palier (ordre des tranches, statuts, passage de phase). Ajouter une ligne « Décision » au glossaire. Dans le journal, distinguer « Décisions (ADR) » et « Choix de pilotage ».

### D2 — L'état à jour des tranches et de `main` est introuvable hors tranche (bloquant)

- **Passage A** : `.claude/agents/greffier.md`, début : « Le vault `conception/` doit toujours dire la vérité sur l'état du projet. » Et `conception/00 Accueil.md`, encadré « Statut » : « L'état de chaque tranche est suivi dans [[Palier 0 - Fondations]] ».
- **Passage B** : `.claude/skills/tranche/SKILL.md`, « 0. Préparation », 1 : la porte 3 de la tranche précédente est notée au début de la tranche suivante, et « Ce changement est committé avec l'ouverture de la nouvelle tranche ». Même idée dans `greffier.md`, Mission 1.
- **Constat** : le vault est donc en retard par construction. `conception/05 Paliers/Palier 0 - Fondations.md` (rubrique T0.15), la fiche de T0.15 (`statut`, `pr:` vide) et le journal disent « en attente de la fusion ». Le dépôt ne permet pas de savoir si c'est encore vrai. Rien ne dit comment obtenir un `main` à jour : `SKILL.md` 0.3 et 7.5 ne disent ni « fetch » ni « bundle de `main` ». ADR-0044 ne dit pas si une branche `docs/` peut noter la porte 3.
- **Jugement** : dans les cas 4 et 9, un agent répétera un statut périmé, ou partira d'une base ancienne.
- **Recommandation** : dans ADR-0044 (nouveau § 6) et dans la Méthode, écrire trois choses. (a) Toute branche `docs/` part de `main` à jour, obtenu comment, en conversation et en Claude Code. (b) L'état d'une tranche « livrée » se vérifie dans l'historique de `main` ou auprès d'Alexandre, pas dans le vault. (c) Une branche `docs/` peut, ou ne peut pas, noter « terminée ». Dans l'encadré « Statut » de l'Accueil, avertir qu'une tranche « livrée » peut déjà être fusionnée.

### D3 — Aucun rôle ni procédure pour le travail hors tranche (gênant)

- **Passage A** : `CLAUDE.md`, « Git » : « seul l'orchestrateur committe ». `conception/01 Vision/Glossaire.md`, « Orchestrateur » : « Rôle qui enchaîne les étapes d'une tranche […] le seul à committer ».
- **Passage B** : ADR-0044 § 1 : « Claude crée la branche et committe ».
- **Constat** : hors tranche, il n'y a pas d'orchestrateur, et « Claude » n'est pas un rôle défini. `greffier.md` est limité à la clôture d'une tranche et ne peut pas committer. Le mémo du mode conversation (`bundle` dans les deux sens, archive, empreintes SHA-256 des fichiers de `.claude/`, commit après le dépôt) n'existe que dans `SKILL.md`, présenté comme propre à une tranche. Rien ne dit quels agents on peut lancer pour une branche `docs/`, par exemple le greffier pour vérifier les liens.
- **Recommandation** : ajouter à `conception/04 Méthode/Méthode de développement.md` une rubrique « Travail hors tranche » de dix lignes : qui travaille (la session principale, qui tient le rôle d'orchestrateur), quels agents elle peut lancer, comment elle part de `main`, le format du commit, le journal, le dépôt des fichiers de `.claude/` (renvoi au mémo de `SKILL.md`), la description de la PR et les contrôles attendus. Préciser le glossaire en conséquence.

### D4 — Le périmètre d'une branche `docs/` n'est écrit que dans ADR-0044, et il a des trous (gênant)

- **Constat** : `CLAUDE.md` (« Git ») et la Méthode (« Gestion de configuration ») résument la règle sans dire ce qui est permis et interdit. ADR-0044 § 3 (permis) et § 4 (interdits) sont deux listes fermées qui ne couvrent pas tout : `README.md` à la racine, `libs/<brique>/README.md`, `LICENSE`, `.gitignore` n'apparaissent dans aucune.
- **Jugement** : un agent qui lit seulement `CLAUDE.md` peut corriger `tools/README.md` sur `docs/` (cas 7). Aucun contrôle ne le refusera, et la PR sera refusée à la relecture.
- **Recommandation** : dans `CLAUDE.md`, compléter la ligne `docs/` (« vault, `CLAUDE.md`, texte des agents ; jamais `tools/`, `.github/`, code, tests, CMake ; voir `conception/06 Décisions/ADR-0044 …` »). Dans ADR-0044, donner une règle par défaut pour tout fichier non listé.

### D5 — La frontière entre texte d'agent et en-tête d'agent est floue (gênant)

- **Passage A** : `conception/06 Décisions/ADR-0042 Garde-fous et procédure après T0.3.md`, Décision A5 : « Les ajustements des agents passent par une PR séparée de la tranche qui les révèle : c'est la tranche T0.14. » Méthode, « Natures de tranche » : Outillage = « dépôt, CI, agents ».
- **Passage B** : ADR-0044 § 3 : le texte des consignes d'agents peut passer par `docs/` « quand il applique une décision déjà prise ». § 4 : l'en-tête est exclu, avec cette parenthèse : « (outils, modèle, blocages) ».
- **Constat** : la différence entre un ajustement (tranche) et un alignement (`docs/`) n'est pas définie. La parenthèse ne dit pas si `description:` et `name:` font partie de l'en-tête, ni ce qu'il en est de l'en-tête de `SKILL.md`. On ne sait pas si un changement de modèle (cas 8) demande un ADR. La rubrique « Mise en service » (essai à blanc) de `SKILL.md` ne vise que les tranches.
- **Recommandation** : dans ADR-0044 § 3 et 4, écrire « tout l'en-tête YAML, y compris `description` », et étendre la règle à `SKILL.md`. Préciser que l'alignement ne doit pas changer ce que l'agent fait. Dire si un essai à blanc est nécessaire après un changement de texte seul.

### D6 — Aucun ordre de priorité entre les sources ; statut « modifiée » hors liste (gênant)

- **Passage A** : `CLAUDE.md` l. 3 : « la conception fait foi ». Sans ordre interne.
- **Passage B** : `conception/06 Décisions/ADR-0026 Méthode révisée après audit.md`, encadré : « Les règles en vigueur sont dans [[Méthode de développement]] et [[Agents et orchestration]]. »
- **Constat** : la seule indication de priorité est cachée dans un encadré d'ADR. `conception/06 Décisions/Décisions.md` liste quatre statuts (« proposée, acceptée, acceptée sous réserve de mesure, remplacée »), alors que l'index et les encadrés utilisent aussi « modifiée par ». Rien ne dit si l'on peut modifier le texte d'un ADR accepté. Le journal du 2026-12-21 note pourtant « ADR-0026 marquée « modifiée » » sur `docs/clarte-vault`.
- **Recommandation** : dans la Méthode, écrire un ordre de priorité (ADR accepté, puis notes de méthode, `CLAUDE.md`, consignes d'agents, glossaire) et la conduite à tenir en cas d'écart : signaler, ne pas trancher. Dans `Décisions.md`, ajouter « modifiée (encadré en tête, renvoi) » aux statuts, et dire ce qu'on peut toucher dans un ADR accepté.

### D7 — Une branche `docs/` peut entrer en conflit avec une tranche en cours (gênant)

- **Passage A** : ADR-0044, « Conséquences » : les corrections « ne se mêlent pas » au travail d'une tranche.
- **Passage B** : ADR-0041 § 4 et `SKILL.md` après la porte 2 : « ne jamais fusionner `main` dans la branche de la tranche ».
- **Constat** : une tranche et une branche `docs/` modifient les mêmes fichiers : le journal, la note du palier, parfois la fiche. Rien ne dit si l'on peut ouvrir une branche `docs/` pendant une tranche, ni comment éviter ces fichiers.
- **Recommandation** : dans ADR-0044, écrire que pendant une tranche ouverte, une branche `docs/` ne touche pas la fiche ni la rubrique de cette tranche, et que son entrée de journal est un ajout en fin de fichier. Ou bien qu'on attend la fusion de la tranche.

### D8 — Ce que la CI fait d'une PR `docs/` n'est dit qu'à moitié (mineur)

- **Constat** : la concordance de T2 est établie. Mais ADR-0044 ne rappelle pas que les six contrôles obligatoires (`Méthode`, « Gestion de configuration ») tournent sur la PR, compilation Windows comprise. Et la règle « branche de tranche » n'est donnée que par un exemple (`tranche/T0.3-garde-fous` → T0.3) dans `tools/README.md` et dans la fiche de T0.3.
- **Recommandation** : une phrase dans ADR-0044 § 1. Dans `tools/README.md`, à faire par une tranche, écrire le motif de branche reconnu.

### D9 — Vocabulaire resté centré sur les tranches (mineur)

- **Constat** : dans `conception/01 Vision/Glossaire.md`, « PR » se lit « Une par tranche », et ADR-0026 § 2 dit « Une PR GitHub par tranche ». `CLAUDE.md` (« Git ») dit « la fusion vaut porte 3 » sans réserve, alors que pour `docs/` la fusion « vaut validation » (ADR-0044 § 1). Ni « branche `docs/` » ni « hors tranche » ne sont au glossaire. `conception/04 Méthode/Agents et orchestration.md` justifie le dépôt de `.claude/` par une limite des outils distants, alors que la règle 7 de `CLAUDE.md` l'impose dans tous les modes.
- **Recommandation** : corriger ces quatre formulations.

### D10 — Renvois manquants vers ADR-0044 (mineur)

- **Constat** : ADR-0044 n'est cité ni par `conception/00 Accueil.md`, ni par `conception/04 Méthode/Agents et orchestration.md` (qui figure pourtant dans ses « Liens » et décrit les fichiers de `.claude/`), ni dans la ligne d'index d'ADR-0026 et d'ADR-0009 qu'il « complète ».
- **Recommandation** : ajouter ces renvois.

### D11 — « Terminée » : application et liste des endroits inégales (mineur)

- **Constat** : pour T0.2, la note du palier dit « Terminée le 2026-12-15 », mais la fiche dit `porte3: 2026-12-13 (fusion de la PR #1 …)`. Or le glossaire dit : « Terminée : PR fusionnée ». `greffier.md` ne cite que la note du palier ; `SKILL.md` 0.1 cite la fiche, la note du palier et le journal, sans le champ `statut:` de la fiche. Le journal n'a pas d'entrée « T0.3 terminée ».
- **Recommandation** : dans `SKILL.md` 0.1 et `greffier.md`, lister les mêmes endroits, champ `statut` compris. Ajouter une note sur le cas de T0.2.

## 5. Ce qui est clair

- **Qui pousse, ouvre la PR et fusionne** : Alexandre, dans toutes les sources (`CLAUDE.md`, Méthode, ADR-0009, ADR-0044, `SKILL.md`). Les agents ne poussent jamais et ne committent pas.
- **Nom de branche et journal** : `docs/<nom>` et une entrée datée, dans les trois sources qui en parlent.
- **Les interdits d'une branche `docs/`** (ADR-0044 § 4) : liste nette et motivée.
- **Les fichiers de `.claude/` sont déposés par Alexandre** : concordant entre la règle 7 de `CLAUDE.md`, ADR-0044 § 3, Agents et orchestration et `SKILL.md`.
- **`integrite` hors tranche** : comportement identique dans `ci.yml`, `tools/README.md`, la fiche de T0.3 et ADR-0044. L'ADR dit lui-même que le périmètre gelé n'est alors vérifié par aucun contrôle.
- **Règle de prudence générale** : « si elle est muette ou contradictoire, demander plutôt que deviner » (`CLAUDE.md` l. 3). Elle donne à l'agent une conduite par défaut dans les cas 2 et 6.
- **« Livrée » et « terminée »** sont définis au glossaire, et les deux consignes préparées (greffier et skill) sont alignées sur cette définition.

## 6. Corrections rapides

1. `CLAUDE.md`, « Git », ligne `docs/` : ajouter « PR », le périmètre en une phrase et le chemin complet d'ADR-0044 (D4).
2. `conception/00 Accueil.md` : ajouter un lien « Documentation hors tranche : [[ADR-0044 Changements de documentation hors tranche]] » et un avertissement dans l'encadré « Statut » (D2, D10).
3. `conception/04 Méthode/Agents et orchestration.md`, rubrique « Mise en œuvre », puce Git : renvoyer à ADR-0044 (D10).
4. `conception/01 Vision/Glossaire.md` : ajouter « Branche `docs/` », « Décision » (renvoi provisoire à ADR-0044 § 5) ; corriger « PR » et « Orchestrateur » (D1, D3, D9).
5. `conception/06 Décisions/Décisions.md` : ADR-0026 « complétée par ADR-0044 » ; ADR-0009 idem ; ajouter « modifiée » aux statuts (D6, D10).
6. ADR-0044 § 4 : « tout l'en-tête YAML, y compris `description` » ; une règle par défaut pour les fichiers non listés (D4, D5).
7. ADR-0044 § 1 : « la PR attend les six contrôles obligatoires ; `integrite` y est sans objet » (D8).
8. `CLAUDE.md`, « Git » : « la fusion vaut porte 3 » devient « la fusion d'une PR de tranche vaut porte 3 » (D9).
9. `SKILL.md` 0.1 et `greffier.md` Mission 1 : même liste d'endroits pour « terminée », champ `statut` compris. Ces fichiers sont déposés par Alexandre (D11).

## 7. Hors périmètre, à signaler

- Sur une PR `docs/`, rien n'empêche mécaniquement de toucher un fichier gelé. Un contrôle de chemins par préfixe de branche fermerait ce trou, mais c'est un choix de fond.
- Écrire « terminée » seulement à l'ouverture de la tranche suivante rend le vault faux en permanence pour la dernière tranche fusionnée. Le choix lui-même mérite d'être revu.
- Une branche `docs/` fusionnée pendant une tranche ouverte peut forcer une nouvelle porte, si la PR de la tranche entre en conflit et qu'il faut fusionner `main` dans la branche.

---

## Annexe : brief transmis à l'auditeur

Instantané audité : branche `docs/clarte-vault`, commit `2c04b9f` (21 décembre 2026), plus deux fichiers de `.claude/` préparés mais pas encore déposés dans le dépôt : `.claude/agents/greffier.md` et `.claude/skills/tranche/SKILL.md`. La copie contient leur version préparée. Elle contient aussi `conception/`, `CLAUDE.md`, `libs/core/CLAUDE.md`, `tools/README.md` et `.github/workflows/ci.yml`.

### 1. Ton rôle

Tu es un **auditeur indépendant**. Tu n'as pas participé à la conception de ce projet et tu ne connais rien de son historique en dehors de ce que tu vas lire. Tu audites la **clarté** de la documentation, pas la qualité des choix qu'elle décrit.

Le projet : Biome, une simulation de vie artificielle en C++, développée par une seule personne, Alexandre, avec des agents IA orchestrés. Sa conception est tenue dans un vault Obsidian en français (`conception/`). Le travail est découpé en tranches, chacune avec sa branche, sa fiche et ses portes de validation.

La question à laquelle tu réponds :

> **Un agent à qui l'on demande de corriger ou de compléter la documentation, en dehors de toute tranche, sait-il, en lisant seulement le dépôt, ce qu'il a le droit de faire, comment le faire, qui valide, et où s'arrêter, sans deviner et sans voir son travail refusé ?**

### 2. Ce que tu juges, et ce que tu ne juges pas

Tu juges :
- **Trouvabilité** : depuis `CLAUDE.md` et `conception/00 Accueil.md`, combien de lectures faut-il pour trouver la règle ?
- **Source unique et cohérence** : la règle est-elle écrite à un seul endroit, ou répétée de façon concordante ? Contredit-elle une autre règle (sur les tranches, le périmètre gelé, les dépôts par Alexandre, les ADR, les statuts) ?
- **Concordance avec ce qui s'exécute** : ce que la documentation dit de la CI correspond-il à `.github/workflows/ci.yml` ?
- **Frontières** : sait-on ce qui relève d'une correction de documentation, et ce qui est une décision ou un changement qui demande une tranche ?
- **Vocabulaire** : les termes employés sont-ils définis et constants ?

Tu ne juges pas :
- la pertinence des choix (faut-il une branche de documentation, une PR, un journal) ;
- le code, les tests, la faisabilité du projet.

Si un problème de clarté révèle à ton avis un problème de fond, signale-le en une phrase dans une rubrique à part (« Hors périmètre, à signaler »).

### 3. Ce que tu lis

La copie, en lecture seule, est sous `/home/claude/audit-clarte-2/biome/`. Les chemins ci-dessous partent de cette racine.

Points d'entrée : `CLAUDE.md`, puis `conception/00 Accueil.md`. Navigue comme le ferait un agent qui découvre le dépôt avec une demande de correction : note ce que tu cherches, où tu le trouves, et ce qui te fait trébucher.

Notes et fichiers directement concernés (liste non limitative) :
- `CLAUDE.md`
- `conception/04 Méthode/Méthode de développement.md` (en particulier « Gestion de configuration », « Après la porte : le périmètre gelé »)
- `conception/04 Méthode/Agents et orchestration.md`
- `conception/06 Décisions/Décisions.md` et les ADR sur la méthode, le dépôt, le périmètre gelé et la documentation (repère-les par leur titre)
- `conception/01 Vision/Glossaire.md`
- `conception/Journal de conception.md` (les entrées récentes)
- `conception/05 Paliers/Palier 0 - Fondations.md` (statuts des tranches)
- `.claude/agents/*.md`, `.claude/skills/tranche/SKILL.md`
- `.github/workflows/ci.yml` (job `integrite`), `tools/README.md`

Les fiches de tranche (`conception/07 Tranches/`) sont très longues : ne les lis pas en entier, cherche ce dont tu as besoin.

**À ne pas lire** : `conception/09 Audits/`, `conception/08 Références/`, le code.

### 4. Méthode : des cas concrets

Le cœur de l'audit est un test. Pour chacun des cas ci-dessous, réponds **à partir de la documentation seule** :
- ce que l'agent doit faire (branche, fichiers, journal, PR, qui valide, qui dépose) ;
- où la documentation le dit (fichiers et rubriques) ;
- un niveau : **directe**, **dispersée**, **ambiguë**, **contradictoire** ou **introuvable** ;
- s'il risque d'être refusé, et par quoi (un contrôle de la CI, une règle écrite, Alexandre).

Cas :
1. Corriger une faute et un lien cassé dans une note de modèle (`conception/03 Modèles/`).
2. Le glossaire et une note de méthode donnent deux sens différents à un même terme.
3. Une consigne en prose d'un agent (`.claude/agents/<rôle>.md`) contredit une règle déjà décidée dans la méthode.
4. La PR d'une tranche vient d'être fusionnée : passer la tranche à « terminée » dans la note du palier et le journal.
5. Alexandre vient de prendre une décision en conversation, hors de toute tranche : l'écrire dans le vault.
6. En corrigeant le vault, l'agent remarque qu'un ADR accepté décrit une règle qui n'est plus appliquée.
7. Corriger une phrase de `tools/README.md`.
8. Changer le modèle (`model:`) d'un agent dans `.claude/agents/<rôle>.md`.
9. Avant de commencer : comment l'agent sait-il quel est l'état à jour de `main` et des tranches ?

Ajoute les cas que tu jugerais naturels et qui manquent.

Puis réponds à ces questions transverses :
- T1. Où est la frontière entre « corriger un texte » et « changer une décision » ? Est-elle assez nette pour qu'un agent s'arrête au bon moment ?
- T2. Ce que la documentation dit du contrôle `integrite` sur une branche hors tranche correspond-il à `ci.yml` ?
- T3. Les règles sur les branches hors tranche sont-elles cohérentes entre `CLAUDE.md`, la méthode, l'ADR qui les fixe, les consignes des agents et `SKILL.md` ?
- T4. Les statuts « livrée » et « terminée », et qui les écrit, sont-ils définis de la même façon partout ?

### 5. Ce que tu rends

Un rapport en Markdown, en français, écrit dans `/home/claude/audit-clarte-2/rapport.md`. Vise 1 500 à 3 000 mots. Structure :

1. **Verdict** (5 lignes au plus).
2. **Parcours** : comment tu as cherché, où tu as trébuché.
3. **Tableau des cas** : cas → ce que l'agent doit faire → où → niveau → risque de refus. Puis les réponses à T1 à T4.
4. **Constats**, numérotés `D1`, `D2`… Pour chacun : gravité (**bloquant** : un agent agirait mal ou serait refusé ; **gênant** ; **mineur**), fichiers avec leur chemin exact depuis la racine et la rubrique, le constat, et une recommandation concrète (quoi changer, dans quel fichier). Pour une contradiction : **les deux passages cités**, chacun avec son chemin ; sinon ce n'est pas un constat.
5. **Ce qui est clair**.
6. **Corrections rapides** (moins de dix minutes chacune).
7. **Hors périmètre, à signaler** (facultatif).

Distingue ce que tu as **constaté** (avec la source) de ce que tu **juges**. Ne cite pas de code C++.

### 6. Contraintes

- **Lecture seule.** Ne modifie, ne crée et ne supprime aucun fichier de la copie. Aucune commande git. Le seul fichier que tu écris est `/home/claude/audit-clarte-2/rapport.md`.
- N'utilise aucun outil dont le nom commence par `mcp__remote-devices__`. Pas de recherche web. Ne lance aucun autre agent.
- Ton dernier message est un résumé de dix lignes au plus : le verdict, le nombre de constats par gravité, et le chemin du rapport.
