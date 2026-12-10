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
