# SPDX-License-Identifier: MIT
#
# Projet de test de l'isolement des briques (T0.3, critère C5).
# low (couche 0) a un en-tête privé src/low_internal.hpp ; high (couche 1)
# dépend de low ; top (couche 2) dépend de high, donc transitivement de low.
# -DTRIAL_CASE=<cas> choisit ce que chaque source inclut :
#   public             : toutes incluent l'en-tête public (contrôle positif) ;
#   private_direct     : high inclut low_internal.hpp par son nom ;
#   private_transitive : top inclut low_internal.hpp par son nom ;
#   private_tests      : les tests de low incluent low_internal.hpp par son nom.
cmake_minimum_required(VERSION 3.25)
project(isolation_trial LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED BIOME_ROOT OR NOT DEFINED TRIAL_CASE)
  message(FATAL_ERROR "isolation_trial : BIOME_ROOT et TRIAL_CASE sont obligatoires.")
endif()

option(BIOME_BUILD_TESTS "Construire les tests des briques" ON)
set(BIOME_BUILD_BENCHMARKS OFF)

list(APPEND CMAKE_MODULE_PATH "${BIOME_ROOT}/cmake")
include(AlifeOptions)
include(AlifeBrick)

# Préconditions de alife_add_brick quand les briques ont des tests (interface A).
find_package(Catch2 3 CONFIG REQUIRED)
find_package(rapidcheck CONFIG REQUIRED)
include(Catch)
enable_testing()

add_subdirectory(libs/low)
add_subdirectory(libs/high)
add_subdirectory(libs/top)

if(TRIAL_CASE STREQUAL "private_direct")
  target_compile_definitions(alife_high PRIVATE TRIAL_INCLUDE_PRIVATE)
elseif(TRIAL_CASE STREQUAL "private_transitive")
  target_compile_definitions(alife_top PRIVATE TRIAL_INCLUDE_PRIVATE)
elseif(TRIAL_CASE STREQUAL "private_tests")
  target_compile_definitions(alife_low_tests PRIVATE TRIAL_INCLUDE_PRIVATE)
elseif(NOT TRIAL_CASE STREQUAL "public")
  message(FATAL_ERROR "isolation_trial : cas inconnu ${TRIAL_CASE}.")
endif()
