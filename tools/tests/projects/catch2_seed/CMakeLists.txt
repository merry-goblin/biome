# SPDX-License-Identifier: MIT
#
# Projet de test de la graine interne de Catch2 (T0.15, interface A3, critères
# C7 à C9). Une brique d'en-têtes seuls, chance, dont les tests comptent deux
# cas Catch2 qui écrivent les valeurs tirées par un générateur aléatoire de
# Catch2 (GENERATE(take(n, random(a, b)))) : « tirages premier cas » (lignes
# TIRAGE_A <n>, et la valeur de RC_PARAMS reçue) et « tirages second cas »
# (lignes TIRAGE_B <n>). BIOME_CATCH2_SEED n'est pas définie ici : la valeur
# par défaut du module s'applique, sauf si le test la donne à la configuration.
cmake_minimum_required(VERSION 3.25)
project(catch2_seed_trial LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED BIOME_ROOT)
  message(FATAL_ERROR "catch2_seed_trial : BIOME_ROOT est obligatoire.")
endif()

option(BIOME_BUILD_TESTS "Construire les tests des briques" ON)
set(BIOME_BUILD_BENCHMARKS OFF)

list(APPEND CMAKE_MODULE_PATH "${BIOME_ROOT}/cmake")
include(AlifeOptions)
include(AlifeBrick)

find_package(Catch2 3 CONFIG REQUIRED)
find_package(rapidcheck CONFIG REQUIRED)
include(Catch)
enable_testing()

add_subdirectory(libs/chance)
