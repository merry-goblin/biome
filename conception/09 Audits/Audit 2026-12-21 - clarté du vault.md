---
tags: [audit]
date: 2026-12-21
auteur: auditeur indépendant (agent IA sans contexte de conception)
perimetre: commit 430156b (branche tranche/T0.15-dette-garde-fous) ; paliers et agents
---
# Audit 2026-12-21 - clarté du vault

Audit de clarté demandé par Alexandre sur deux sujets : les paliers et leurs étapes intermédiaires ; les agents, leurs rôles et leurs permissions. Suites : corrections rapides et décisions d'Alexandre sur la branche `docs/clarte-vault` (voir [[Journal de conception]], 2026-12-21), puis [[Audit 2026-12-21 - documentation hors tranche]] et [[ADR-0044 Changements de documentation hors tranche]].

Instantané audité : commit `430156b` (branche `tranche/T0.15-dette-garde-fous`), copie sous `/home/claude/audit-clarte/biome/`. Les chemins ci-dessous partent de la racine du dépôt. `conception/09 Audits/` n'a pas été lu.

## 1. Verdict

- **A (paliers et tranches) : clair sur le fond, gênant dans la forme.** La feuille de route, le diagramme du palier 0 et les encadrés datés répondent à presque tout. Mais l'avancement n'a pas de source unique (l'accueil est périmé), la porte unique a plusieurs numéros, et le vocabulaire du découpage est incomplet.
- **B (agents) : clair pour les six agents spécialisés, insuffisant pour l'orchestrateur et la gouvernance.** Le rôle de l'orchestrateur et le partage entre écrire et valider sont surtout dans `.claude/skills/tranche/SKILL.md`. Pour la plupart des interdits, on ne sait pas s'ils sont bloqués, vérifiés après coup ou seulement demandés.
- **Les trois problèmes les plus gênants** : la règle des exceptions au périmètre gelé, réservée à l'« outillage », contredit ADR-0041 et la pratique de T0.3, classée « fondations » (C2) ; aucune hiérarchie entre les notes, et des ADR dépassés sans marque (C6) ; le rôle de l'orchestrateur et le pouvoir de valider sont absents du vault (C7, C9).

## 2. Parcours

Parti de `conception/00 Accueil.md`, j'ai d'abord trébuché sur l'encadré « Statut » (« T0.1 est terminée »), alors que la note du palier 0 compte cinq tranches terminées. La feuille de route se lit bien. Dans `conception/05 Paliers/Palier 0 - Fondations.md`, il faut parcourir près de 400 lignes pour reconstituer les statuts. Les sections n'y suivent ni l'ordre des numéros ni l'ordre d'exécution (T0.14, T0.15 et T0.16 avant T0.4). Pour le nombre de portes, j'ai dû recouper la méthode, le glossaire, les en-têtes de fiches et `SKILL.md`. Côté agents, `Agents et orchestration.md` donne vite les rôles spécialisés. L'orchestrateur, lui, tient en une ligne, et le comportement propre à la phase B ne figure que dans les fiches T0.4 et T0.15. Les fiches (15 000 à 20 000 mots) ont de bonnes synthèses, mais elles portent des règles qu'on ne trouve nulle part ailleurs.

## 3. Tableau des questions

| # | Réponse trouvée | Où | Niveau |
|---|---|---|---|
| A1 | P0 à P11 et explorations E1 à E4 ; P0 en cours | `Feuille de route.md` ; `00 Accueil.md` | directe |
| A2 | Palier, tranche, porte et voie d'exploration sont définis ; étape, phase, jalon, nature, statuts ne le sont pas ; « porte » sert aussi au niveau du palier | `Glossaire.md` | ambiguë (C5) |
| A3 | Objectif, phénomènes et critères par palier ; fin : DoD d'un palier (et T0.13 pour P0) | `Feuille de route.md` ; `Méthode de développement.md` | dispersée |
| A4 | Diagramme et dépendances clairs ; statuts en encadrés, rien pour T0.6 à T0.13 ; T0.16 absente du diagramme | `Palier 0 - Fondations.md` | dispersée (C3) |
| A5 | Le numéro donne le palier, pas l'ordre ; ajouts et suppressions expliqués au cas par cas, sans règle générale | `Palier 0 - Fondations.md` | dispersée |
| A6 | Modèle : trois portes ; outillage et fondations : « une seule porte », mais la fusion « vaut porte 3 » ; porte unique numérotée 1 ou 2 | méthode, glossaire, en-têtes des fiches | contradictoire (C1) |
| A7 | DoD d'une tranche et d'un palier | `Méthode de développement.md` | directe |
| A8 | Pas de source déclarée ; accueil périmé ; journal et note du palier divergent sur T0.15 | accueil, palier, journal | contradictoire (C3, C14) |
| A9 | P1 à P8 suffisants (seuils après exploration, découpage de P2 annoncé) ; P9 à P11 incomplets sans annonce | `Feuille de route.md` | dispersée (C12) |
| A10 | Section 6 « Dette identifiée » avec destination ; reports écrits dans la tranche d'accueil ; pas de vue d'ensemble | méthode, fiches, palier | dispersée (C13) |
| A11 | Aucune règle dans le vault (seulement `CLAUDE.md` : « la conception fait foi… ») | — | introuvable (C6) |
| A12 (ajoutée) Prochaine tranche ? | Non fixée : T0.16 « à confirmer », T0.6 à T0.8 possibles ; décision d'Alexandre, annoncée | `Palier 0 - Fondations.md` | dispersée |
| A13 (ajoutée) Qui fixe la nature d'une tranche ? | La note du palier la donne ; l'architecte l'« indique » ; qui valide n'est pas dit | palier ; `.claude/agents/architecte.md` | ambiguë (C9) |
| B1 | Sept agents, l'orchestrateur, trois agents futurs ; Alexandre absent du tableau ; « agent » inclut ou non l'orchestrateur | `Agents et orchestration.md` | ambiguë (C7) |
| B2 | Mission, lecture, production et interdit en une ligne ; modèles réduits à un principe | `Agents et orchestration.md` | dispersée (écarts 2, 8 à 11) |
| B3 | Ordre donné pour le cycle de modèle ; chercheur placé nulle part ; transmissions par la fiche | `Méthode de développement.md` | dispersée |
| B4 | Explicite pour trois règles seulement | `Agents et orchestration.md`, ADR-0042 | introuvable pour le reste (C8) |
| B5 | Mode : clair (réglages inactifs en conversation). Phase : comportement de la phase B dans les fiches seulement | `Agents et orchestration.md` ; fiches T0.4 et T0.15 | dispersée (C10, C11) |
| B6 | L'orchestrateur committe, « Claude crée la branche », Alexandre pousse, ouvre et fusionne la PR et dépose `.claude/` et `.github/` | méthode, agents, ADR-0009 | dispersée mais cohérente |
| B7 | Test faux, trois allers-retours de revue : renvoi à Alexandre ; pas de tableau de décisions | `Méthode de développement.md` | dispersée (C9) |
| B8 | Oui pour les agents ; ADR-0026 et ADR-0008 dépassés sans marque | `Agents et orchestration.md`, `06 Décisions/` | ambiguë (C6) |
| B9 | Voir la section 5 | — | — |
| B10 | Vault : « sauter une porte » interdit, seul à committer ; le reste est dans `SKILL.md` | `Agents et orchestration.md` | dans le dépôt, pas dans le vault (C7) |
| B11 | Acceptation d'un ADR, modification d'une spécification validée, fin de palier : aucune règle | — | introuvable (C9) |
| B12 | A→B « deux tranches bien déroulées » ; B→C « sans retouche significative » ; retour en arrière non prévu | `Agents et orchestration.md` | ambiguë (C10) |
| B13 (ajoutée) Quel mode pour la prochaine tranche ? | La production est dite en Claude Code ; T0.4 et T0.15 faites en conversation sans critère écrit | agents ; fiches | ambiguë (C11) |
| B14 (ajoutée) Que fait Alexandre lui-même ? | Pousser, ouvrir et fusionner la PR, déposer les fichiers, essai à blanc, réglages de `main` : liste éclatée | méthode, ADR, `SKILL.md` | dispersée |

## 4. Constats

### C1 — La porte unique a plusieurs numéros
- **Gravité** : gênant. **Sujet** : A.
- **Fichiers** : `conception/05 Paliers/Palier 0 - Fondations.md` (« Conventions de travail du palier ») ; `conception/01 Vision/Glossaire.md` (« PR ») ; en-têtes de `conception/07 Tranches/T0.2 - Agents et procédure.md` et `conception/07 Tranches/T0.3 - Garde-fous.md`.
- **Constat** : une tranche d'outillage ou de fondations a « une seule porte », mais sa fusion « vaut porte 3 ». Elle a donc une ou deux portes selon la lecture. Le numéro de la porte unique varie :
  - T0.2 : « porte1: 2026-12-09 (spécification du palier 0) » et « porte2: sans objet (tranche d'outillage) » ;
  - T0.3 : « porte1: sans objet (tranche de fondations : porte unique, voir porte2) ».
  
  « Porte 1 » désigne aussi une validation de palier (« Points soumis à la porte 1 (validés le 2026-12-09) »), notion que la méthode ne définit pas.
- **Recommandation** : écrire une phrase de référence dans `Méthode de développement.md` (« Natures de tranche et portes »), par exemple « outillage et fondations : porte 2 (unique, couvre la spécification), puis porte 3 (fusion) ». La reprendre dans le glossaire et le gabarit de tranche. Définir la « porte de palier » si elle est voulue.

### C2 — Exceptions au périmètre gelé : réservées à l'outillage, ou ouvertes à toute tranche ?
- **Gravité** : gênant. **Sujet** : A et B. **Localisation** : dans le vault, mais contradictoire.
- **Passages** :
  - `conception/04 Méthode/Méthode de développement.md`, « Après la porte : le périmètre gelé » : « Une tranche d'outillage dont le travail porte sur des fichiers gelés les déclare à la porte » ;
  - `conception/06 Décisions/ADR-0041 Périmètre gelé et exceptions déclarées à la porte.md`, « Décision » 2 : « Quand l'implémentation d'une tranche porte elle-même sur des fichiers gelés, l'architecte les liste… » ;
  - `conception/05 Paliers/Palier 0 - Fondations.md`, « Conventions » : « T0.3 à T0.13 sont des tranches de fondations ». Or l'en-tête de `07 Tranches/T0.3 - Garde-fous.md` porte `nature: fondations` et 13 fichiers dans `porte2_exceptions`.
- **Constat** : la méthode, la règle 2 de `CLAUDE.md` et `implementeur.md` réservent le mécanisme à l'outillage. ADR-0041 l'ouvre à toute tranche, et la première tranche qui l'a utilisé est de « fondations ». Un architecte qui spécifie une tranche de fondations ne sait pas s'il peut déclarer des exceptions.
- **Recommandation** : choisir une formulation et l'aligner dans ADR-0041, la méthode, `CLAUDE.md` et le gabarit ; ou reclasser T0.3 en « outillage ».

### C3 — L'avancement n'a pas de source unique, et l'accueil est périmé
- **Gravité** : gênant. **Sujet** : A.
- **Fichiers** : `conception/00 Accueil.md` (« Statut ») ; `conception/05 Paliers/Palier 0 - Fondations.md`.
- **Constat** : l'accueil dit « T0.1 est terminée ; la conception a été révisée le 2026-12-11 ». La note du palier donne T0.2, T0.3, T0.14 et T0.4 terminées, et T0.15 livrée le 2026-12-21. Elle n'a pas de tableau récapitulatif. Ses sections (T0.1, T0.2, T0.3, T0.14, T0.15, T0.16, T0.4…) ne suivent ni les numéros ni l'exécution. T0.6 à T0.13 n'ont aucun statut écrit.
- **Recommandation** : en tête de la note du palier, un tableau « tranche → nature → statut → date → fiche », déclaré source de l'avancement. Dans l'accueil, se limiter à « Palier 0 en cours » avec un lien vers ce tableau.

### C4 — Qui marque une tranche « terminée », et quand ?
- **Gravité** : gênant. **Sujet** : A et B. **Localisation** : dans le vault, mais ambigu.
- **Passages** :
  - `conception/05 Paliers/Palier 0 - Fondations.md`, T0.15 : « Elle sera « terminée » à la fusion de la PR (porte 3). » ;
  - `.claude/agents/greffier.md`, « Mission » 1 : « marquer la tranche « terminée » avec la date et le commit », à faire « juste avant la porte 3 » ;
  - `conception/04 Méthode/Agents et orchestration.md`, tableau : le greffier lit le « diff fusionné », alors que la méthode place la clôture (étape 8) avant la fusion (étape 9).
- **Constat** : la distinction « livrée » (clôture) / « terminée » (fusion) existe dans la pratique mais n'est écrite nulle part comme règle. Personne n'est chargé de passer la note du palier et le journal à « terminée » après la fusion : `SKILL.md` (étape 0) ne confie à l'orchestrateur que la ligne « Porte 3 » de la fiche.
- **Recommandation** : définir les deux statuts dans le glossaire. Corriger le tableau (« diff de la branche »), et nommer qui écrit « terminée » après la fusion.

### C5 — Le vocabulaire du découpage est incomplet ou ambigu
- **Gravité** : gênant. **Sujet** : A.
- **Fichiers** : `conception/01 Vision/Glossaire.md` ; `conception/05 Paliers/Feuille de route.md` ; `conception/08 Références/Précision de sin et cos.md`.
- **Constat** : le glossaire ne définit pas « nature », « phase » (A, B, C), « jalon » (deux emplois dans la feuille de route), « porte unique », « commit de la porte », « périmètre gelé », « dette », ni les statuts de tranche (« spécification », « livrée », « terminée », « close », « proposée », « supprimée »). « Étape » désigne tantôt un palier (« Étape majeure de la feuille de route »), tantôt une étape de tranche. Les identifiants E1 à E4 désignent les explorations, mais aussi des « essais » de la fiche de référence (« Essai E1 : sous Windows… »), et T0.15 cite « l'essai E1 de [[Précision de sin et cos]] ».
- **Recommandation** : compléter le glossaire, y compris la liste des statuts ; réserver « étape » aux étapes d'une tranche ; renommer les essais de la fiche de référence.

### C6 — Pas de hiérarchie entre notes ; des ADR dépassés sans marque
- **Gravité** : gênant. **Sujet** : A et B.
- **Passages** :
  - `conception/06 Décisions/ADR-0026 Méthode révisée après audit.md`, § 2 : la CI échoue « si le nombre de tests découverts diminue » ;
  - `conception/06 Décisions/ADR-0041 …`, « Décision » 3 : la CI « compare les noms des tests découverts », et ADR-0041 dit seulement « compléter » ADR-0026 ;
  - `conception/06 Décisions/Décisions.md` : « (modifiée par ADR-0025) » figure à la ligne d'ADR-0007, rien à celle d'ADR-0026. ADR-0008 garde « Trois portes de validation humaine » sous un simple encadré « Complétée ».
- **Constat** : le vault ne dit nulle part quelle note fait foi en cas de divergence. Un lecteur d'ADR-0026 retient des règles qui ne sont plus en vigueur (nombre de tests, liste réduite de fichiers interdits à l'implémenteur).
- **Recommandation** : une rubrique « Quelle note fait foi » dans l'accueil ou la méthode. Par exemple : méthode et agents pour les règles ; note de palier pour l'avancement ; ADR pour le pourquoi ; journal et fiches comme historique. Ajouter le statut « modifiée par » à l'index, et des encadrés dans ADR-0026 et ADR-0008.

### C7 — L'orchestrateur est presque absent du vault
- **Gravité** : gênant. **Sujet** : B. **Localisation** : dans le dépôt mais pas dans le vault.
- **Fichiers** : `conception/04 Méthode/Agents et orchestration.md` ; `.claude/skills/tranche/SKILL.md` (« Règles de l'orchestrateur », « Mise en service » 3).
- **Constat** : le vault donne à l'orchestrateur une mission, un interdit (« sauter une porte ») et le droit de committer. Il ne dit pas :
  - qui il est : la session principale, non bloquée, qui peut lire `src/` ;
  - ce qu'il écrit : la branche, `porte2_commit`, la ligne « Porte 3 », les « Consignes transmises » ;
  - ce qui lui est interdit : déclarer une porte sans réponse explicite, corriger un agent, pousser ;
  - quand il s'arrête : test contesté, trois allers-retours, tranche à exceptions, PC injoignable.
  
  Le mot « agent » flotte : l'orchestrateur figure dans le tableau « Les agents », mais « Aucun agent ne peut lancer d'autres agents » et « seul l'orchestrateur committe (les agents ne modifient ni l'index…) » le mettent à part. La méthode et ADR-0009 disent « Claude » (« Claude crée la branche et committe ») là où les autres notes disent « orchestrateur ».
- **Recommandation** : une rubrique « L'orchestrateur » (ce qu'il peut faire, ce qu'il ne peut pas faire, quand il s'arrête) qui renvoie à `SKILL.md`. Définir « agent » et « orchestrateur » dans le glossaire. Ajouter Alexandre au tableau des rôles.

