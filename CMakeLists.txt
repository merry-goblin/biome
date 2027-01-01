# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.25)

# Visualiseur (tranche T1.2, ADR-0057). Avant project(), qui lit le fichier d'outils de vcpkg : c'est
# là que les paquets s'installent, et que se décide s'il faut ceux de la feature « viewer ».
option(BIOME_BUILD_VIEWER "Construire le visualiseur biome-viewer (SDL3, Dear ImGui, ImPlot)" OFF)
if(BIOME_BUILD_VIEWER)
  list(APPEND VCPKG_MANIFEST_FEATURES "viewer")
endif()

project(biome
  VERSION 0.1.0
  DESCRIPTION "Simulation de biome : flore plastique, faune à comportement émergent"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BIOME_BUILD_TESTS "Construire les tests des briques" ON)
option(BIOME_BUILD_BENCHMARKS "Construire les benchmarks des briques" OFF)
option(BIOME_WERROR "Traiter les avertissements comme des erreurs" ON)
set(BIOME_SANITIZE "" CACHE STRING
  "Sanitizers à activer (Clang/GCC) : vide, \"address,undefined\" ou \"thread\"")

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(AlifeOptions)
include(AlifeBrick)

# Lecture des scénarios (libs/scenario, tranche T0.12).
find_package(tomlplusplus CONFIG REQUIRED)

if(BIOME_BUILD_VIEWER)
  find_package(SDL3 CONFIG REQUIRED)
  find_package(imgui CONFIG REQUIRED)
  find_package(implot CONFIG REQUIRED)
endif()

if(BIOME_BUILD_TESTS OR BIOME_BUILD_BENCHMARKS)
  find_package(Catch2 3 CONFIG REQUIRED)
  # Tests de propriétés : RapidCheck et son intégration Catch2 (tranche T0.3).
  find_package(rapidcheck CONFIG REQUIRED)
  include(Catch)
endif()
if(BIOME_BUILD_TESTS)
  enable_testing()
endif()

add_subdirectory(libs)
add_subdirectory(apps)

# Tests des garde-fous (scripts de tools/ et projets CMake de test), tranche T0.3.
if(BIOME_BUILD_TESTS)
  add_subdirectory(tools/tests)
endif()
