# SPDX-License-Identifier: MIT
#
# Verdict d'un test de non-compilation de la brique core (tranche T0.4, interface N, point N5).
#
#   cmake -DBUILD_DIR=<dossier de construction> -DBUILD_TARGET=<cible>
#         -DCONFIGURATION=<configuration> -DSOURCE_FILE=<cas>.cpp -DEXPECTED=failure|success
#         -P verifier_non_compilation.cmake
#
# Construit la cible seule (cmake --build <dossier> --target <cible> --parallel 1, avec
# --config <configuration> si elle n'est pas vide), sorties standard et d'erreur fusionnées dans
# une même variable, délai de 240 s (le test ctest en a 300 : un dépassement finit sur un message
# clair, avec la sortie partielle).
#
# Résultat attendu « failure » (un cas) :
#   - résultat qui n'est pas un entier (délai dépassé, programme introuvable) : échec du test ;
#   - code 0 : échec du test (« le cas <cas> compile alors qu'il ne devrait pas ») ;
#   - code non nul sans diagnostic d'erreur situé dans <cas>.cpp : échec du test (« échec de
#     construction sans erreur de compilation dans <cas>.cpp ») ;
#   - code non nul et au moins un diagnostic d'erreur situé dans <cas>.cpp : succès.
# Résultat attendu « success » (un contrôle, N10) : code 0, succès ; tout autre résultat, échec.
# Chaque échec affiche la sortie de la construction.
#
# Diagnostic d'erreur situé dans <cas>.cpp : une ligne qui contient le nom du fichier, précédé
# d'un séparateur de chemin (/ ou \) ou du début de la ligne (espaces de tête admises),
# immédiatement suivi d'une position (Clang : « :<ligne>:<colonne>: » ; MSVC : « (<ligne>) » ou
# « (<ligne>,<colonne>) », puis « : » après d'éventuelles espaces), puis, plus loin sur la même
# ligne, du mot « error » (mot entier : « -Werror » ne compte pas ; jamais traduit par MSBuild).
# Les séquences de couleur (échappements ANSI) sont retirées avant l'examen. La ligne de commande
# affichée par Ninja, qui cite le fichier suivi d'une espace, ne satisfait jamais la règle.

cmake_minimum_required(VERSION 3.25)

# --- Arguments ----------------------------------------------------------------------------------
foreach(variable IN ITEMS BUILD_DIR BUILD_TARGET SOURCE_FILE EXPECTED)
  if(NOT DEFINED ${variable} OR "${${variable}}" STREQUAL "")
    message(FATAL_ERROR "verifier_non_compilation : -D${variable}=... manquant.")
  endif()
endforeach()
if(NOT EXPECTED MATCHES "^(failure|success)$")
  message(FATAL_ERROR
    "verifier_non_compilation : EXPECTED vaut « ${EXPECTED} » ; valeurs permises : "
    "failure, success.")
endif()
# Nom de fichier en minuscules ASCII et « _ » (N1) : il entre tel quel dans l'expression
# régulière ci-dessous, après échappement du point.
if(NOT SOURCE_FILE MATCHES "^[a-z_]+\\.cpp$")
  message(FATAL_ERROR
    "verifier_non_compilation : SOURCE_FILE vaut « ${SOURCE_FILE} » ; attendu <cas>.cpp, <cas> en "
    "minuscules ASCII et « _ ».")
endif()
string(REGEX REPLACE "\\.cpp$" "" case "${SOURCE_FILE}")

# --- Construction de la cible seule -------------------------------------------------------------
set(command "${CMAKE_COMMAND}" --build "${BUILD_DIR}" --target "${BUILD_TARGET}" --parallel 1)
if(DEFINED CONFIGURATION AND NOT "${CONFIGURATION}" STREQUAL "")
  list(APPEND command --config "${CONFIGURATION}")
endif()
list(JOIN command " " shown_command)

execute_process(
  COMMAND ${command}
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output
  ERROR_VARIABLE output
  TIMEOUT 240)

set(reminder "Commande : ${shown_command}\nSortie de la construction :\n${output}")

# --- Verdict ------------------------------------------------------------------------------------
if(NOT result MATCHES "^-?[0-9]+$")
  message(FATAL_ERROR
    "core:non_compilation:${case} : la construction de ${BUILD_TARGET} n'a pas abouti à un code de "
    "retour (${result}) : délai dépassé ou programme introuvable.\n${reminder}")
endif()

if(EXPECTED STREQUAL "success")
  if(NOT result EQUAL 0)
    message(FATAL_ERROR
      "core:non_compilation:${case} : la construction de ${BUILD_TARGET} échoue (code ${result}) "
      "alors que ce contrôle doit compiler ; les avertissements comptent-ils encore comme des "
      "erreurs dans les cibles alife_core_nc_* ?\n${reminder}")
  endif()
  message(STATUS
    "core:non_compilation:${case} : la construction de ${BUILD_TARGET} aboutit, comme attendu "
    "(contrôle).")
else()
  if(result EQUAL 0)
    message(FATAL_ERROR
      "core:non_compilation:${case} : le cas ${case} compile alors qu'il ne devrait pas.\n"
      "${reminder}")
  endif()

  # Séquences de couleur retirées, puis une fin de ligne ajoutée au début et à la fin : chaque
  # ligne est alors encadrée par deux fins de ligne, et la règle s'écrit sans ancre.
  string(ASCII 27 escape)
  string(REGEX REPLACE "${escape}\\[[0-9;]*[A-Za-z]" "" text "${output}")
  string(REPLACE "\r" "" text "${text}")
  set(text "\n${text}\n")

  # Début de ligne : chemin terminé par / ou \, ou espaces de tête seules.
  set(before "\n([^\n]*(/|\\\\)|[ \t]*)")
  string(REPLACE "." "\\." file_pattern "${SOURCE_FILE}")
  # Position : Clang « :<ligne>:<colonne>: » ; MSVC « (<ligne>) » ou « (<ligne>,<colonne>) »,
  # puis « : » après d'éventuelles espaces.
  set(position "(:[0-9]+:[0-9]+:|\\([0-9]+(,[0-9]+)?\\)[ \t]*:)")
  # Puis, plus loin sur la même ligne, le mot entier « error », et le reste de la ligne.
  set(error_line "[^\n]*[^A-Za-z0-9_\n]error([^A-Za-z0-9_\n][^\n]*)?\n")
  string(REGEX MATCH "${before}${file_pattern}${position}${error_line}" diagnostic "${text}")

  if(diagnostic STREQUAL "")
    message(FATAL_ERROR
      "core:non_compilation:${case} : échec de construction sans erreur de compilation dans "
      "${SOURCE_FILE} (code ${result}).\n${reminder}")
  endif()

  string(STRIP "${diagnostic}" diagnostic)
  message(STATUS
    "core:non_compilation:${case} : ${SOURCE_FILE} ne compile pas, comme attendu.\n"
    "Diagnostic retenu : ${diagnostic}")
endif()
