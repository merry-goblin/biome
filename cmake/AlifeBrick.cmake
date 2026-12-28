# SPDX-License-Identifier: MIT
#
# alife_add_brick(<nom> COUCHE <0-4> [DELAI_TESTS <secondes>] [DEPENDS <brique>...])
#
# Déclare une brique (conception/02 Architecture/Catalogue des briques ;
# tranche T0.3, interface A) :
#   - vérifie, dans cet ordre, les arguments, la couche, le délai des tests,
#     l'unicité du nom, puis pour chaque dépendance (dans l'ordre donné) qu'elle
#     est une brique déjà déclarée et que sa couche est inférieure ou égale ; la
#     première vérification en échec arrête la configuration avec un code stable
#     [ALIFE-ARGUMENTS], [ALIFE-COUCHE-INVALIDE], [ALIFE-DELAI],
#     [ALIFE-DOUBLON], [ALIFE-DEP-INCONNUE] ou [ALIFE-COUCHE] ;
#   - bibliothèque `alife_<nom>`, alias `alife::<nom>` ; statique si `src/`
#     contient des sources, d'interface sinon ; liée à ses dépendances ;
#   - seul `include/` est public, `src/` reste privé (y compris pour les tests
#     de la brique et pour les briques qui en dépendent, même indirectement) ;
#   - tests (`tests/*.cpp`) : exécutable `alife_<nom>_tests` lié à Catch2, à
#     RapidCheck et à son intégration Catch2 ; chaque cas Catch2 devient un test
#     ctest `<nom>:<cas>`, exécuté avec l'option `--rng-seed=<graine de Catch2>`
#     et l'environnement RC_PARAMS=seed=<graine de RapidCheck> (graines sous
#     leur forme décimale normalisée, voir plus bas), et arrêté par ctest au
#     bout du délai DELAI_TESTS (propriété TIMEOUT, voir plus bas) ;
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
# Délai des tests (ADR-0045 ; tranche T0.17, interface D) : DELAI_TESTS est la
# durée accordée à chaque cas Catch2 de la brique, en secondes, entier de 1 à
# 600 écrit sans zéro de tête ; 60 si l'argument est absent. Il arrête un test
# bloqué, il ne mesure pas la vitesse. Une brique n'en demande un plus long que
# pour un test long légitime ; au-delà de 600, le test relève de l'étage
# nocturne. La demande s'écrit dans libs/<nom>/CMakeLists.txt, fichier gelé :
# elle se décide donc avant la porte de la tranche.
#
# Graines fixes (ADR-0010), vérifiées à l'inclusion du module : une valeur qui
# n'est pas un entier décimal, ou qui dépasse sa borne, arrête la configuration
# avec le code [ALIFE-GRAINE-INVALIDE] et le nom de la variable. Zéros de tête
# admis ; les bornes se jugent sur la forme décimale normalisée (sans zéros de
# tête, `0` pour une valeur faite de zéros), qui est aussi la graine transmise
# aux tests (T0.15, interfaces A3 et A4).
#   - BIOME_GRAINE_RAPIDCHECK : entier de 0 à 2^64 - 1, 20261209 par défaut ;
#     transmise par RC_PARAMS=seed=<graine>. RapidCheck écrit lui-même
#     « Using configuration: seed=<graine> » sur la sortie d'erreur à sa
#     première utilisation : ctest --output-on-failure l'affiche avec l'échec.
#   - BIOME_GRAINE_CATCH2 : graine interne de Catch2 (générateurs aléatoires
#     GENERATE(random(...)), ordre aléatoire), entier de 0 à 2^32 - 1 (Catch2
#     n'accepte qu'un entier de 32 bits), 20261209 par défaut ; transmise par
#     l'option --rng-seed=<graine> de chaque cas (EXTRA_ARGS de
#     catch_discover_tests, sans effet sur la découverte). Un seul argument,
#     avec « = » : à partir de Catch2 3.16.1 (vcpkg), CatchAddTests.cmake met
#     EXTRA_ARGS entre guillemets, si bien que deux arguments
#     (--rng-seed <graine>) deviendraient un seul jeton « --rng-seed;<graine> »,
#     refusé par Catch2 ; la forme avec « = » est lue par Catch2 3.4 comme par
#     3.16.1. Catch2 lit cette option en base 0 : sans la normalisation,
#     `012345` serait lu en octal.
#     Catch2 écrit « Randomness seeded to: <graine> » au début de chaque cas,
#     visible avec ctest -V ou avec la sortie d'un échec.

include_guard(GLOBAL)

set(BIOME_GRAINE_RAPIDCHECK "20261209" CACHE STRING
  "Graine fixe de RapidCheck pour tous les tests (entier de 0 à 2^64 - 1)")
