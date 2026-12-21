# SPDX-License-Identifier: MIT
#
# Options de compilation communes à tout le projet (tranche T0.3, interface B).
#
# `include(AlifeOptions)` suffit : les options sont posées au niveau du dossier
# (add_compile_options, add_link_options), si bien que toute cible C++ définie
# ensuite dans ce dossier ou ses sous-dossiers les reçoit, sans lien explicite :
# brique compilée, exécutable de tests ou de benchmarks d'une brique,
# application, ou simple add_executable / add_library. Une brique réduite à des
# en-têtes est ainsi compilée avec ces options dans chacun de ses consommateurs.
#
# Le calcul flottant doit être déterministe sur une même machine, et Debug doit
# donner les mêmes résultats que Release (ADR-0025, CLAUDE.md règle 3) :
#   - jamais de mode « fast math » ;
#   - pas de contraction de a*b+c en une instruction FMA.
# Options interdites, à ne jamais ajouter : -ffast-math, -Ofast,
# -funsafe-math-optimizations, -ffp-contract=fast, -ffp-contract=on, /fp:fast,
# /fp:contract.
#
# Variables (définies ici si le projet appelant ne l'a pas fait) :
#   BIOME_WERROR   (défaut ON)  avertissements traités comme des erreurs ;
#   BIOME_SANITIZE (défaut vide) sanitizers de Clang/GCC, par exemple
#                  "address,undefined" ou "thread".
#
# Les en-têtes des bibliothèques tierces (cibles importées : Catch2, RapidCheck,
# toml++) sont des en-têtes système, externes sous MSVC : les avertissements ne
# s'y appliquent pas.
#
# Bibliothèque C de Windows (tranche T0.15, interface B2 ; ADR-0043) : fixée
# explicitement, bibliothèque de débogage en Debug et ordinaire en Release,
# liées dynamiquement (CMAKE_MSVC_RUNTIME_LIBRARY vaut
# MultiThreaded$<$<CONFIG:Debug>:Debug>DLL, la valeur par défaut de CMake,
# désormais écrite). Variable ordinaire : elle l'emporte sur une valeur donnée
# à la configuration (-DCMAKE_MSVC_RUNTIME_LIBRARY=...). Elle initialise la
# propriété MSVC_RUNTIME_LIBRARY de tout exécutable et de toute bibliothèque
# créés après l'inclusion de ce module (pas de ceux créés avant, ni des essais
# de compilation de project()) ; posée sur toutes les plateformes, elle est
# sans effet hors de MSVC. Sous Windows, les fonctions mathématiques de la
# bibliothèque C (sin, cos, exp...) peuvent donner des résultats différents
# entre Debug et Release : écart admis pour elles seules (ADR-0043), la règle
# « Debug = Release » tient pour le reste du calcul.

include_guard(GLOBAL)

# Avant toute création de cible, y compris alife_options ci-dessous.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

option(BIOME_WERROR "Traiter les avertissements comme des erreurs" ON)
set(BIOME_SANITIZE "" CACHE STRING
  "Sanitizers à activer (Clang/GCC) : vide, \"address,undefined\" ou \"thread\"")

# Cible conservée pour compatibilité : les options ne passent plus par elle.
if(NOT TARGET alife_options)
  add_library(alife_options INTERFACE)
  add_library(alife::options ALIAS alife_options)
endif()

if(MSVC)
  add_compile_options(
    /W4
    /permissive-
    /utf-8
    /Zc:__cplusplus
    # /fp:precise ne génère pas de contraction FMA depuis Visual Studio 2022.
    /fp:precise
    # Avertissements de conversion désactivés par défaut sous /W4 :
    # C4242 (conversion avec perte), C4254 (champ de bits), C4826 (extension de signe).
    # /W4 couvre déjà C4244, C4267, C4305 (conversions) et C4456 à C4459 (masquage).
    /w14242
    /w14254
    /w14826
    # En-têtes inclus par <...> (bibliothèques tierces et standard) : externes,
    # sans avertissement. Les en-têtes du projet s'incluent par "...".
    /external:anglebrackets
    /external:W0)
  if(BIOME_WERROR)
    add_compile_options(/WX)
  endif()
else()
  add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wfloat-conversion
    -Wdouble-promotion
    -Wshadow
    -ffp-contract=off
    -fno-fast-math)
  if(BIOME_WERROR)
    add_compile_options(-Werror)
  endif()
endif()

if(BIOME_SANITIZE)
  if(MSVC)
    message(FATAL_ERROR "BIOME_SANITIZE n'est pris en charge qu'avec Clang ou GCC.")
  endif()
  set(_alife_san_flags
    -fsanitize=${BIOME_SANITIZE}
    -fno-omit-frame-pointer
    -fno-sanitize-recover=all)
  add_compile_options(${_alife_san_flags})
  add_link_options(${_alife_san_flags})
  message(STATUS "Sanitizers actifs : ${BIOME_SANITIZE}")
endif()
