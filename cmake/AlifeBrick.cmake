# SPDX-License-Identifier: MIT
#
# alife_add_brick(<nom> COUCHE <0-4> [DEPENDS <brique>...])
#
# Déclare une brique (voir conception/02 Architecture/Catalogue des briques) :
#   - bibliothèque `alife_<nom>`, alias `alife::<nom>` ; statique si `src/`
#     contient des sources, d'interface sinon ;
#   - seul `include/` est public, `src/` reste privé ;
#   - tests (`tests/*.cpp`, Catch2) et benchmarks (`bench/*.cpp`) s'ils existent ;
#   - la couche est enregistrée dans la propriété globale
#     ALIFE_BRICK_COUCHE_<nom>. La vérification de la règle des couches
#     arrive avec la tranche T0.3.
#
# Les briques sont déclarées dans libs/CMakeLists.txt par couche croissante.

function(alife_add_brick nom)
  cmake_parse_arguments(PARSE_ARGV 1 ARG "" "COUCHE" "DEPENDS")

  if(ARG_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "alife_add_brick(${nom}) : arguments inconnus : ${ARG_UNPARSED_ARGUMENTS}")
  endif()
  if(NOT DEFINED ARG_COUCHE OR NOT ARG_COUCHE MATCHES "^[0-4]$")
    message(FATAL_ERROR "alife_add_brick(${nom}) : COUCHE doit valoir 0, 1, 2, 3 ou 4.")
  endif()

  set(cible alife_${nom})
  file(GLOB_RECURSE sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

  if(sources)
    add_library(${cible} STATIC ${sources})
    target_include_directories(${cible}
      PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
      PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(${cible} PRIVATE alife::options)
    set(portee PUBLIC)
  else()
    add_library(${cible} INTERFACE)
    target_include_directories(${cible} INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    set(portee INTERFACE)
  endif()
  add_library(alife::${nom} ALIAS ${cible})
  target_compile_features(${cible} ${portee} cxx_std_20)

  foreach(dep IN LISTS ARG_DEPENDS)
    target_link_libraries(${cible} ${portee} alife::${dep})
  endforeach()

  set_property(GLOBAL PROPERTY ALIFE_BRICK_COUCHE_${nom} ${ARG_COUCHE})
  set_property(GLOBAL APPEND PROPERTY ALIFE_BRICKS ${nom})

  # Tests
  file(GLOB_RECURSE tests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
  if(BIOME_BUILD_TESTS AND tests)
    add_executable(${cible}_tests ${tests})
    target_link_libraries(${cible}_tests PRIVATE alife::${nom} alife::options Catch2::Catch2WithMain)
    catch_discover_tests(${cible}_tests
      TEST_PREFIX "${nom}:"
      DISCOVERY_MODE PRE_TEST)
  endif()

  # Benchmarks
  file(GLOB_RECURSE benchs CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bench/*.cpp")
  if(BIOME_BUILD_BENCHMARKS AND benchs)
    add_executable(${cible}_bench ${benchs})
    target_link_libraries(${cible}_bench PRIVATE alife::${nom} alife::options Catch2::Catch2WithMain)
  endif()
endfunction()
