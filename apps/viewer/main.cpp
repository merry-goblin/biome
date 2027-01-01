// SPDX-License-Identifier: MIT

// Point d'entrée de biome-viewer (tranche T1.2). Seul fichier qui inclut <SDL3/SDL_main.h>, qui
// donne des arguments en UTF-8 sous Windows aussi.

#include <SDL3/SDL_main.h>
#include <cstdio>
#include <exception>
#include <vector>

#include "alife/viewer/options.hpp"
#include "application.hpp"

int main(int argc, char** argv) {
  try {
    const std::vector<const char*> arguments{argv + (argc > 0 ? 1 : 0), argv + argc};
    return alife::viewer::run_application(arguments);
  } catch (const std::exception& error) {
    std::fputs("biome-viewer : ", stderr);
    std::fputs(error.what(), stderr);
    std::fputs("\n", stderr);
  } catch (...) {
    std::fputs("biome-viewer : erreur inconnue\n", stderr);
  }
  return alife::viewer::code_error;
}
