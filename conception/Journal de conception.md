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
- Décisions d'Alexandre : passage en **phase B** à partir de T0.4 (l'orchestrateur enchaîne les étapes, Alexandre intervient aux portes, [[Agents et orchestration]]) ; T0.15 placée juste après T0.4. Ouverture de [[T0.4 - Géométrie, unités, identifiants]].
