// SPDX-License-Identifier: MIT
#pragma once

// Bornes de la zone mesurée d'un benchmark (tranche T0.8, interface B). Le script
// tools/mesurer_instructions.py lance chaque cas sous Cachegrind, avec --instr-at-start=no : seules
// comptent les instructions exécutées entre CACHEGRIND_START_INSTRUMENTATION et
// CACHEGRIND_STOP_INSTRUMENTATION.
//
// Sans l'en-tête de Valgrind (Windows), ou avec une version antérieure à 3.22, les deux macros ne
// font rien : le benchmark se compile et vérifie toujours son résultat.
//
// Le même fichier est recopié dans le dossier bench/ de chaque brique : une brique n'inclut pas le
// bench/ d'une autre.

#if defined(__has_include)
#if __has_include(<valgrind/cachegrind.h>)
#include <valgrind/cachegrind.h>
#endif
#endif

#if !defined(CACHEGRIND_START_INSTRUMENTATION)
#define CACHEGRIND_START_INSTRUMENTATION static_cast<void>(0)
#endif
#if !defined(CACHEGRIND_STOP_INSTRUMENTATION)
#define CACHEGRIND_STOP_INSTRUMENTATION static_cast<void>(0)
#endif