set(BIOME_GRAINE_CATCH2 "20261209" CACHE STRING
  "Graine fixe interne de Catch2 pour tous les tests (entier de 0 à 2^32 - 1)")

# Vérifie la graine contenue dans la variable `variable` (entier décimal de 0
# à `borne`, zéros de tête admis) et écrit sa forme décimale normalisée dans
# `sortie`. Graine invalide : refus à la configuration plutôt qu'à l'exécution
# des tests. `borne_texte` est la borne telle qu'écrite dans le message.
function(_alife_normalized_seed variable limit limit_text output)
  set(value "${${variable}}")
  # Une seule correspondance (REGEX MATCH) : `0*` gourmand laisse au moins un
  # chiffre au groupe, qui ne commence donc par 0 que s'il vaut 0. Une
  # substitution (REGEX REPLACE "^0+([0-9])") se répéterait sur la chaîne.
  if(NOT value MATCHES "^0*([0-9]+)$")
    message(FATAL_ERROR
      "[ALIFE-GRAINE-INVALIDE] : ${variable} (« ${value} ») "
      "doit être un entier décimal de 0 à ${limit}.")
  endif()
  set(digits "${CMAKE_MATCH_1}")
  string(LENGTH "${digits}" length)
  string(LENGTH "${limit}" limit_length)
  # Même nombre de chiffres, sans zéro de tête : l'ordre des chaînes est celui
  # des nombres.
  if(length GREATER limit_length
     OR (length EQUAL limit_length AND digits STRGREATER limit))
    message(FATAL_ERROR
      "[ALIFE-GRAINE-INVALIDE] : ${variable} (« ${value} ») "
      "dépasse ${limit} (${limit_text}).")
  endif()
  set(${output} "${digits}" PARENT_SCOPE)
endfunction()

# Graines des deux bibliothèques, sous leur forme normalisée (`sortie_rapidcheck`,
# `sortie_catch2`).
function(_alife_seeds rapidcheck_output catch2_output)
  _alife_normalized_seed(BIOME_GRAINE_RAPIDCHECK "18446744073709551615" "2^64 - 1" rapidcheck)
  _alife_normalized_seed(BIOME_GRAINE_CATCH2 "4294967295" "2^32 - 1" catch2)
  set(${rapidcheck_output} "${rapidcheck}" PARENT_SCOPE)
  set(${catch2_output} "${catch2}" PARENT_SCOPE)
endfunction()

# Vérification à l'inclusion du module (le résultat est recalculé par
# alife_add_brick, qui peut être appelée depuis un autre dossier).
_alife_seeds(_alife_rapidcheck_seed _alife_catch2_seed)
unset(_alife_rapidcheck_seed)
unset(_alife_catch2_seed)

