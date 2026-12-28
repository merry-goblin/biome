# SPDX-License-Identifier: MIT
#
# Projet de test de l'intégration Catch2 de RapidCheck (T0.14, interface A2,
# critère C12). Seule la configuration est utilisée : rien n'est compilé.
# RapidCheck n'est pas cherché : il est représenté par des cibles importées
# vides, choisies par -DESSAI_RAPIDCHECK=<cible>[;<cible>...] (par exemple
# « rapidcheck », « rapidcheck::rapidcheck » ou « rapidcheck;rapidcheck_catch »).
# Les briques déclarées sont choisies par -DESSAI_BRIQUES=<dossier>[;<dossier>...]
# parmi « avec_tests » (brique verifiee, qui a un fichier de tests) et
# « sans_tests » (brique nue, sans tests). Les noms des briques diffèrent de
# ceux des dossiers : un nom de brique trouvé dans la sortie vient du message.
cmake_minimum_required(VERSION 3.25)
project(essai_rapidcheck_catch LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED BIOME_RACINE OR NOT DEFINED ESSAI_RAPIDCHECK OR NOT DEFINED ESSAI_BRIQUES)
  message(FATAL_ERROR
    "essai_rapidcheck_catch : BIOME_RACINE, ESSAI_RAPIDCHECK et ESSAI_BRIQUES sont obligatoires.")
endif()

option(BIOME_BUILD_TESTS "Construire les tests des briques" ON)
set(BIOME_BUILD_BENCHMARKS OFF)

list(APPEND CMAKE_MODULE_PATH "${BIOME_RACINE}/cmake")
include(AlifeOptions)
include(AlifeBrick)

find_package(Catch2 3 CONFIG REQUIRED)
include(Catch)
enable_testing()

# RapidCheck « trouvé » : cibles importées vides, sans find_package.
foreach(_trial_target IN LISTS ESSAI_RAPIDCHECK)
  add_library(${_trial_target} INTERFACE IMPORTED)
endforeach()

foreach(_trial_directory IN LISTS ESSAI_BRIQUES)
  add_subdirectory(libs/${_trial_directory})
endforeach()
