---
tags: [méthode, cpp]
statut: proposé
---
# Conventions de code (C++)

## Socle
- **C++20**, **CMake** avec `CMakePresets.json` (debug, release, asan, tsan, bench).
- Dépendances via **vcpkg** en mode manifeste (`vcpkg.json`), qui fonctionne bien sous Windows comme sous Linux. Premières dépendances : `catch2`, `rapidcheck`, `tomlplusplus` ; **Jolt Physics** au palier 5 (compilé avec le déterminisme entre plateformes) ; `sdl3`, `imgui`, `implot` pour les applications.
- Licence MIT : chaque fichier source commence par un en-tête SPDX court (`// SPDX-License-Identifier: MIT`).
- Avertissements traités comme des erreurs (`-Wall -Wextra -Wpedantic`, `/W4`).
- **clang-format** (style figé dans le dépôt) et **clang-tidy** (règles `bugprone-*`, `performance-*`, `modernize-*`, une partie des `cppcoreguidelines-*`).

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
- Fonctions trigonométriques et transcendantes déterministes fournies par [[core]] (ou celles de Jolt), jamais `std::sin`, `std::exp`… dans le code de simulation.
- Itération sur des conteneurs ordonnés, ou triés par identifiant, dès que l'ordre influence le résultat (jamais un `unordered_map` parcouru).
- **Garantie** : déterminisme bit à bit pour un même binaire sur une même plateforme. La reproductibilité entre plateformes (MSVC contre Clang) est **visée** : elle suppose les fonctions déterministes ci-dessus et Jolt compilé en mode déterministe entre plateformes.

## Précision numérique
Voir [[ADR-0015 Précision numérique mixte]].
- Temps : entier 64 bits (nombre de pas).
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
