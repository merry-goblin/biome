# SPDX-License-Identifier: MIT
#
# Projet de test de la bibliothèque C de Windows (T0.15, interface B2,
# critère C10). Seule la configuration est utilisée : rien n'est compilé.
# Après include(AlifeOptions), un exécutable et une bibliothèque statique sont
# créés ; le projet écrit (message STATUS) la valeur de la variable
# CMAKE_MSVC_RUNTIME_LIBRARY et la propriété MSVC_RUNTIME_LIBRARY de chaque
# cible, entre crochets, sur des lignes qui commencent par TRIAL_C_RUNTIME.
cmake_minimum_required(VERSION 3.25)
project(c_runtime_trial LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED BIOME_ROOT)
  message(FATAL_ERROR "c_runtime_trial : BIOME_ROOT est obligatoire.")
endif()

list(APPEND CMAKE_MODULE_PATH "${BIOME_ROOT}/cmake")
include(AlifeOptions)

add_executable(trial_executable program.cpp)
add_library(trial_static STATIC static.cpp)

message(STATUS "TRIAL_C_RUNTIME variable=[${CMAKE_MSVC_RUNTIME_LIBRARY}]")
foreach(_trial_target IN ITEMS trial_executable trial_static)
  get_target_property(_trial_value ${_trial_target} MSVC_RUNTIME_LIBRARY)
  message(STATUS "TRIAL_C_RUNTIME ${_trial_target}=[${_trial_value}]")
endforeach()
