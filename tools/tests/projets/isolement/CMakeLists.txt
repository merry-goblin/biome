# SPDX-License-Identifier: MIT
#
# Projet de test de l'isolement des briques (T0.3, critère C5).
# bas (couche 0) a un en-tête privé src/bas_interne.hpp ; haut (couche 1)
# dépend de bas ; sommet (couche 2) dépend de haut, donc transitivement de bas.
# -DESSAI_CAS=<cas> choisit ce que chaque source inclut :
#   public          : toutes incluent l'en-tête public (contrôle positif) ;
#   prive_direct    : haut inclut bas_interne.hpp par son nom ;
#   prive_transitif : sommet inclut bas_interne.hpp par son nom ;
#   prive_tests     : les tests de bas incluent bas_interne.hpp par son nom.
cmake_minimum_required(VERSION 3.25)
project(essai_isolement LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED BIOME_RACINE OR NOT DEFINED ESSAI_CAS)
  message(FATAL_ERROR "essai_isolement : BIOME_RACINE et ESSAI_CAS sont obligatoires.")
endif()

option(BIOME_BUILD_TESTS "Construire les tests des briques" ON)
set(BIOME_BUILD_BENCHMARKS OFF)

list(APPEND CMAKE_MODULE_PATH "${BIOME_RACINE}/cmake")
include(AlifeOptions)
include(AlifeBrick)

# Préconditions de alife_add_brick quand les briques ont des tests (interface A).
find_package(Catch2 3 CONFIG REQUIRED)
find_package(rapidcheck CONFIG REQUIRED)
include(Catch)
enable_testing()

add_subdirectory(libs/bas)
add_subdirectory(libs/haut)
add_subdirectory(libs/sommet)

if(ESSAI_CAS STREQUAL "prive_direct")
  target_compile_definitions(alife_haut PRIVATE ESSAI_INCLURE_PRIVE)
elseif(ESSAI_CAS STREQUAL "prive_transitif")
  target_compile_definitions(alife_sommet PRIVATE ESSAI_INCLURE_PRIVE)
elseif(ESSAI_CAS STREQUAL "prive_tests")
  target_compile_definitions(alife_bas_tests PRIVATE ESSAI_INCLURE_PRIVE)
elseif(NOT ESSAI_CAS STREQUAL "public")
  message(FATAL_ERROR "essai_isolement : cas inconnu ${ESSAI_CAS}.")
endif()
