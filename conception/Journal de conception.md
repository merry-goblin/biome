---
tags: [pilotage, journal]
---
# Journal de conception

## 2026-12-08
- Cadrage initial : biome 2D continu, flore plastique, faune à comportement émergent (évolution et apprentissage au cours de la vie).
- Décisions acceptées : C++20 ([[ADR-0001 Langage et build]]), 2D continu ([[ADR-0002 Espace 2D continu et champs maillés]]), compression du temps ([[ADR-0003 Compression du temps écologique]]), réalisme neurophysiologique fonctionnel ([[ADR-0004 Réalisme neurophysiologique fonctionnel]]), plantes évolutives activables ([[ADR-0005 Plantes évolutives activables]]).
- Proposées, en attente de validation : briques indépendantes, déterminisme, tests écrits avant le code par un agent distinct (ADR 0006 à 0008).
- Création du vault et du Whiteboard d'architecture.
- Prochaine étape : valider la méthode, puis spécifier le palier 0.

## 2026-12-09
- Validés par Alexandre : méthode de développement, stratégie de tests, agents (ADR 0006 à 0008).
- Décidés : GitHub et licence MIT, Alexandre pousse et Claude gère le dépôt local ([[ADR-0009 Dépôt GitHub et licence MIT]]) ; taille du monde paramétrable ([[ADR-0011 Taille du monde paramétrable et profils]]) ; reproduction végétative ; reproduction animale selon l'espèce ([[ADR-0017 Reproduction animale propre à chaque espèce]]).
- Délégués à Claude et tranchés : Catch2 v3, TOML ([[ADR-0010 Outillage de tests et format des scénarios]]).
- Proposés, en attente de validation : tore, formes de vie végétales, neurone à compartiments et canaux comptés, précision mixte, neuromodulateurs progressifs, sens et actions, calendrier compressé (ADR 0012 à 0016, 0018, 0019).
- Préparation du dépôt : README, .gitignore, .gitattributes. Licence et premier commit en attente du nom et de l'e-mail.
- Dépôt créé par Alexandre (`merry-goblin/biome`). La conception est déplacée dans `biome/conception/` et versionnée.
- Nouvelle orientation de fin de projet : moteur physique (Box2D v3), corps articulés, muscles, apprentissage de la marche ([[ADR-0020 Corps articulés et muscles]]). Les actions simples restent jusqu'au palier 9. Précautions d'interface prises dès maintenant.
- Validés par Alexandre : ADR 0012 à 0016, 0018, 0019.
- Le monde passera en 3D au palier 9 ; la phase 2D est conçue pour le préparer ([[ADR-0021 Trajectoire vers la 3D]]).
- Moteur physique : Jolt, dès le palier 5, verrouillé en 2D ([[ADR-0022 Moteur physique Jolt]]).
- Morphologie génétique : capsule paramétrique, puis graphe génératif ; corps articulés au palier 10, après la 3D ([[ADR-0023 Morphologie génétique]], proposée).
- [[ADR-0023 Morphologie génétique]] validée.
- Spécification du palier 0 rédigée ([[Palier 0 - Fondations]]) : 13 tranches, critères d'acceptation, conventions de branche et de porte 2. En attente de la porte 1, avec [[ADR-0024 Aléatoire à compteur]].
- **Porte 1 du palier 0 franchie** : spécification et [[ADR-0024 Aléatoire à compteur]] validées. Début de T0.1.
- **T0.1 terminée** : squelette du dépôt, presets CMake, vcpkg, brique `core` vide, CI verte sur Linux (asan, tsan, release) et Windows (win-release).
- Les agents seront définis dans le dépôt et utilisables en conversation comme dans Claude Code ; rodage en conversation pendant le palier 0.
- **T0.2 livrée** ([[T0.2 - Agents et procédure]]) : `CLAUDE.md`, sept agents, procédure `/tranche`, fiche de tranche. Les fichiers `.claude/` sont déposés par Alexandre.

