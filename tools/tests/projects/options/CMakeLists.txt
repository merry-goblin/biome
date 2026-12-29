# SPDX-License-Identifier: MIT
#
# Projet de test des options de compilation (T0.3, critère C6, interface B).
# Cibles : une brique compilée (arithmetic) avec ses tests, une brique d'en-têtes
# seuls (headers), un exécutable défini par un simple add_executable qui la
# consomme (app/consumer, dans un sous-dossier) et une bibliothèque définie
# par un simple add_library sans aucun lien (standalone). Aucune cible n'est liée
# explicitement à alife::options.
cmake_minimum_required(VERSION 3.25)
project(options_trial LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED BIOME_ROOT)
  message(FATAL_ERROR "options_trial : BIOME_ROOT est obligatoire.")
endif()

option(BIOME_BUILD_TESTS "Construire les tests des briques" ON)
set(BIOME_BUILD_BENCHMARKS OFF)

list(APPEND CMAKE_MODULE_PATH "${BIOME_ROOT}/cmake")
include(AlifeOptions)
include(AlifeBrick)

find_package(Catch2 3 CONFIG REQUIRED)
find_package(rapidcheck CONFIG REQUIRED)
include(Catch)
enable_testing()

add_subdirectory(libs/arithmetic)
add_subdirectory(libs/headers)
add_subdirectory(app)

add_library(standalone STATIC standalone/standalone.cpp)