### C8 — On ne sait pas comment chaque interdit est tenu
- **Gravité** : gênant. **Sujet** : B. **Localisation** : absent partout pour la plupart des interdits.
- **Fichiers** : `conception/04 Méthode/Agents et orchestration.md` ; ADR-0042, décision 11.
- **Constat** : trois règles sont qualifiées : les blocages (hook, puis « la CI reste le juge pour l'implémenteur, la revue pour le rédacteur ») et la règle git, « non bloquée par un hook ». Rien n'est dit pour :
  - l'architecte qui « n'écrit pas d'implémentation », alors qu'il écrit des squelettes dans `src/` sans hook ;
  - le relecteur, qui dispose de l'outil Edit ;
  - le validateur, dont les critères sont protégés en pratique par le contrôle du périmètre gelé, sans que le lien soit écrit ;
  - l'implémenteur hors de sa brique, le greffier sans ADR, l'interdiction de pousser, l'orchestrateur et les portes.
- **Recommandation** : ajouter une colonne « Tenu par » (hook, job de CI, revue, consigne seule) au tableau des agents.

### C9 — Le droit d'écrire et le pouvoir de valider ne sont pas séparés
- **Gravité** : gênant. **Sujet** : B. **Localisation** : absent partout comme règle ; visible seulement dans les ADR et les fiches.
- **Fichiers** : `conception/04 Méthode/Méthode de développement.md` ; `conception/06 Décisions/Décisions.md` ; `.claude/agents/architecte.md` (« Interdits ») ; fiche T0.15, section 6 (consigne 2 au greffier).
- **Constat** :
  - l'architecte rédige un ADR « proposée » ; son acceptation se lit seulement dans des encadrés (« Acceptée à la porte de T0.3 », « acceptée … à la clôture de T0.14 ») ou dans une consigne au greffier (ADR-0043) ;
  - `architecte.md` permet de modifier une spécification validée « en le signalant », et le vault n'en dit rien ;
  - le vault ne dit pas qui valide la nature d'une tranche, les destinations de dette « proposées » ou la fin d'un palier (la DoD d'un palier ne nomme personne).
- **Recommandation** : un tableau « Qui propose, qui décide » dans la méthode, couvrant ADR, spécification, nature, critères, dette, statuts, fin de palier et phases.

### C10 — Phases A, B, C : le comportement est dans les fiches, et les critères ne se vérifient pas
- **Gravité** : gênant. **Sujet** : B. **Localisation** : dans le vault, mais dispersé ; le retour en arrière est absent partout.
- **Passages** :
  - `conception/04 Méthode/Agents et orchestration.md`, « Montée en puissance » : A→B « après deux tranches consécutives bien déroulées » ; B→C « quand les tranches arrivent propres sans retouche significative » ;
  - `conception/07 Tranches/T0.4 - Géométrie, unités, identifiants.md`, « Synthèse » : « Phase B : le rédacteur de tests suit les recommandations ci-dessous ; tu les confirmes ou les changes à la porte » (de même dans T0.15).
- **Constat** : la règle de la phase B change le sens de la porte, mais elle n'est écrite ni dans la méthode, ni dans la note des agents, ni dans `SKILL.md`. « Bien déroulées » et « retouche significative » ne sont pas définis. ADR-0026 § 8 omet l'accord d'Alexandre, que `SKILL.md` exige. Aucun retour en phase A n'est prévu.
- **Recommandation** : décrire dans `Agents et orchestration.md` ce que change chaque phase, avec un critère observable par passage et une ligne sur le retour en arrière.

### C11 — Mode d'exécution : la règle écrite ne correspond pas à la pratique
- **Gravité** : gênant. **Sujet** : B. **Localisation** : dans le vault, mais ambigu.
- **Passages** :
  - `conception/04 Méthode/Agents et orchestration.md`, « Où tournent les agents » : Claude Code sert à la « **production des tranches** » ;
  - `conception/07 Tranches/T0.4 - Géométrie, unités, identifiants.md`, section 1 : « Le blocage de l'implémenteur dans Claude Code ne gêne donc pas cette tranche ; le mode prévu reste la conversation reliée au PC ».
- **Constat** : toutes les tranches produites l'ont été en conversation, même T0.4, que rien n'y obligeait. La note limite la conversation au « rodage du palier 0 » sans dire ce qui met fin au rodage. Pour les fichiers de `.claude/` et `.github/`, le vault invoque une limite technique, alors que la règle 7 de `CLAUDE.md` en fait une règle générale.
- **Recommandation** : écrire le critère de choix du mode, et dire si le dépôt par Alexandre vaut dans les deux modes.

### C12 — Paliers futurs et explorations : quelques trous non annoncés
- **Gravité** : mineur. **Sujet** : A.
- **Fichiers** : `conception/05 Paliers/Feuille de route.md` ; `conception/_gabarits/Gabarit palier.md`.
- **Constat** : « Chaque palier a des phénomènes attendus… et des critères d'acceptation ». P9 n'a pas de critères ; P10 et P11 n'ont ni phénomènes ni critères, sans annonce (contrairement à P2). E3 et E4 manquent au diagramme. Le gabarit de palier n'a pas de rubrique « Phénomènes attendus ».
- **Recommandation** : ajouter « critères fixés à la spécification du palier » sous P9 à P11 ; compléter le diagramme et le gabarit.

### C13 — La dette n'a pas de vue d'ensemble
- **Gravité** : mineur. **Sujet** : A.
- **Fichiers** : `conception/05 Paliers/Palier 0 - Fondations.md` (T0.6 « Reports de T0.4 », T0.12 dernière puce, T0.16) ; `Méthode de développement.md` (DoD).
- **Constat** : la règle (une destination par élément) est claire, mais les reports sont noyés dans le contenu des tranches d'accueil. La confirmation des destinations « proposées » ne se lit que dans le journal. La DoD d'une tranche ne mentionne pas la dette.
- **Recommandation** : une colonne « dette reçue » dans le tableau proposé en C3 ; ajouter la dette à la DoD.

### C14 — Notes périmées ou contradictoires sur l'état de T0.15 et de la méthode
- **Gravité** : mineur. **Sujet** : A et B.
- **Passages** :
  - `conception/Journal de conception.md`, 2026-12-21 : « …l'essai à blanc des blocages sont à faire sur la PR. » ;
  - `conception/05 Paliers/Palier 0 - Fondations.md`, T0.15 : « Essai à blanc des blocages réussi le 2026-12-21. »
  
  La section 6 de la fiche T0.15 contient les deux versions. D'autres phrases sont restées en l'état : dans la note du palier, sous T0.2, « Les critères ci-dessous se cochent avec la clôture de T0.3 », alors qu'ils sont cochés. L'en-tête de `Agents et orchestration.md` affiche « validé (révisé le 2026-12-11 après l'audit) », alors que le journal signale deux mises à jour depuis (2026-12-15 et 2026-12-21). Même chose pour la méthode et la stratégie de tests.
- **Recommandation** : corriger le journal et la fiche. Dater l'en-tête des notes de méthode à chaque clôture (« révisé le …, T0.x »), tâche à ajouter à la mission du greffier.

### C15 — La note du palier mélange spécification et historique
- **Gravité** : mineur. **Sujet** : A.
- **Fichier** : `conception/05 Paliers/Palier 0 - Fondations.md` (4 740 mots).
- **Constat** : l'encadré de T0.15 aligne quatre hashes de commit et six faits datés en un seul paragraphe. Le « Contenu » de T0.3 décrit encore le contrôle par « nombre de tests découverts » ; la correction n'apparaît que dans l'encadré.
- **Recommandation** : garder dans l'encadré statut, date, PR et lien vers la fiche, et renvoyer le reste à la fiche et au journal.

## 5. Écarts entre le vault et les fichiers en vigueur (B9)

| # | Le vault dit | Le fichier en vigueur dit | Fichiers |
|---|---|---|---|
| 1 | « Terminée » à la fusion ; le greffier lit le « diff fusionné » | Le greffier agit « juste avant la porte 3 » et marque la tranche « terminée » | `Palier 0 - Fondations.md`, `Agents et orchestration.md` / `.claude/agents/greffier.md` |
| 2 | Modèles : un principe, sans l'implémenteur ni le validateur | `opus` (architecte, chercheur, rédacteur, relecteur), `sonnet` (greffier), `inherit` (implémenteur, validateur) | `Agents et orchestration.md` / `.claude/agents/*.md` |
| 3 | ADR-0041 : toute tranche peut déclarer des exceptions | « Seule exception : une tranche d'outillage… » ; « Dans une tranche d'outillage, le blocage ignore `porte2_exceptions` » | ADR-0041 / `CLAUDE.md` (règle 2), `implementeur.md` |
| 4 | Orchestrateur : un seul interdit | Six règles (porte sans réponse explicite, ne jamais pousser ni fusionner, ne pas corriger un agent, consignes écrites d'abord, seul à committer) | `Agents et orchestration.md` / `SKILL.md` |
| 5 | En conversation, « le relecteur et le contrôle d'intégrité de la CI » remplacent les blocages | L'orchestrateur aussi : « vérifie toi-même l'intégrité avant chaque porte » | `Agents et orchestration.md` / `SKILL.md` |
| 6 | `.claude/` et `.github/` : limite des outils distants | Règle générale : « préparées par les agents mais appliquées par Alexandre » | `Agents et orchestration.md` / `CLAUDE.md` (règle 7) |
| 7 | Phase B après deux tranches réussies (ADR-0026 § 8) | « …et qu'Alexandre l'accepte » | ADR-0026 / `SKILL.md` |
| 8 | Relecteur : rapport « bloquant ou non » | Trois niveaux (Bloquant, À corriger, Suggestion) ; Edit autorisé, Write refusé | `Agents et orchestration.md` / `relecteur.md` |
| 9 | Architecte : interdit « écrire de l'implémentation » | Trois interdits, dont modifier une spécification validée « sans le signaler » ; écrit les squelettes de `src/` | `Agents et orchestration.md` / `architecte.md` |
| 10 | Greffier : interdit « changer une décision sans ADR » | S'y ajoute « Modifier du code, des tests ou des scénarios » | `Agents et orchestration.md` / `greffier.md` |
| 11 | Validateur : rien sur ses rapports (sauf la note du palier, T0.12) | Pas d'outil Write ; rapports dans `scenarios/rapports/` par Bash ou par l'outil de campagne | `Agents et orchestration.md` / `validateur.md` |
| 12 | Phase B : le rédacteur suit les recommandations (fiches seulement) | Rien dans `SKILL.md` | fiches T0.4 et T0.15 / `SKILL.md` |
| 13 | Gabarit : `porte1`, `porte2_commit`, `porte3` | Les fiches T0.3 à T0.15 ont aussi `porte2` (date) et une ligne « Pilotage / Mode d'exécution » | `_gabarits/Gabarit tranche.md` / fiches |

Points vérifiés et conformes : les blocages de l'implémenteur et du rédacteur et leurs conditions ; « aucun agent ne peut lancer d'autres agents » (`disallowedTools: Agent`) ; les règles git ; les trois allers-retours de revue ; le circuit d'un test contesté ; les consignes écrites et les réponses anticipées ; les contrôles obligatoires de `main`.

## 6. Ce qui est clair, à garder tel quel

- `Feuille de route.md` : un paragraphe par palier, avec « Phénomènes attendus » et « Critères », et le tableau des explorations.
- `Palier 0 - Fondations.md` : le diagramme des tranches (vérifié lien par lien, confirmé par la phrase de dépendances), T0.5 supprimée mais conservée avec sa raison, et les encadrés datés qui renvoient à la fiche.
- `Agents et orchestration.md`, paragraphe « Blocages » : ce qui est bloqué, à quelles conditions et avec quelles limites.
- Les règles git, identiques dans `CLAUDE.md`, la méthode, la note des agents, ADR-0042 et `SKILL.md`.
- `Méthode de développement.md` : « Si un test est faux », « Après la porte : le périmètre gelé », les deux DoD.
- Les « Synthèses pour Alexandre » des fiches : nature, phase, mode, fichiers à lire avec leur chemin, questions fermées avec recommandation.
- Le journal, qui signale ses propres traces historiques (2026-12-11).

## 7. Corrections rapides (moins de dix minutes chacune)

1. `00 Accueil.md` : remplacer « T0.1 est terminée » par un renvoi à l'état du palier (C3).
2. Journal du 2026-12-21 et fiche T0.15, section 6 : écrire que l'essai à blanc a été fait le 2026-12-21 (C14).
3. `Palier 0 - Fondations.md` : supprimer la phrase périmée sous T0.2 ; corriger « nombre de tests » dans le contenu de T0.3 (C14, C15).
4. `Décisions.md` : ajouter « (modifiée par ADR-0041 et ADR-0042) » à la ligne d'ADR-0026, et un encadré en tête de cet ADR (C6).
5. `Glossaire.md` : ajouter Nature, Phase, Jalon, Orchestrateur, Livrée / Terminée, Périmètre gelé, Commit de la porte (C5).
6. `Agents et orchestration.md` : remplacer « diff fusionné » par « diff de la branche » (C4), et ajouter une colonne « Modèle » (écart 2).
7. `_gabarits/Gabarit tranche.md` : ajouter le champ `porte2` et la ligne « Pilotage / Mode d'exécution » (écart 13).
8. `Feuille de route.md` : ajouter sous P9 à P11 « critères fixés à la spécification du palier » (C12).
9. `08 Références/Précision de sin et cos.md` : renommer les essais E1 à E4 (C5).
10. ADR-0026 § 8 : ajouter « avec l'accord d'Alexandre » (écart 7).
11. `00 Accueil.md`, « Gabarits » : ajouter « expérience » à la liste.

## 8. Hors périmètre, à signaler

- Le classement de T0.3 en « fondations », alors que son contenu correspond à la définition de l'« outillage », mérite peut-être d'être revu, pas seulement le texte (C2).
- En phase B, les tests sont écrits sur les réponses recommandées avant qu'Alexandre décide : la porte devient une confirmation après coup, choix à assumer par écrit.
- La fiche T0.15 indique que, comme en T0.4 et T0.14, le rédacteur de tests a écrit une « implémentation jetable » pour vérifier ses tests, ce qui frôle le principe « celui qui écrit les tests n'écrit pas le code ».
- L'orchestrateur n'est pas bloqué, peut lire `src/` et transmet les consignes au rédacteur : la séparation des contextes repose alors sur sa seule discipline.

---

## Annexe : brief transmis à l'auditeur

Instantané audité : commit `430156b` (branche `tranche/T0.15-dette-garde-fous`, 21 décembre 2026). La copie contient `conception/`, `CLAUDE.md`, `.claude/` et `libs/core/CLAUDE.md`.

### 1. Ton rôle

Tu es un **auditeur indépendant**. Tu n'as pas participé à la conception de ce projet et tu ne connais rien de son historique en dehors de ce que tu vas lire. Tu audites la **clarté** de la documentation, pas la qualité des choix qu'elle décrit.

Le projet : Biome, une simulation de vie artificielle (flore et faune dans un biome) en C++, développée par une seule personne, Alexandre, avec des agents IA orchestrés. Sa conception est tenue dans un vault Obsidian en français.

La question à laquelle tu réponds :

> **Une personne ou un agent qui arrive sans contexte peut-il, en lisant seulement le vault, comprendre vite et sans ambiguïté (A) les paliers et leurs étapes intermédiaires, et (B) les agents, leurs rôles et leurs permissions ?**

### 2. Ce que tu juges, et ce que tu ne juges pas

Tu juges :
- **Trouvabilité** : depuis la note d'accueil, combien de notes et de liens faut-il pour trouver une information ? Est-elle là où on l'attend ?
- **Source unique** : une même information est-elle écrite à un seul endroit, ou répétée (avec un risque de divergence) ? Si elle est répétée, sait-on laquelle fait foi ?
- **Cohérence** : y a-t-il des contradictions entre notes, entre une note et un tableau, entre un texte et un diagramme ?
- **Actualité** : les statuts, dates et états d'avancement sont-ils à jour et datés ? Distingue-t-on ce qui est **en vigueur** de ce qui est **historique** (journal, révisions, décisions remplacées) ?
- **Vocabulaire** : les termes du sujet sont-ils définis (glossaire ou ailleurs) et employés avec un sens constant ?
- **Complétude pour un nouvel arrivant** : manque-t-il une information indispensable pour agir ?
- **Lisibilité** : longueur, densité, structure des notes au regard de leur usage.

Tu ne juges pas :
- la pertinence des choix de conception (ordre des paliers, nombre de portes, découpage des rôles, choix techniques) ;
- le code, ni la qualité des tests ;
- la faisabilité ou le calendrier du projet.

Si un problème de clarté révèle à ton avis un problème de fond, signale-le en une phrase dans une rubrique à part (« Hors périmètre, à signaler »), sans le développer.

### 3. Ce que tu lis

Tu travailles sur une **copie en lecture seule** du dépôt, sous `/home/claude/audit-clarte/biome/` (instantané du commit `430156b`). Les chemins ci-dessous partent de cette racine.

**Source principale : le vault**, `conception/`. Point d'entrée : `conception/00 Accueil.md`. Commence par là et navigue comme le ferait un nouvel arrivant : note ce que tu cherches, où tu le trouves, et ce qui t'a fait trébucher.

Notes directement concernées (liste non limitative, à toi d'en trouver d'autres en suivant les liens) :
- `conception/00 Accueil.md`
- `conception/01 Vision/Glossaire.md`
- `conception/04 Méthode/Méthode de développement.md`
- `conception/04 Méthode/Agents et orchestration.md`
- `conception/04 Méthode/Stratégie de tests.md` (pour ce qui touche aux rôles et aux portes)
- `conception/05 Paliers/Feuille de route.md`
- `conception/05 Paliers/Palier 0 - Fondations.md`
- `conception/06 Décisions/Décisions.md` et les ADR qui concernent la méthode, les paliers ou les agents (repère-les par leur titre et par les liens)
- `conception/07 Tranches/` : les fiches de tranche
- `conception/_gabarits/` : les gabarits de palier, de tranche et d'expérience
- `conception/Journal de conception.md` et `conception/Questions ouvertes.md`

Les fiches de tranche sont très longues (15 000 à 20 000 mots chacune). Ne les lis pas en entier : lis leur en-tête, leur synthèse, les titres de section, et cherche (grep) ce dont tu as besoin.

**Source secondaire : les définitions en vigueur dans le dépôt**, uniquement pour vérifier que le vault les décrit fidèlement :
- `CLAUDE.md`
- `.claude/agents/*.md`
- `.claude/skills/tranche/SKILL.md`
- `libs/*/CLAUDE.md`

Ne juge pas la clarté de ces fichiers ; relève seulement les écarts avec le vault (« le vault dit X, le fichier en vigueur dit Y »).

**À ne pas lire** :
- `conception/09 Audits/` : un audit précédent, de portée différente. Ne t'en inspire pas, pour rester indépendant. Si une note y renvoie, contente-toi du titre.
- `conception/08 Références/` : fiches techniques sans rapport avec le sujet, sauf si une note sur les agents y renvoie pour une règle.
- `libs/*/src/`, `libs/*/tests/`, le code en général.

### 4. Méthode : les questions du nouvel arrivant

Le cœur de l'audit est un test. Pour chacune des questions ci-dessous, **essaie d'y répondre à partir du vault seul**, puis note :
- la réponse que tu as trouvée, en une ou deux lignes ;
- où (notes et rubriques) ;
- un niveau : **directe** (une note, sans ambiguïté), **dispersée** (il faut recouper plusieurs notes), **ambiguë** (plusieurs lectures possibles), **contradictoire** (des notes disent des choses incompatibles), **introuvable**.

Ajoute les questions que tu jugerais naturelles pour un nouvel arrivant et qui manquent ici.

#### A. Les paliers et leurs étapes intermédiaires

A1. Quels sont les paliers du projet, dans quel ordre, et lequel est en cours ?
A2. Que désignent exactement les mots « palier », « tranche », « étape », « porte », « phase », « jalon », « exploration », et tout autre terme de découpage que tu rencontres ? Sont-ils définis, et employés partout dans le même sens ?
A3. Pour un palier donné : quel est son objectif, quels sont ses critères d'acceptation, et comment sait-on qu'il est terminé ?
A4. Quelles tranches composent le palier en cours, dans quel ordre, avec quelles dépendances, et quel est le statut de chacune (terminée, en cours, à faire, proposée, supprimée…) ?
A5. Le numéro d'une tranche renseigne-t-il sur son ordre ou sur son palier ? Comment sont repérées les tranches ajoutées, supprimées, reportées ou proposées en cours de route ?
A6. Quelles sont les étapes d'une tranche, de son ouverture à sa fusion ? Combien de portes, lesquelles, et cela dépend-il de la nature de la tranche ? Qu'est-ce qui permet de passer d'une étape à la suivante ?
A7. Qu'est-ce qui est attendu à la fin d'une tranche et à la fin d'un palier (« definition of done ») ?
A8. Où est la source qui fait foi pour l'état d'avancement actuel ? Les différentes notes qui en parlent concordent-elles ?
A9. Pour les paliers futurs, le vault en dit-il assez pour savoir ce qu'il y aura à faire et dans quel ordre ? Comment les explorations s'articulent-elles avec les paliers ? Attention : si le vault annonce explicitement qu'un palier sera détaillé plus tard (par exemple après une exploration), ce n'est pas un défaut de clarté. Ne signale un manque de détail que s'il n'est ni annoncé ni expliqué. Ne propose pas de nouveau niveau de découpage : ce serait un choix de méthode, hors périmètre.
A10. Que devient le travail reporté (dette) : où est-il inscrit, et à quelle tranche est-il rattaché ?
A11. Quand deux notes divergent (sur les paliers comme sur les agents), le vault dit-il laquelle fait foi ? Existe-t-il une règle générale de hiérarchie entre les notes (feuille de route, note de palier, fiche de tranche, ADR, journal, notes de méthode) ?

#### B. Les agents, leurs rôles et leurs permissions

B1. Quels sont les agents ? Lesquels existent aujourd'hui, lesquels sont prévus plus tard ? Qui est humain et qui est un agent ?
B2. Pour chaque agent : sa mission, ce qu'il lit, ce qu'il produit, ce qui lui est interdit, son modèle.
B3. À quelle étape d'une tranche chaque agent intervient-il, et qui lui transmet quoi ?
B4. Pour chaque interdit : est-il **imposé** par un mécanisme (blocage technique), **vérifié après coup** (CI, revue), ou seulement **demandé** dans une consigne ? Le vault le dit-il clairement ?
B5. Les permissions dépendent-elles du mode d'exécution (conversation Claude, Claude Code) ou de la phase (A, B, C) ? Si oui, le vault le dit-il pour chaque cas ?
B6. Qui peut écrire où, committer, pousser, ouvrir et fusionner une PR ? Qui dépose les fichiers sensibles ?
B7. Qui décide quoi : qu'est-ce qui revient à Alexandre, à l'orchestrateur, à chaque agent ? Que se passe-t-il en cas de désaccord, d'erreur dans un test, de blocage ?
B8. Les rôles et permissions ont évolué au fil des tranches : peut-on savoir quelle version est en vigueur aujourd'hui sans reconstituer l'historique ?
B9. Le vault décrit-il fidèlement les fichiers en vigueur (`CLAUDE.md`, `.claude/agents/*.md`, `.claude/skills/tranche/SKILL.md`) ? Relève chaque écart.
B10. Que peut faire l'orchestrateur, et que ne peut-il pas faire : créer une branche, lancer ou relancer un agent, committer, modifier une fiche de tranche, déclarer une porte franchie, accepter une exception, s'arrêter et demander à Alexandre ? Où son rôle est-il défini, et le vault le dit-il ?
B11. Le vault distingue-t-il le droit d'**écrire** quelque chose du pouvoir de le **valider** ? Par exemple : qui peut proposer un ADR et qui peut l'accepter, qui peut modifier une spécification déjà validée, qui peut changer un statut, qui peut déclarer une tranche ou un palier terminé.
B12. Quels sont les critères pour passer d'une phase de fonctionnement à la suivante (A, B, C), et pour revenir en arrière ? Sont-ils vérifiables ?

### 5. Ce que tu rends

Un rapport en Markdown, en français, écrit dans `/home/claude/audit-clarte/rapport.md`. Vise 2 500 à 4 000 mots. Structure :

1. **Verdict** (5 lignes au plus) : le vault est-il clair sur A ? sur B ? Les deux ou trois problèmes qui gênent le plus un nouvel arrivant.
2. **Parcours** : en quelques lignes, comment tu as navigué depuis l'accueil et où tu as trébuché.
3. **Tableau des questions** : question → réponse trouvée → où → niveau. Une ligne par question, A puis B, y compris celles que tu as ajoutées.
4. **Constats**, numérotés `C1`, `C2`… Pour chacun :
   - gravité : **bloquant** (un nouvel arrivant agirait mal ou ne pourrait pas agir), **gênant** (il perd du temps ou doute), **mineur** ;
   - sujet : A ou B ;
   - fichiers concernés, avec leur chemin exact depuis la racine du dépôt (par exemple `conception/05 Paliers/Feuille de route.md`) et la rubrique ;
   - le constat, avec une citation courte quand elle aide (une ou deux lignes au plus) ;
   - pour une contradiction : **les deux passages cités**, chacun avec son chemin et sa rubrique. Une contradiction que tu ne peux pas citer des deux côtés n'est pas un constat. Vérifie aussi les diagrammes Mermaid ligne par ligne avant d'affirmer qu'un lien y manque ;
   - pour un manque sur un rôle, une permission ou un pouvoir de décision (sujet B) : sa **localisation**, parmi **absent partout**, **dans le dépôt mais pas dans le vault**, **dans le vault mais dispersé ou ambigu** ;
   - une recommandation concrète : quoi changer, et dans quelle note (fusionner, déplacer, renvoyer vers une source unique, définir un terme, dater un statut…).
5. **Écarts entre le vault et les fichiers en vigueur** (question B9), sous forme de tableau.
6. **Ce qui est clair** : ce qu'il faut garder tel quel.
7. **Corrections rapides** : la liste des corrections qui prennent moins de dix minutes chacune.
8. **Hors périmètre, à signaler** (facultatif, une phrase par point).

Règles d'écriture :
- Distingue ce que tu as **constaté** (avec la source) de ce que tu **juges**.
- Ne cite pas de code C++.
- Sois précis plutôt qu'exhaustif : un constat bien étayé vaut mieux que trois vagues.

### 6. Contraintes

- **Lecture seule.** Ne modifie, ne crée et ne supprime aucun fichier du dépôt. Aucune commande git qui écrit (commit, add, checkout, stash…). Le seul fichier que tu écris est `/home/claude/audit-clarte/rapport.md`.
- Ne lance pas d'autre agent.
- Pas de recherche sur le web : la clarté s'évalue sur ce qui est écrit dans le vault.
- Ton dernier message est un résumé de dix lignes au plus : le verdict, le nombre de constats par gravité, et le chemin du rapport.
