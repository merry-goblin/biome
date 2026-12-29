# SPDX-License-Identifier: MIT
#
# Projet de test du délai par brique (T0.17, interface D, critère C3). Seule la
# configuration est utilisée : rien n'est compilé, aucun test n'est découvert.
# Catch2 et RapidCheck sont représentés par des cibles importées vides, et
# catch_discover_tests par la fonction ci-dessous, qui écrit dans
# <build>/properties.txt une ligne « <cible>|<propriété>|<valeur> » par
# propriété reçue. Les refus se vérifient à part, sans projet : rejection.cmake.
cmake_minimum_required(VERSION 3.25)
project(test_timeout_trial LANGUAGES CXX)

if(NOT DEFINED BIOME_ROOT)
  message(FATAL_ERROR "test_timeout_trial : BIOME_ROOT est obligatoire.")
endif()

set(BIOME_BUILD_TESTS ON)
set(BIOME_BUILD_BENCHMARKS OFF)

list(APPEND CMAKE_MODULE_PATH "${BIOME_ROOT}/cmake")
include(AlifeOptions)
include(AlifeBrick)

foreach(_trial_target IN ITEMS Catch2::Catch2WithMain rapidcheck rapidcheck_catch)
  add_library(${_trial_target} INTERFACE IMPORTED)
endforeach()

file(WRITE "${CMAKE_BINARY_DIR}/properties.txt" "")
# Mêmes mots-clés que la fonction de Catch2 (3.4 à 3.16).
function(catch_discover_tests target)
  cmake_parse_arguments(PARSE_ARGV 1 TRIAL ""
    "TEST_PREFIX;TEST_SUFFIX;WORKING_DIRECTORY;TEST_LIST;REPORTER;OUTPUT_DIR;OUTPUT_PREFIX;OUTPUT_SUFFIX;DISCOVERY_MODE"
    "TEST_SPEC;EXTRA_ARGS;PROPERTIES;DL_PATHS;DL_FRAMEWORK_PATHS")
  while(TRIAL_PROPERTIES)
    list(POP_FRONT TRIAL_PROPERTIES _trial_name _trial_value)
    file(APPEND "${CMAKE_BINARY_DIR}/properties.txt" "${target}|${_trial_name}|${_trial_value}\n")
  endwhile()
endfunction()

# declare(<arguments de alife_add_brick>...) : le même dossier sert à chaque brique.
macro(declare name)
  set(TRIAL_ARGUMENTS ${name} ${ARGN})
  add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/brick" "bricks/${name}")
endmacro()

declare(ordinary LAYER 0)
declare(slow LAYER 0 TEST_TIMEOUT 120)
declare(minimal LAYER 0 TEST_TIMEOUT 1)
declare(maximal LAYER 0 TEST_TIMEOUT 600 DEPENDS ordinary)
