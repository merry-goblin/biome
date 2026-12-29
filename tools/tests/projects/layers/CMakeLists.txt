# SPDX-License-Identifier: MIT
#
# Projet de test de la règle des couches (T0.3, critères C1 à C4).
# Le cas joué est choisi par -DTRIAL_CASE=<nom> : fichier cases/<nom>.cmake, qui
# enchaîne des appels à declare(...). Chaque appel ajoute le dossier `brick`
# (en-têtes seuls) comme une nouvelle brique, avec les arguments donnés tels
# quels à alife_add_brick.
cmake_minimum_required(VERSION 3.25)
project(layers_trial LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED BIOME_ROOT OR NOT DEFINED TRIAL_CASE)
  message(FATAL_ERROR "layers_trial : BIOME_ROOT et TRIAL_CASE sont obligatoires.")
endif()

# Pas de tests dans les briques de ce projet : ni Catch2 ni RapidCheck requis.
set(BIOME_BUILD_TESTS OFF)
set(BIOME_BUILD_BENCHMARKS OFF)

list(APPEND CMAKE_MODULE_PATH "${BIOME_ROOT}/cmake")
include(AlifeOptions)
include(AlifeBrick)

set(_trial_counter 0)

# declare(<arguments de alife_add_brick>...)
macro(declare)
  math(EXPR _trial_counter "${_trial_counter} + 1")
  set(TRIAL_ARGUMENTS ${ARGV})
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/brick" "bricks/${_trial_counter}")
endmacro()

include("${CMAKE_CURRENT_SOURCE_DIR}/cases/${TRIAL_CASE}.cmake")