## 2026-12-10
- **Audit indépendant de toute la conception** ([[Audit 2026-12-10]]) : 3 constats critiques, 11 majeurs, 12 mineurs, 8 suggestions, 23 incohérences. Réponse et décisions à prendre : [[Audit 2026-12-10 - réponse et décisions]]. La porte 3 de T0.2 attend les décisions.

## 2026-12-11
- Décisions d'Alexandre sur les questions de l'audit ([[Audit 2026-12-10 - réponse et décisions]]) : biome végétal avant l'apprentissage, difficulté prise en compte dans l'ordre ; 1 à 2 h par jour ; PC fixe pour les campagnes ; déterminisme sur son poste ; étapes intermédiaires acceptées ; cérémonie selon la nature ; 3D et marche confirmées ; phénomènes observables ; PR GitHub ; échelle de cerveaux (option B) ; mélange des deux modes maintenu ; adresse `noreply`.
- **Révision complète de la conception** : nouvelle [[Feuille de route]] (P0 à P11, écosystème jouet au palier 1, biome végétal avant les herbivores, explorations E1 à E4) ; palier 0 révisé (T0.5 supprimée) ; ADR 0025 à 0028 acceptées, 0029 et 0030 proposées ; ADR 0014, 0015, 0019 acceptées sous réserve de mesure ; nouvelle brique [[interactions]] ; voie d'exploration et fiches d'expérience ; agents et procédure révisés ; 23 incohérences corrigées.
- Traces historiques : les entrées précédentes de ce journal mentionnent Box2D, des actions simples « jusqu'au palier 9 » et l'ancienne numérotation des paliers ; elles sont remplacées par Jolt ([[ADR-0022 Moteur physique Jolt]]) et par la feuille de route du 2026-12-11.
- **Porte de la révision** : palier 0 révisé, ADR-0029 et T0.2 révisée validés ; feuille de route validée avec deux remarques d'Alexandre. L'acidité du sol devient [[ADR-0031 Acidité du sol]] ; la question « trois formes, trois espèces ? » donne [[ADR-0032 Espèces fondatrices et pollinisation]] (plusieurs espèces par forme, pollinisation des plantes, détection des espèces). Les deux sont acceptées par Alexandre le soir même.

## 2026-12-12
- Principes ajoutés à la demande d'Alexandre, après une revue des oublis : texture et profondeur du sol ([[ADR-0033 Texture et profondeur du sol]]), économie et phénologie des feuilles ([[ADR-0034 Économie et phénologie des feuilles]]), azote en cycle ouvert ([[ADR-0035 Azote en cycle ouvert]]), feu et tempêtes ([[ADR-0036 Feu et tempêtes]]), eau de surface et soif ([[ADR-0037 Eau de surface et soif]]), fruits et dispersion par les animaux ([[ADR-0038 Fruits et dispersion par les animaux]]) : acceptés. Vent ([[ADR-0039 Vent]]) : accepté.
- Laissés pour plus tard : maladies propres à chaque espèce, mycorhizes. Espèces aquatiques ([[ADR-0040 Espèces aquatiques]]) : plantes de berge et aquatiques au palier 3, faune aquatique après le palier 11.

## 2026-12-14
- **T0.3 livrée** ([[T0.3 - Garde-fous]]), première tranche produite par les agents en phase A : porte unique franchie, commit de la porte `3dd8a72494aa049c9220b8376213fe338e5e984c` (après reformatage des projets de test, revalidé par Alexandre) ; implémentation, CI et définitions d'agents (déposées par Alexandre), revue et contre-revue (faille des chemins alias corrigée dans la même PR). En attente de la PR : CI verte, contrôles obligatoires de `main`, essai à blanc des blocages.
- [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]] **acceptée** (périmètre gelé élargi, exceptions déclarées à la porte, tests comparés par nom). Autres décisions de la porte : Python 3.10 ou plus obligatoire pour configurer avec les tests ; PowerShell traité comme Bash et Monitor refusé aux deux agents ; un blocage en panne refuse l'appel ; pas de fusion de `main` dans la branche après la porte.
- Les ajustements des agents (chercheur, validateur, greffier et suggestions des revues) sont reportés à une PR séparée, après T0.3.
- Documentation mise à jour : règle 2 et commandes de `CLAUDE.md`, gabarit de fiche (champ `porte2_exceptions`), [[Méthode de développement]], [[Agents et orchestration]], [[Palier 0 - Fondations]].

