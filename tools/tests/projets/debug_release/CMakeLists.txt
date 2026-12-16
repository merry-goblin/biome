# SPDX-License-Identifier: MIT
#
# Projet de test « Debug = Release » (T0.15, interface D, critères C11 à C13 ;
# ADR-0043). Un seul programme, debug_release, compilé avec les options
# communes du projet (include(AlifeOptions)) en Debug et en Release, puis lancé
# dans les deux configurations. Il écrit chaque résultat sous la forme de ses
# bits (hexadécimal), une ligne par résultat : « <bloc> <nom> <indice> <bits> ».
# L'exécutable est rangé dans sortie/<configuration>/, quel que soit le
# générateur (une ou plusieurs configurations).
cmake_minimum_required(VERSION 3.25)
project(essai_debug_release LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED BIOME_RACINE)
  message(FATAL_ERROR "essai_debug_release : BIOME_RACINE est obligatoire.")
endif()

list(APPEND CMAKE_MODULE_PATH "${BIOME_RACINE}/cmake")
include(AlifeOptions)

add_executable(debug_release debug_release.cpp)
set_target_properties(debug_release PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/sortie/$<CONFIG>")
