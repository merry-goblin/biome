# SPDX-License-Identifier: MIT
#
# Projet de test du délai par brique (T0.17, interface D, critère C3). Seule la
# configuration est utilisée : rien n'est compilé, aucun test n'est découvert.
# Catch2 et RapidCheck sont représentés par des cibles importées vides, et
# catch_discover_tests par la fonction ci-dessous, qui écrit dans
# <build>/proprietes.txt une ligne « <cible>|<propriété>|<valeur> » par
# propriété reçue. Les refus se vérifient à part, sans projet : refus.cmake.
cmake_minimum_required(VERSION 3.25)
project(essai_delai LANGUAGES CXX)

if(NOT DEFINED BIOME_RACINE)
  message(FATAL_ERROR "essai_delai : BIOME_RACINE est obligatoire.")
endif()

set(BIOME_BUILD_TESTS ON)
set(BIOME_BUILD_BENCHMARKS OFF)

list(APPEND CMAKE_MODULE_PATH "${BIOME_RACINE}/cmake")
include(AlifeOptions)
include(AlifeBrick)

foreach(_trial_target IN ITEMS Catch2::Catch2WithMain rapidcheck rapidcheck_catch)
  add_library(${_trial_target} INTERFACE IMPORTED)
endforeach()

file(WRITE "${CMAKE_BINARY_DIR}/proprietes.txt" "")
# Mêmes mots-clés que la fonction de Catch2 (3.4 à 3.16).
function(catch_discover_tests target)
  cmake_parse_arguments(PARSE_ARGV 1 ESSAI ""
    "TEST_PREFIX;TEST_SUFFIX;WORKING_DIRECTORY;TEST_LIST;REPORTER;OUTPUT_DIR;OUTPUT_PREFIX;OUTPUT_SUFFIX;DISCOVERY_MODE"
    "TEST_SPEC;EXTRA_ARGS;PROPERTIES;DL_PATHS;DL_FRAMEWORK_PATHS")
  while(ESSAI_PROPERTIES)
    list(POP_FRONT ESSAI_PROPERTIES _trial_name _trial_value)
    file(APPEND "${CMAKE_BINARY_DIR}/proprietes.txt" "${target}|${_trial_name}|${_trial_value}\n")
  endwhile()
endfunction()

# declarer(<arguments de alife_add_brick>...) : le même dossier sert à chaque brique.
macro(declare name)
  set(ESSAI_ARGUMENTS ${name} ${ARGN})
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/brique" "briques/${name}")
endmacro()

declare(ordinaire COUCHE 0)
declare(lente COUCHE 0 DELAI_TESTS 120)
declare(minimale COUCHE 0 DELAI_TESTS 1)
declare(maximale COUCHE 0 DELAI_TESTS 600 DEPENDS ordinaire)