function(alife_add_brick name)
  cmake_parse_arguments(PARSE_ARGV 1 ARG "" "COUCHE;DELAI_TESTS" "DEPENDS")

  # 1. Arguments inconnus.
  if(ARG_UNPARSED_ARGUMENTS)
    list(JOIN ARG_UNPARSED_ARGUMENTS " " unknown)
    message(FATAL_ERROR
      "alife_add_brick(${name}) [ALIFE-ARGUMENTS] : arguments inconnus : ${unknown}.")
  endif()

  # 2. Couche absente ou hors de 0 à 4.
  if(NOT DEFINED ARG_COUCHE OR NOT ARG_COUCHE MATCHES "^[0-4]$")
    message(FATAL_ERROR
      "alife_add_brick(${name}) [ALIFE-COUCHE-INVALIDE] : COUCHE doit valoir 0, 1, 2, 3 ou 4.")
  endif()

  # 3. Délai des tests hors de 1 à 600. La présence du mot-clé se lit dans ARGN :
  # sans valeur, ou avec une valeur vide (politique CMP0174 ancienne), il laisse
  # ARG_DELAI_TESTS non définie, comme s'il était absent.
  set(test_timeout 60)
  if("DELAI_TESTS" IN_LIST ARGN)
    set(test_timeout "${ARG_DELAI_TESTS}")
  endif()
  if(NOT test_timeout MATCHES "^[1-9][0-9]*$" OR test_timeout GREATER 600)
    message(FATAL_ERROR
      "alife_add_brick(${name}) [ALIFE-DELAI] : DELAI_TESTS (« ${test_timeout} ») doit être un "
      "nombre entier de secondes de 1 à 600, sans zéro de tête.")
  endif()

  # 4. Doublon.
  get_property(already_declared GLOBAL PROPERTY ALIFE_BRICK_COUCHE_${name} SET)
  if(already_declared)
    message(FATAL_ERROR
      "alife_add_brick(${name}) [ALIFE-DOUBLON] : la brique ${name} est déjà déclarée.")
  endif()

  # 5 et 6, dépendance par dépendance : déclarée avant, couche inférieure ou égale.
  foreach(dep IN LISTS ARG_DEPENDS)
    get_property(dep_declared GLOBAL PROPERTY ALIFE_BRICK_COUCHE_${dep} SET)
    if(NOT dep_declared)
      message(FATAL_ERROR
        "alife_add_brick(${name}) [ALIFE-DEP-INCONNUE] : ${dep} n'est pas une brique déclarée "
        "avant ${name} ; la déclarer plus haut dans libs/CMakeLists.txt, ou corriger son nom.")
    endif()
    get_property(dep_layer GLOBAL PROPERTY ALIFE_BRICK_COUCHE_${dep})
    if(dep_layer GREATER ARG_COUCHE)
      message(FATAL_ERROR
        "alife_add_brick(${name}) [ALIFE-COUCHE] : ${name} (couche ${ARG_COUCHE}) ne peut pas "
        "dépendre de ${dep} (couche ${dep_layer}) ; une brique ne dépend que de briques de "
        "couche inférieure ou égale.")
    endif()
  endforeach()

  set(target alife_${name})
  file(GLOB_RECURSE sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

  if(sources)
    add_library(${target} STATIC ${sources})
    target_include_directories(${target}
      PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
      PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    set(visibility PUBLIC)
  else()
    add_library(${target} INTERFACE)
    target_include_directories(${target} INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    set(visibility INTERFACE)
  endif()
  add_library(alife::${name} ALIAS ${target})
  target_compile_features(${target} ${visibility} cxx_std_20)

  foreach(dep IN LISTS ARG_DEPENDS)
    target_link_libraries(${target} ${visibility} alife::${dep})
  endforeach()

  set_property(GLOBAL PROPERTY ALIFE_BRICK_COUCHE_${name} ${ARG_COUCHE})
  set_property(GLOBAL APPEND PROPERTY ALIFE_BRICKS ${name})

  # Tests : Catch2, RapidCheck et son intégration Catch2 (<rapidcheck/catch.h>).
  file(GLOB_RECURSE tests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
  if(BIOME_BUILD_TESTS AND tests)
    _alife_rapidcheck_targets(${name} rapidcheck_targets)
    _alife_seeds(rapidcheck_seed catch2_seed)
    add_executable(${target}_tests ${tests})
    target_link_libraries(${target}_tests PRIVATE
      alife::${name} Catch2::Catch2WithMain ${rapidcheck_targets})
    catch_discover_tests(${target}_tests
      TEST_PREFIX "${name}:"
      DISCOVERY_MODE PRE_TEST
      EXTRA_ARGS --rng-seed=${catch2_seed}
      PROPERTIES
        ENVIRONMENT "RC_PARAMS=seed=${rapidcheck_seed}"
        TIMEOUT ${test_timeout})
  endif()

  # Benchmarks
  file(GLOB_RECURSE benchmarks CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bench/*.cpp")
  if(BIOME_BUILD_BENCHMARKS AND benchmarks)
    add_executable(${target}_bench ${benchmarks})
    target_link_libraries(${target}_bench PRIVATE alife::${name} Catch2::Catch2WithMain)
  endif()
endfunction()

# Cibles importées de RapidCheck et de son intégration Catch2. Le port vcpkg
# exporte `rapidcheck` et `rapidcheck_catch` (sans espace de noms) ; les noms
# avec espace de noms sont acceptés au cas où un port les fournirait.
# L'intégration Catch2 est obligatoire (T0.14, interface A2) : son absence
# arrête la configuration au lieu d'être tolérée en silence. `nom` est le nom
# de la brique, cité dans le message.
function(_alife_rapidcheck_targets name output)
  set(targets "")
  if(TARGET rapidcheck)
    list(APPEND targets rapidcheck)
  elseif(TARGET rapidcheck::rapidcheck)
    list(APPEND targets rapidcheck::rapidcheck)
  else()
    message(FATAL_ERROR
      "alife_add_brick : RapidCheck introuvable ; le projet doit appeler "
      "find_package(rapidcheck CONFIG REQUIRED) avant de déclarer une brique qui a des tests.")
  endif()
  if(TARGET rapidcheck_catch)
    list(APPEND targets rapidcheck_catch)
  elseif(TARGET rapidcheck::rapidcheck_catch)
    list(APPEND targets rapidcheck::rapidcheck_catch)
  else()
    message(FATAL_ERROR
      "alife_add_brick(${name}) [ALIFE-RAPIDCHECK-CATCH] : intégration Catch2 de RapidCheck "
      "introuvable (cible rapidcheck_catch) ; installer RapidCheck avec son intégration Catch2.")
  endif()
  set(${output} ${targets} PARENT_SCOPE)
endfunction()
