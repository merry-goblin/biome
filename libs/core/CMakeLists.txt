# SPDX-License-Identifier: MIT
alife_add_brick(core COUCHE 0)

target_compile_definitions(alife_core PRIVATE ALIFE_VERSION="${PROJECT_VERSION}")

# Tests de non-compilation de core (tranche T0.4, interface N, points N4 et N9). Écrits par le
# rédacteur de tests avant la porte ; propres à core (un mécanisme commun à toutes les briques
# relèvera d'une tranche d'outillage).
#
# Pour chaque tests/non_compilation/<cas>.cpp :
#   - bibliothèque OBJECT alife_core_nc_<cas>, exclue de la construction par défaut
#     (EXCLUDE_FROM_ALL ; EXCLUDE_FROM_DEFAULT_BUILD pour « Générer la solution » dans Visual
#     Studio), liée à alife::core, compilée avec ALIFE_NON_COMPILATION (variante interdite) ;
#     avertissements non promus en erreurs (N9 : seules les vraies erreurs comptent) ;
#   - test ctest core:non_compilation:<cas>, qui construit la cible seule et rend le verdict
#     (script verifier_non_compilation.cmake, N5) : résultat attendu « failure » pour un cas,
#     « success » pour un contrôle (fichier controle_*.cpp, N10).
# Les témoins (mêmes fichiers, sans ALIFE_NON_COMPILATION) sont compilés dans alife_core_tests,
# qui prend tous les tests/*.cpp (alife_add_brick).
# Pas de WILL_FAIL : il inverserait le verdict quelle que soit la cause de l'échec. Le verrou
# RESOURCE_LOCK empêche deux de ces tests de construire en même temps sous ctest -j.
if(BIOME_BUILD_TESTS)
  file(GLOB alife_core_nc_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/non_compilation/*.cpp")
  foreach(alife_core_nc_source IN LISTS alife_core_nc_sources)
    get_filename_component(alife_core_nc_case "${alife_core_nc_source}" NAME_WE)
    if(NOT alife_core_nc_case MATCHES "^[a-z_]+$")
      message(FATAL_ERROR
        "libs/core [ALIFE-NC-NOM] : tests/non_compilation/${alife_core_nc_case}.cpp : le nom d'un "
        "cas s'écrit en minuscules ASCII et « _ » (T0.4, N1).")
    endif()
    set(alife_core_nc_target alife_core_nc_${alife_core_nc_case})
    add_library(${alife_core_nc_target} OBJECT "${alife_core_nc_source}")
    set_target_properties(${alife_core_nc_target} PROPERTIES
      EXCLUDE_FROM_ALL TRUE
      EXCLUDE_FROM_DEFAULT_BUILD TRUE)
    target_link_libraries(${alife_core_nc_target} PRIVATE alife::core)
    target_compile_definitions(${alife_core_nc_target} PRIVATE ALIFE_NON_COMPILATION)
    if(MSVC)
      target_compile_options(${alife_core_nc_target} PRIVATE /WX-)
    else()
      target_compile_options(${alife_core_nc_target} PRIVATE -Wno-error)
    endif()
    if(alife_core_nc_case MATCHES "^controle_")
      set(alife_core_nc_expected success)
    else()
      set(alife_core_nc_expected failure)
    endif()
    add_test(NAME core:non_compilation:${alife_core_nc_case}
      COMMAND "${CMAKE_COMMAND}"
        "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
        "-DBUILD_TARGET=${alife_core_nc_target}"
        "-DCONFIGURATION=$<CONFIG>"
        "-DSOURCE_FILE=${alife_core_nc_case}.cpp"
        "-DEXPECTED=${alife_core_nc_expected}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/non_compilation/verifier_non_compilation.cmake")
    set_tests_properties(core:non_compilation:${alife_core_nc_case} PROPERTIES
      LABELS non_compilation
      RESOURCE_LOCK alife_core_non_compilation
      TIMEOUT 300)
  endforeach()
endif()
