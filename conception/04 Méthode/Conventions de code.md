---
tags: [méthode, cpp]
statut: validé (révisé le 2026-12-11 après l'audit)
---
# Conventions de code (C++)

## Socle
- **C++20**, **CMake** avec `CMakePresets.json` (debug, release, asan, tsan, bench).
- Dépendances via **vcpkg** en mode manifeste (`vcpkg.json`), qui fonctionne bien sous Windows comme sous Linux. Premières dépendances : `catch2`, `rapidcheck`, `tomlplusplus` ; **Jolt Physics** au palier 6 (sans multithread jusqu'au palier 11) ; `sdl3`, `imgui`, `implot` pour les applications.
- Licence MIT : chaque fichier source commence par un en-tête SPDX court (`// SPDX-License-Identifier: MIT`).
- Avertissements traités comme des erreurs (`-Wall -Wextra -Wpedantic`, `/W4`), plus les avertissements de conversion (`-Wconversion`, `-Wfloat-conversion`, `-Wdouble-promotion`, `-Wshadow` et leurs équivalents MSVC) à partir de T0.3.
- **clang-format** (style figé dans le dépôt) et **clang-tidy** (règles `bugprone-*`, `performance-*`, `modernize-*`, une partie des `cppcoreguidelines-*`).

## Langue et noms
Décision : [[ADR-0054 Noms en anglais dans le code]].
- **Noms en anglais** : types, fonctions, variables, constantes, fichiers, cibles CMake ; et dans les formats, clés des scénarios, colonnes des CSV, métriques, options de commande. Orthographe américaine.
- **Textes en français** : commentaires, documentation, messages et rapports affichés, phrases qui nomment les tests.
- `PascalCase` pour les types et les valeurs d'énumération, `snake_case` pour le reste, `_` à la fin des membres privés.
- Un seul nom par notion : celui du [[Glossaire]]. La table complète du renommage est dans [[Noms français-anglais]].
- Le C++ et les formats sont en anglais (T0.18). `tools/` et CMake le seront avec T0.19 ([[Palier 0 - Fondations]]) ; d'ici là, leurs noms ne changent pas, et un nom nouveau est en anglais.

## Organisation du code
- Une brique = une cible CMake = un espace de noms `alife::<brique>`.
- En-têtes publics dans `include/alife/<brique>/` ; tout le reste dans `src/`.
- Pas d'état global mutable, pas de singleton.
- RAII partout ; pas de `new`/`delete` nus.
- `std::span` et des vues pour passer des données sans copie.

## Performance
- **Structures de tableaux** pour les données chaudes (neurones, synapses, plantes), pas de hiérarchie d'objets avec méthodes virtuelles par entité.
- Allocation en amont ; pas d'allocation dans la boucle de simulation.
- Optimiser seulement sur mesure (benchmarks N6), jamais par intuition.

## Déterminisme
- Générateur et **distributions maison** dans [[core]] (celles de `<random>` diffèrent selon le compilateur).
- Pas de `-ffast-math` ni de `/fp:fast`.
- Ordre de réduction fixe pour les sommes parallèles.
- Itération sur des conteneurs ordonnés, ou triés par identifiant, dès que l'ordre influence le résultat (jamais un `unordered_map` parcouru).
- **Garantie** : déterminisme bit à bit pour un même binaire sur une même machine, quel que soit le nombre de threads. Pas d'exigence entre plateformes ([[ADR-0025 Déterminisme sur une même plateforme]]) : les fonctions mathématiques standard sont autorisées.
- L'absence de « fast math » et de contraction FMA fait aussi que Debug et Release donnent les mêmes résultats : on peut déboguer en Debug un comportement vu en Release. Seule exception, sous Windows : les fonctions mathématiques de la bibliothèque standard (`sin`, `cos`, `exp`…), dont les résultats peuvent différer entre Debug et Release ([[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]]) ; pour rejouer au bit près un comportement vu en Release sous Windows, ne pas utiliser la build Debug.
- **Graine fixe** pour RapidCheck (`BIOME_GRAINE_RAPIDCHECK`) et pour Catch2 (`BIOME_GRAINE_CATCH2`) dans tous les tests.

## Précision numérique
Voir [[ADR-0015 Précision numérique mixte]].
- Temps : entier 64 bits de microsecondes de temps neuronal ; deux unités distinctes pour la seconde neuronale et la seconde écologique ([[ADR-0029 Échelle du temps et des processus]]).
- État rapide (voltages, ouvertures, calcium) : `float`, via l'alias unique `alife::neuro::real`.
- Processus lents : horloge lente, ou `double`. **Interdit** : intégrer un processus lent au pas neuronal en `float`.
- Bilans de conservation et sommes globales : `double`.

## Unités
- Types forts pour les grandeurs physiques ([[core]]). Les conversions sont explicites.

## Front-end
- **SDL3** + **Dear ImGui** + **ImPlot** pour app-viewer et app-neurolab.
- Le front-end ne dépend que de `world`, `command`, `persist` et `metrics`. Il n'y a jamais de logique de simulation dans l'interface.

## Documentation du code
- Commentaires réservés au « pourquoi » ; le « quoi » est dans les noms et les tests.
- Toute équation implémentée cite sa source (référence de la fiche du chercheur) en commentaire.
