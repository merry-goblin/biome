# SPDX-License-Identifier: MIT
#
# Projet de test de la règle des couches (T0.3, critères C1 à C4).
# Le cas joué est choisi par -DESSAI_CAS=<nom> : fichier cas/<nom>.cmake, qui
# enchaîne des appels à declarer(...). Chaque appel ajoute le dossier `brique`
# (en-têtes seuls) comme une nouvelle brique, avec les arguments donnés tels
# quels à alife_add_brick.
cmake_minimum_required(VERSION 3.25)
project(essai_couches LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED BIOME_RACINE OR NOT DEFINED ESSAI_CAS)
  message(FATAL_ERROR "essai_couches : BIOME_RACINE et ESSAI_CAS sont obligatoires.")
endif()

# Pas de tests dans les briques de ce projet : ni Catch2 ni RapidCheck requis.
set(BIOME_BUILD_TESTS OFF)
set(BIOME_BUILD_BENCHMARKS OFF)

list(APPEND CMAKE_MODULE_PATH "${BIOME_RACINE}/cmake")
include(AlifeOptions)
include(AlifeBrick)

set(_essai_compteur 0)

# declarer(<arguments de alife_add_brick>...)
macro(declarer)
  math(EXPR _essai_compteur "${_essai_compteur} + 1")
  set(ESSAI_ARGUMENTS ${ARGV})
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/brique" "briques/${_essai_compteur}")
endmacro()

include("${CMAKE_CURRENT_SOURCE_DIR}/cas/${ESSAI_CAS}.cmake")
