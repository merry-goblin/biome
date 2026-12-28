# SPDX-License-Identifier: MIT
#
# Projet de test de la bibliothèque C de Windows (T0.15, interface B2,
# critère C10). Seule la configuration est utilisée : rien n'est compilé.
# Après include(AlifeOptions), un exécutable et une bibliothèque statique sont
# créés ; le projet écrit (message STATUS) la valeur de la variable
# CMAKE_MSVC_RUNTIME_LIBRARY et la propriété MSVC_RUNTIME_LIBRARY de chaque
# cible, entre crochets, sur des lignes qui commencent par ESSAI_BIBLIOTHEQUE_C.
cmake_minimum_required(VERSION 3.25)
project(essai_bibliotheque_c LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED BIOME_RACINE)
  message(FATAL_ERROR "essai_bibliotheque_c : BIOME_RACINE est obligatoire.")
endif()

list(APPEND CMAKE_MODULE_PATH "${BIOME_RACINE}/cmake")
include(AlifeOptions)

add_executable(essai_executable programme.cpp)
add_library(essai_statique STATIC statique.cpp)

message(STATUS "ESSAI_BIBLIOTHEQUE_C variable=[${CMAKE_MSVC_RUNTIME_LIBRARY}]")
foreach(_trial_target IN ITEMS essai_executable essai_statique)
  get_target_property(_trial_value ${_trial_target} MSVC_RUNTIME_LIBRARY)
  message(STATUS "ESSAI_BIBLIOTHEQUE_C ${_trial_target}=[${_trial_value}]")
endforeach()
