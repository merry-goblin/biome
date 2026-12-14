# SPDX-License-Identifier: MIT
#
# alife_add_brick(<nom> COUCHE <0-4> [DEPENDS <brique>...])
#
# Déclare une brique (conception/02 Architecture/Catalogue des briques ;
# tranche T0.3, interface A) :
#   - vérifie, dans cet ordre, les arguments, la couche, l'unicité du nom, puis
#     pour chaque dépendance (dans l'ordre donné) qu'elle est une brique déjà
#     déclarée et que sa couche est inférieure ou égale ; la première
#     vérification en échec arrête la configuration avec un code stable
#     [ALIFE-ARGUMENTS], [ALIFE-COUCHE-INVALIDE], [ALIFE-DOUBLON],
#     [ALIFE-DEP-INCONNUE] ou [ALIFE-COUCHE] ;
#   - bibliothèque `alife_<nom>`, alias `alife::<nom>` ; statique si `src/`
#     contient des sources, d'interface sinon ; liée à ses dépendances ;
#   - seul `include/` est public, `src/` reste privé (y compris pour les tests
#     de la brique et pour les briques qui en dépendent, même indirectement) ;
#   - tests (`tests/*.cpp`) : exécutable `alife_<nom>_tests` lié à Catch2, à
#     RapidCheck et à son intégration Catch2 ; chaque cas Catch2 devient un test
#     ctest `<nom>:<cas>`, exécuté avec RC_PARAMS=seed=<BIOME_GRAINE_RAPIDCHECK> ;
#     si l'intégration Catch2 de RapidCheck manque (ni `rapidcheck_catch` ni
#     `rapidcheck::rapidcheck_catch`), la configuration échoue avec le code
#     [ALIFE-RAPIDCHECK-CATCH] (tranche T0.14, interface A2) ;
#   - benchmarks (`bench/*.cpp`) s'ils existent ;
#   - enregistrement : propriété globale ALIFE_BRICK_COUCHE_<nom> (la couche)
#     et liste globale ALIFE_BRICKS.
#
# Préconditions : include(AlifeOptions) et include(AlifeBrick) faits ; si les
# tests sont construits, Catch2 3 et RapidCheck trouvés (find_package CONFIG)
# et le module Catch inclus.
#
# Les briques sont déclarées dans libs/CMakeLists.txt par couche croissante
# (convention) ; une dépendance doit être déclarée avant (vérifié).
#
# Graine de RapidCheck (ADR-0010) : variable de cache BIOME_GRAINE_RAPIDCHECK,
# entier décimal de 0 à 2^64 - 1, 20261209 par défaut. RapidCheck écrit
# lui-même « Using configuration: seed=<graine> » sur la sortie d'erreur à sa
# première utilisation : ctest --output-on-failure l'affiche avec l'échec.

include_guard(GLOBAL)

set(BIOME_GRAINE_RAPIDCHECK "20261209" CACHE STRING
  "Graine fixe de RapidCheck pour tous les tests (entier de 0 à 2^64 - 1)")

# Graine hors bornes : refus à la configuration plutôt qu'à l'exécution des
# tests (RapidCheck s'arrêterait sur une erreur de lecture de RC_PARAMS).
if(NOT BIOME_GRAINE_RAPIDCHECK MATCHES "^[0-9]+$")
  message(FATAL_ERROR
    "[ALIFE-GRAINE-INVALIDE] : BIOME_GRAINE_RAPIDCHECK (« ${BIOME_GRAINE_RAPIDCHECK} ») "
    "doit être un entier décimal de 0 à 18446744073709551615.")
endif()
string(REGEX REPLACE "^0+([0-9])" "\\1" _alife_graine_chiffres "${BIOME_GRAINE_RAPIDCHECK}")
string(LENGTH "${_alife_graine_chiffres}" _alife_graine_longueur)
if(_alife_graine_longueur GREATER 20
   OR (_alife_graine_longueur EQUAL 20
       AND _alife_graine_chiffres STRGREATER "18446744073709551615"))
  message(FATAL_ERROR
    "[ALIFE-GRAINE-INVALIDE] : BIOME_GRAINE_RAPIDCHECK (« ${BIOME_GRAINE_RAPIDCHECK} ») "
    "dépasse 18446744073709551615 (2^64 - 1).")
endif()
unset(_alife_graine_chiffres)
unset(_alife_graine_longueur)

