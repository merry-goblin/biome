# SPDX-License-Identifier: MIT
#
# Tests des garde-fous (tranche T0.3, section I de la fiche) : un test ctest
# par module Python `test_*.py`, nommé `outils:<module sans le préfixe test_>`.
# Les modules reçoivent par l'environnement tout ce dont ils ont besoin pour
# configurer et compiler leurs projets CMake de test avec les mêmes outils que
# la compilation principale.

find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
find_package(Git REQUIRED)

# clang-format : désigné explicitement (en CI Linux : -DBIOME_CLANG_FORMAT=clang-format-18),
# sinon cherché. Une valeur donnée explicitement est gardée telle quelle : si
# l'outil désigné est absent, le test de formatage échoue au lieu de s'ignorer.
find_program(BIOME_CLANG_FORMAT NAMES clang-format-18 clang-format
  DOC "clang-format utilisé par les tests des garde-fous (vide : test de formatage non enregistré)")

# Chemins de recherche des paquets (Catch2, RapidCheck) pour les projets de test :
# dossier vcpkg_installed/<triplet> s'il est connu, puis CMAKE_PREFIX_PATH effectif.
set(_biome_vcpkg_installed "")
if(DEFINED VCPKG_INSTALLED_DIR AND DEFINED VCPKG_TARGET_TRIPLET)
  set(_biome_vcpkg_installed "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
endif()
set(_biome_prefixes ${_biome_vcpkg_installed} ${CMAKE_PREFIX_PATH})
list(REMOVE_DUPLICATES _biome_prefixes)
# Le « ; » d'une liste est échappé pour rester dans une seule variable d'environnement.
string(REPLACE ";" "\\;" _biome_prefixes_env "${_biome_prefixes}")

if(DEFINED BIOME_GRAINE_RAPIDCHECK AND NOT BIOME_GRAINE_RAPIDCHECK STREQUAL "")
  set(_biome_seed "${BIOME_GRAINE_RAPIDCHECK}")
else()
  set(_biome_seed "20261209")
endif()

if(BIOME_CLANG_FORMAT)
  set(_biome_clang_format "${BIOME_CLANG_FORMAT}")
else()
  set(_biome_clang_format "")
endif()

set(_biome_work_dir "${CMAKE_CURRENT_BINARY_DIR}/travail")
file(MAKE_DIRECTORY "${_biome_work_dir}")

set(_biome_env
  "PYTHONDONTWRITEBYTECODE=1"
  "BIOME_TEST_RACINE=${PROJECT_SOURCE_DIR}"
  "BIOME_TEST_CMAKE=${CMAKE_COMMAND}"
  "BIOME_TEST_CTEST=${CMAKE_CTEST_COMMAND}"
  "BIOME_TEST_GIT=${GIT_EXECUTABLE}"
  "BIOME_TEST_GENERATEUR=${CMAKE_GENERATOR}"
  "BIOME_TEST_PLATEFORME=${CMAKE_GENERATOR_PLATFORM}"
  "BIOME_TEST_TOOLSET=${CMAKE_GENERATOR_TOOLSET}"
  "BIOME_TEST_INSTANCE=${CMAKE_GENERATOR_INSTANCE}"
  "BIOME_TEST_MAKE=${CMAKE_MAKE_PROGRAM}"
  "BIOME_TEST_CXX=${CMAKE_CXX_COMPILER}"
  "BIOME_TEST_CXX_ID=${CMAKE_CXX_COMPILER_ID}"
  "BIOME_TEST_CXX_FRONTEND=${CMAKE_CXX_COMPILER_FRONTEND_VARIANT}"
  "BIOME_TEST_CONFIGURATION=$<CONFIG>"
  "BIOME_TEST_VCPKG_INSTALLE=${_biome_vcpkg_installed}"
  "BIOME_TEST_PREFIXES=${_biome_prefixes_env}"
  "BIOME_TEST_TRAVAIL=${_biome_work_dir}"
  "BIOME_TEST_CLANG_FORMAT=${_biome_clang_format}"
  "BIOME_TEST_GRAINE=${_biome_seed}")

file(GLOB _biome_modules CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/test_*.py")
list(SORT _biome_modules)
foreach(_module IN LISTS _biome_modules)
  get_filename_component(_name "${_module}" NAME_WE)
  string(REGEX REPLACE "^test_" "" _name "${_name}")
  # Le test de formatage n'est enregistré que si un clang-format est désigné ou trouvé.
  if(_name STREQUAL "style_format" AND NOT BIOME_CLANG_FORMAT)
    message(STATUS "Tests des garde-fous : clang-format introuvable, outils:style_format non enregistré")
    continue()
  endif()
  add_test(NAME "outils:${_name}"
    COMMAND "${Python3_EXECUTABLE}" -B "${_module}"
    WORKING_DIRECTORY "${_biome_work_dir}")
  set_tests_properties("outils:${_name}" PROPERTIES
    ENVIRONMENT "${_biome_env}"
    TIMEOUT 1200
    LABELS "outils")
  # Le plus long, de loin : lancé en premier (T0.17). Effet sur l'ordre seulement, jamais sur le verdict.
  if(_name STREQUAL "porte_fichiers")
    set_tests_properties("outils:${_name}" PROPERTIES COST 100)
  endif()
endforeach()
