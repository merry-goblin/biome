# SPDX-License-Identifier: MIT
#
# Projet de test de la graine de RapidCheck (T0.3, critères C7 et C8).
# Une brique d'en-têtes seuls, alea, dont les tests comptent deux cas Catch2 :
# « valeurs generees », propriété qui réussit en écrivant chaque valeur tirée
# (lignes VALEUR <n>), et « propriete en echec », propriété qui échoue toujours.
# BIOME_GRAINE_RAPIDCHECK n'est pas définie ici : la valeur par défaut du module
# s'applique, sauf si le test la donne à la configuration.
cmake_minimum_required(VERSION 3.25)
project(essai_graine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED BIOME_RACINE)
  message(FATAL_ERROR "essai_graine : BIOME_RACINE est obligatoire.")
endif()

option(BIOME_BUILD_TESTS "Construire les tests des briques" ON)
set(BIOME_BUILD_BENCHMARKS OFF)

list(APPEND CMAKE_MODULE_PATH "${BIOME_RACINE}/cmake")
include(AlifeOptions)
include(AlifeBrick)

find_package(Catch2 3 CONFIG REQUIRED)
find_package(rapidcheck CONFIG REQUIRED)
include(Catch)
enable_testing()

add_subdirectory(libs/alea)
