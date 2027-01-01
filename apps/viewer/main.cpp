// SPDX-License-Identifier: MIT

// Point d'entrée de biome-viewer (tranche T1.2) : seulement ce qui touche au système. Seul fichier
// qui inclut <SDL3/SDL_main.h>, qui donne des arguments en UTF-8 sous Windows aussi.

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
#if defined(_MSC_VER)
#include <crtdbg.h>
#include <cstdlib>
#include <initializer_list>
#endif

#include <SDL3/SDL_main.h>
#include <exception>
#include <iostream>
#include <vector>

#include "alife/viewer/options.hpp"
#include "application.hpp"

namespace {

/// Un plantage doit donner un code de sortie et un texte, jamais une fenêtre qui attend un clic :
/// en CI, personne ne la fermerait. Comme dans apps/headless/main.cpp ; fiche « conception/08
/// Références/Programme en ligne de commande sous Linux et Windows.md », section 3.
void disable_error_dialogs() {
#if defined(_MSC_VER)
  _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#if defined(_DEBUG)
  for (const int kind : {_CRT_ASSERT, _CRT_ERROR}) {
    _CrtSetReportMode(kind, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(kind, _CRTDBG_FILE_STDERR);
  }
#endif
#endif
}

#if defined(_WIN32)
/// Le programme écrit en UTF-8 : la console l'affiche ainsi tant que cet objet existe, puis
/// retrouve son réglage.
class Utf8Console {
 public:
  Utf8Console() : previous_code_page_{GetConsoleOutputCP()} { SetConsoleOutputCP(CP_UTF8); }
  ~Utf8Console() { SetConsoleOutputCP(previous_code_page_); }

  Utf8Console(const Utf8Console&) = delete;
  Utf8Console& operator=(const Utf8Console&) = delete;
  Utf8Console(Utf8Console&&) = delete;
  Utf8Console& operator=(Utf8Console&&) = delete;

 private:
  UINT previous_code_page_;
};
#endif

}  // namespace

int main(int argc, char** argv) {
  disable_error_dialogs();
#if defined(_WIN32)
  const Utf8Console console;
#endif
  try {
    const std::vector<const char*> arguments{argv + (argc > 0 ? 1 : 0), argv + argc};
    return alife::viewer::run_application(arguments);
  } catch (const std::exception& error) {
    std::cerr << "biome-viewer : " << error.what() << '\n';
  } catch (...) {
    std::cerr << "biome-viewer : erreur inconnue\n";
  }
  return alife::viewer::code_error;
}
