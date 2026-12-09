# SPDX-License-Identifier: MIT
#
# Options de compilation communes à toutes les briques, portées par la cible
# d'interface `alife_options`.
#
# Le calcul flottant doit être déterministe entre MSVC et Clang
# (voir conception/06 Décisions/ADR-0007 et la tranche T0.5) :
#   - jamais de mode « fast math » ;
#   - pas de contraction de a*b+c en une instruction FMA, que le compilateur
#     appliquerait différemment selon la plateforme.

add_library(alife_options INTERFACE)
add_library(alife::options ALIAS alife_options)

if(MSVC)
  target_compile_options(alife_options INTERFACE
    /W4
    /permissive-
    /utf-8
    /Zc:__cplusplus
    # /fp:precise ne génère pas de contraction FMA depuis Visual Studio 2022 ;
    # ne jamais ajouter /fp:fast ni /fp:contract.
    /fp:precise)
  if(BIOME_WERROR)
    target_compile_options(alife_options INTERFACE /WX)
  endif()
else()
  target_compile_options(alife_options INTERFACE
    -Wall
    -Wextra
    -Wpedantic
    -ffp-contract=off
    -fno-fast-math)
  if(BIOME_WERROR)
    target_compile_options(alife_options INTERFACE -Werror)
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
  target_compile_options(alife_options INTERFACE ${_alife_san_flags})
  target_link_options(alife_options INTERFACE ${_alife_san_flags})
  message(STATUS "Sanitizers actifs : ${BIOME_SANITIZE}")
endif()
