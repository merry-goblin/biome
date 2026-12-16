# SPDX-License-Identifier: MIT
#
# Verdict d'un test de non-compilation de la brique core (tranche T0.4, interface N, point N5).
#
#   cmake -DDOSSIER=<dossier de construction> -DCIBLE=<cible> -DCONFIGURATION=<configuration>
#         -DFICHIER=<cas>.cpp -DATTENDU=echec|succes -P verifier_non_compilation.cmake
#
# Construit la cible seule (cmake --build <dossier> --target <cible> --parallel 1, avec
# --config <configuration> si elle n'est pas vide), sorties standard et d'erreur fusionnées dans
# une même variable, délai de 240 s (le test ctest en a 300 : un dépassement finit sur un message
# clair, avec la sortie partielle).
#
# Résultat attendu « echec » (un cas) :
#   - résultat qui n'est pas un entier (délai dépassé, programme introuvable) : échec du test ;
#   - code 0 : échec du test (« le cas <cas> compile alors qu'il ne devrait pas ») ;
#   - code non nul sans diagnostic d'erreur situé dans <cas>.cpp : échec du test (« échec de
#     construction sans erreur de compilation dans <cas>.cpp ») ;
#   - code non nul et au moins un diagnostic d'erreur situé dans <cas>.cpp : succès.
# Résultat attendu « succes » (un contrôle, N10) : code 0, succès ; tout autre résultat, échec.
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
foreach(variable IN ITEMS DOSSIER CIBLE FICHIER ATTENDU)
  if(NOT DEFINED ${variable} OR "${${variable}}" STREQUAL "")
    message(FATAL_ERROR "verifier_non_compilation : -D${variable}=... manquant.")
  endif()
endforeach()
if(NOT ATTENDU MATCHES "^(echec|succes)$")
  message(FATAL_ERROR
    "verifier_non_compilation : ATTENDU vaut « ${ATTENDU} » ; valeurs permises : echec, succes.")
endif()
# Nom de fichier en minuscules ASCII et « _ » (N1) : il entre tel quel dans l'expression
# régulière ci-dessous, après échappement du point.
if(NOT FICHIER MATCHES "^[a-z_]+\\.cpp$")
  message(FATAL_ERROR
    "verifier_non_compilation : FICHIER vaut « ${FICHIER} » ; attendu <cas>.cpp, <cas> en "
    "minuscules ASCII et « _ ».")
endif()
string(REGEX REPLACE "\\.cpp$" "" cas "${FICHIER}")

# --- Construction de la cible seule -------------------------------------------------------------
set(commande "${CMAKE_COMMAND}" --build "${DOSSIER}" --target "${CIBLE}" --parallel 1)
if(DEFINED CONFIGURATION AND NOT "${CONFIGURATION}" STREQUAL "")
  list(APPEND commande --config "${CONFIGURATION}")
endif()
list(JOIN commande " " commande_affichee)

execute_process(
  COMMAND ${commande}
  RESULT_VARIABLE resultat
  OUTPUT_VARIABLE sortie
  ERROR_VARIABLE sortie
  TIMEOUT 240)

set(rappel "Commande : ${commande_affichee}\nSortie de la construction :\n${sortie}")

# --- Verdict ------------------------------------------------------------------------------------
if(NOT resultat MATCHES "^-?[0-9]+$")
  message(FATAL_ERROR
    "core:non_compilation:${cas} : la construction de ${CIBLE} n'a pas abouti à un code de "
    "retour (${resultat}) : délai dépassé ou programme introuvable.\n${rappel}")
endif()

if(ATTENDU STREQUAL "succes")
  if(NOT resultat EQUAL 0)
    message(FATAL_ERROR
      "core:non_compilation:${cas} : la construction de ${CIBLE} échoue (code ${resultat}) "
      "alors que ce contrôle doit compiler ; les avertissements comptent-ils encore comme des "
      "erreurs dans les cibles alife_core_nc_* ?\n${rappel}")
  endif()
  message(STATUS
    "core:non_compilation:${cas} : la construction de ${CIBLE} aboutit, comme attendu "
    "(contrôle).")
else()
  if(resultat EQUAL 0)
    message(FATAL_ERROR
      "core:non_compilation:${cas} : le cas ${cas} compile alors qu'il ne devrait pas.\n"
      "${rappel}")
  endif()

  # Séquences de couleur retirées, puis une fin de ligne ajoutée au début et à la fin : chaque
  # ligne est alors encadrée par deux fins de ligne, et la règle s'écrit sans ancre.
  string(ASCII 27 echappement)
  string(REGEX REPLACE "${echappement}\\[[0-9;]*[A-Za-z]" "" texte "${sortie}")
  string(REPLACE "\r" "" texte "${texte}")
  set(texte "\n${texte}\n")

  # Début de ligne : chemin terminé par / ou \, ou espaces de tête seules.
  set(avant "\n([^\n]*(/|\\\\)|[ \t]*)")
  string(REPLACE "." "\\." fichier_motif "${FICHIER}")
  # Position : Clang « :<ligne>:<colonne>: » ; MSVC « (<ligne>) » ou « (<ligne>,<colonne>) »,
  # puis « : » après d'éventuelles espaces.
  set(position "(:[0-9]+:[0-9]+:|\\([0-9]+(,[0-9]+)?\\)[ \t]*:)")
  # Puis, plus loin sur la même ligne, le mot entier « error », et le reste de la ligne.
  set(erreur "[^\n]*[^A-Za-z0-9_\n]error([^A-Za-z0-9_\n][^\n]*)?\n")
  string(REGEX MATCH "${avant}${fichier_motif}${position}${erreur}" diagnostic "${texte}")

  if(diagnostic STREQUAL "")
    message(FATAL_ERROR
      "core:non_compilation:${cas} : échec de construction sans erreur de compilation dans "
      "${FICHIER} (code ${resultat}).\n${rappel}")
  endif()

  string(STRIP "${diagnostic}" diagnostic)
  message(STATUS
    "core:non_compilation:${cas} : ${FICHIER} ne compile pas, comme attendu.\n"
    "Diagnostic retenu : ${diagnostic}")
endif()