function(alife_add_brick nom)
  cmake_parse_arguments(PARSE_ARGV 1 ARG "" "COUCHE" "DEPENDS")

  # 1. Arguments inconnus.
  if(ARG_UNPARSED_ARGUMENTS)
    list(JOIN ARG_UNPARSED_ARGUMENTS " " inconnus)
    message(FATAL_ERROR
      "alife_add_brick(${nom}) [ALIFE-ARGUMENTS] : arguments inconnus : ${inconnus}.")
  endif()

  # 2. Couche absente ou hors de 0 à 4.
  if(NOT DEFINED ARG_COUCHE OR NOT ARG_COUCHE MATCHES "^[0-4]$")
    message(FATAL_ERROR
      "alife_add_brick(${nom}) [ALIFE-COUCHE-INVALIDE] : COUCHE doit valoir 0, 1, 2, 3 ou 4.")
  endif()

  # 3. Doublon.
  get_property(deja_declaree GLOBAL PROPERTY ALIFE_BRICK_COUCHE_${nom} SET)
  if(deja_declaree)
    message(FATAL_ERROR
      "alife_add_brick(${nom}) [ALIFE-DOUBLON] : la brique ${nom} est déjà déclarée.")
  endif()

  # 4 et 5, dépendance par dépendance : déclarée avant, couche inférieure ou égale.
  foreach(dep IN LISTS ARG_DEPENDS)
    get_property(dep_declaree GLOBAL PROPERTY ALIFE_BRICK_COUCHE_${dep} SET)
    if(NOT dep_declaree)
      message(FATAL_ERROR
        "alife_add_brick(${nom}) [ALIFE-DEP-INCONNUE] : ${dep} n'est pas une brique déclarée "
        "avant ${nom} ; la déclarer plus haut dans libs/CMakeLists.txt, ou corriger son nom.")
    endif()
    get_property(couche_dep GLOBAL PROPERTY ALIFE_BRICK_COUCHE_${dep})
    if(couche_dep GREATER ARG_COUCHE)
      message(FATAL_ERROR
        "alife_add_brick(${nom}) [ALIFE-COUCHE] : ${nom} (couche ${ARG_COUCHE}) ne peut pas "
        "dépendre de ${dep} (couche ${couche_dep}) ; une brique ne dépend que de briques de "
        "couche inférieure ou égale.")
    endif()
  endforeach()

  set(cible alife_${nom})
  file(GLOB_RECURSE sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

  if(sources)
    add_library(${cible} STATIC ${sources})
    target_include_directories(${cible}
      PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
      PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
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

  # Tests : Catch2, RapidCheck et son intégration Catch2 (<rapidcheck/catch.h>).
  file(GLOB_RECURSE tests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
  if(BIOME_BUILD_TESTS AND tests)
    _alife_cibles_rapidcheck(${nom} rapidcheck_cibles)
    add_executable(${cible}_tests ${tests})
    target_link_libraries(${cible}_tests PRIVATE
      alife::${nom} Catch2::Catch2WithMain ${rapidcheck_cibles})
    catch_discover_tests(${cible}_tests
      TEST_PREFIX "${nom}:"
      DISCOVERY_MODE PRE_TEST
      PROPERTIES ENVIRONMENT "RC_PARAMS=seed=${BIOME_GRAINE_RAPIDCHECK}")
  endif()

  # Benchmarks
  file(GLOB_RECURSE benchs CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bench/*.cpp")
  if(BIOME_BUILD_BENCHMARKS AND benchs)
    add_executable(${cible}_bench ${benchs})
    target_link_libraries(${cible}_bench PRIVATE alife::${nom} Catch2::Catch2WithMain)
  endif()
endfunction()

# Cibles importées de RapidCheck et de son intégration Catch2. Le port vcpkg
# exporte `rapidcheck` et `rapidcheck_catch` (sans espace de noms) ; les noms
# avec espace de noms sont acceptés au cas où un port les fournirait.
# L'intégration Catch2 est obligatoire (T0.14, interface A2) : son absence
# arrête la configuration au lieu d'être tolérée en silence. `nom` est le nom
# de la brique, cité dans le message.
function(_alife_cibles_rapidcheck nom sortie)
  set(cibles "")
  if(TARGET rapidcheck)
    list(APPEND cibles rapidcheck)
  elseif(TARGET rapidcheck::rapidcheck)
    list(APPEND cibles rapidcheck::rapidcheck)
  else()
    message(FATAL_ERROR
      "alife_add_brick : RapidCheck introuvable ; le projet doit appeler "
      "find_package(rapidcheck CONFIG REQUIRED) avant de déclarer une brique qui a des tests.")
  endif()
  if(TARGET rapidcheck_catch)
    list(APPEND cibles rapidcheck_catch)
  elseif(TARGET rapidcheck::rapidcheck_catch)
    list(APPEND cibles rapidcheck::rapidcheck_catch)
  else()
    message(FATAL_ERROR
      "alife_add_brick(${nom}) [ALIFE-RAPIDCHECK-CATCH] : intégration Catch2 de RapidCheck "
      "introuvable (cible rapidcheck_catch) ; installer RapidCheck avec son intégration Catch2.")
  endif()
  set(${sortie} ${cibles} PARENT_SCOPE)
endfunction()