## 2026-12-15
- **T0.14 livrée** ([[T0.14 - Ajustements des agents]]), en attente de la fusion de la PR : porte unique franchie le 2026-12-14 (commit `22311b2772dee6e3a6dfd2d59520933918c8a33d`), blocages du rédacteur élargis et chemins Windows détournés reconnus, `python -B` admis pour l'implémenteur, contrôle des réglages de formatage hors de la racine, intégration Catch2 de RapidCheck exigée, sept définitions d'agents et procédure `/tranche` ajustées (déposées par Alexandre). Trois revues, verdict « prêt pour la porte 3 ». Essai à blanc des nouveaux blocages : à faire après la PR.
- [[ADR-0042 Garde-fous et procédure après T0.3]] **acceptée** (décisions de T0.3 restées sans ADR ; Q1 à Q5 : blocage du rédacteur élargi, chemins Windows par refus par défaut, réglages à la racine seulement, porte refaite avant l'implémentation, réponses anticipées et consignes écrites ; agents sans écriture dans l'historique git ; chercheur étendu à la documentation des outils).
- Dette reportée en section 6 de la fiche, décisions d'Alexandre : tranche d'outillage **T0.15 Dette des garde-fous** ajoutée au palier 0 (A5, S10, S12, S13 et graine interne de Catch2 ; moment à fixer par Alexandre) ; le validateur sans `Write` va à T0.12 ; S2 (lectures détournées du dépôt) sans suite.
- Documentation mise à jour : `CLAUDE.md` (réponses anticipées, consignes écrites, historique git), [[Méthode de développement]], [[Agents et orchestration]], [[Palier 0 - Fondations]] (T0.14 livrée ; second critère de T0.2 coché), [[T0.2 - Agents et procédure]].
- **T0.14 terminée** : PR #3 fusionnée le 2026-12-15 (porte 3, commit `e768231`) ; essai à blanc des nouveaux blocages réussi avant la fusion. [[T0.2 - Agents et procédure]] est close.
- Choix de pilotage d'Alexandre : passage en **phase B** à partir de T0.4 (l'orchestrateur enchaîne les étapes, Alexandre intervient aux portes, [[Agents et orchestration]]) ; T0.15 placée juste après T0.4. Ouverture de [[T0.4 - Géométrie, unités, identifiants]].

## 2026-12-16
- **T0.4 livrée** ([[T0.4 - Géométrie, unités, identifiants]]), en attente de la fusion de la PR : porte unique franchie (commit des tests `4cbaf5785c5684e8b2746cc84a089fa482697d0b`, recommandations suivies, aucune exception au périmètre gelé), implémentation, revue (« prêt pour la porte 3 ») et retouches R1 et R2. `core` a ses premiers types : vecteurs `Vec2` et `Vec3`, grandeurs typées avec deux unités de temps et facteur K, identifiants d'entités ; six essais de compilation attendus en échec, chacun avec un témoin. 95 tests sur 95 verts en `debug`, `release`, `asan` et `tsan` ; le job `windows` de la PR sera le premier à compiler par MSVC les instanciations explicites.
- Décision d'Alexandre à la porte, hors de T0.4 : l'écart de la bibliothèque C de Windows entre Debug et Release pour `sin` et `cos` (contraire à la règle « Debug = Release » d'[[ADR-0025 Déterminisme sur une même plateforme]]) est ajouté à T0.15 ([[Précision de sin et cos]]).
- Dette proposée à Alexandre pour la porte 3 : CI Windows en Debug (vers T0.15) ; contrat de `normalise` pour un vecteur trop grand et `[[nodiscard]]` sur `GenerateurIds::suivant()` (vers T0.6).
- Documentation mise à jour : [[Palier 0 - Fondations]] (T0.4 livrée, critères cochés, réserve sur l'ADR-0029 levée), note [[core]], titre « Décision » de [[ADR-0029 Échelle du temps et des processus]] (la décision ne change pas), `libs/core/CLAUDE.md`.
- **T0.4 terminée** : PR #4 fusionnée le 2026-12-16 (porte 3, commit `b5f0249`), après correction de l'avertissement C4756 de MSVC relevé par la CI. Destinations de dette confirmées par Alexandre. Ouverture de [[T0.15 - Dette des garde-fous]] (phase B).

## 2026-12-21
- **T0.15 livrée** ([[T0.15 - Dette des garde-fous]]), en attente de la fusion de la PR : porte unique franchie (commit des tests `86e4be20e545fd14ac3504f902df38dde13a592d`, recommandations suivies : Q1 C, Q2 oui, Q3 A, Q4 A, Q5 oui ; cinq exceptions au périmètre gelé, aucun test), défaut de la graine de RapidCheck inclus (C17), implémentation `028bf7f`, `ci.yml` déposé par Alexandre (`aaf4bae`), revue (« corrections nécessaires »), corrections `c51b7e9` (graine de Catch2 en un seul argument `--rng-seed=<graine>`, limites du README), contre-revue (« prêt pour la porte 3 »). Blocages A5, S10, S12 et S13 corrigés ; graine de Catch2 fixée et réglable ; bibliothèque C de Windows fixée par écrit ; job `windows` en Release puis en Debug ; test `outils:debug_release`. 104 tests sur 104 verts en `debug`, `release`, `asan` et `tsan` (Linux). Le constat de C16 (job `windows`, Catch2 3.16.1) est à faire sur la PR ; l'essai à blanc des blocages a été fait ensuite, le 2026-12-21 : réussi (commit `430156b`).
- [[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]] **acceptée** (Q1 = C) : sous Windows, écart Debug/Release admis pour les seules fonctions mathématiques de la bibliothèque standard ; [[ADR-0025 Déterminisme sur une même plateforme]] y renvoie.
- Dette proposée à Alexandre pour la porte 3 : options de contenu absentes de la liste A5 et chemin `VCPKG~1.JSO:` (vers une tranche d'outillage **T0.16**, ajoutée au palier comme proposée) ; A5 cherché dans tout le segment : sans suite.
- Documentation mise à jour : [[Palier 0 - Fondations]] (T0.15 livrée, T0.16 proposée), [[Décisions]], [[ADR-0025 Déterminisme sur une même plateforme]], règle 3 de `CLAUDE.md`, [[Conventions de code]], [[Stratégie de tests]], [[Méthode de développement]], [[Agents et orchestration]], note [[core]], [[Précision de sin et cos]]. `libs/core/CLAUDE.md` (ligne sur `rotation_z` et Windows).
- **Audit de clarté du vault** (paliers, agents), fait par un agent neutre sur le commit `430156b`. Corrections rapides sur la branche `docs/clarte-vault` : accueil, glossaire (commit de la porte, jalon, livrée et terminée, nature, orchestrateur, périmètre gelé, phase), colonne « Modèle » des agents, gabarit de tranche, critères de P9 à P11, essais de [[Précision de sin et cos]] renommés M1 à M4, ADR-0026 marquée « modifiée ».
- Décision d'Alexandre : la documentation hors tranche passe par une branche `docs/`, une PR et le journal ([[ADR-0044 Changements de documentation hors tranche]]). Choix de pilotage d'Alexandre : l'accord pour passer en phase B est écrit dans [[Agents et orchestration]], pas dans ADR-0026 ; une tranche est « livrée » à la clôture et « terminée » à la fusion de sa PR ; P9 à P11 : critères fixés à la spécification du palier.

## 2026-12-22
- **T0.15 terminée** : PR #5 fusionnée le 2026-12-21 (porte 3, commit `5c73ce6`), inscrite par la branche `docs/clarte-vault`. Constat de C16 à confirmer par Alexandre.
- **Second audit de clarté** (documentation hors tranche), par un agent neutre : [[Audit 2026-12-21 - documentation hors tranche]] ; le premier est rangé dans [[Audit 2026-12-21 - clarté du vault]].
- Décisions d'Alexandre, qui complètent [[ADR-0044 Changements de documentation hors tranche]] : « décision » (avec ADR) et « choix de pilotage » (journal et note du palier) définis ; toute branche part de `main` récupéré sur GitHub, et la première branche ouverte après une fusion inscrit la porte 3 ; une branche `docs/` est permise pendant une tranche ouverte, sans toucher sa fiche ni sa rubrique ; tout fichier non listé est interdit sur `docs/` ; un ADR accepté ne se réécrit pas.
- Documentation mise à jour : [[Méthode de développement]] (rubrique « Travail hors tranche »), [[Glossaire]], `CLAUDE.md`, [[Agents et orchestration]], [[00 Accueil]], [[Décisions]], ADR-0009 et ADR-0026 (encadrés). Consignes du greffier et de l'orchestrateur préparées, à déposer par Alexandre.
- Choix de pilotage d'Alexandre : **T0.16 sans suite** (options git absentes de la règle A5, chemin `VCPKG~1.JSO:`). Les deux trous sont improbables par accident, le second est rattrapé par le job `integrite`, et les limites restent écrites dans `tools/README.md`. À rouvrir sur un incident réel. Pas de règle générale sur les trous de blocage (pas d'ADR).
- CI rouge sur la branche `docs/clarte-vault` (`outils:agents_textes`) : l'expression obligatoire « tranche précédente » avait disparu de l'étape 0 de `.claude/skills/tranche/SKILL.md`. Rétablie (fichier déposé par Alexandre, empreinte vérifiée) ; la rubrique « Travail hors tranche » de [[Méthode de développement]] demande désormais de lancer les tests des agents avant de committer un changement de ces textes.
- PR #6 (`docs/clarte-vault`) fusionnée par Alexandre (commit `ce72b10`). Choix de pilotage d'Alexandre : **T0.6** avant T0.7 et T0.8. Ouverture de [[T0.6 - Aléatoire à compteur]] (phase B, mode conversation).

## 2026-12-23
- **T0.6 livrée** ([[T0.6 - Aléatoire à compteur]]), en attente de la fusion de la PR : porte unique franchie (commit des tests `d8272501d46585cbe58b19896eda8df82d051fd1`, recommandations suivies : Q1 A, Q2 A, Q3 A, Q4 oui, Q5 oui ; aucune exception), implémentation `be8eb7e`, revue (« prêt pour la porte 3 », 0 bloquant), correction du README `d1671f2`, contre-revue favorable. Aléatoire à compteur Philox et huit tirages dans `core` ; reports de T0.4 faits. 152 tests sur 152 en `debug`, `release`, `asan` et `tsan` (Linux). L'implémentation n'a pas encore été compilée sous Windows : job `windows` de la PR à constater.
- [[ADR-0024 Aléatoire à compteur]] précisée par un encadré (numéro de pas, mesure en T0.8) ; aucun nouvel ADR.
- Dette proposée à Alexandre pour la porte 3 : deux tests et deux précisions de contrat vers T0.7 ; délai par test dans ctest vers T0.8 ou une tranche d'outillage. Déjà décidées : mesure de vitesse en T0.8, contrôle des usages en T0.9. Inscrites dans [[Palier 0 - Fondations]].
- **T0.6 terminée** : PR #7 fusionnée par Alexandre (porte 3, commit `503dbc5`), inscrite à l'ouverture de T0.7. CI de `main` verte à ce commit, job `windows` compris (Release et Debug) : QO1 levée. Destinations de la dette confirmées par Alexandre : deux tests et deux précisions de contrat vers T0.7 ; délai par test dans ctest vers T0.8 ou une tranche d'outillage.
- Choix de pilotage d'Alexandre : **T0.7** avant T0.8. Ouverture de [[T0.7 - Temps, calendrier, hash]] (phase B, mode conversation).
