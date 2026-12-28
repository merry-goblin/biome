// SPDX-License-Identifier: MIT

// Point d'entrée de biome-headless (tranche T0.12) : seulement ce qui touche au système. Tout le
// reste est dans alife::headless::executer_commande, que les tests appellent directement.

#include <cstdlib>
#include <exception>
#include <initializer_list>
#include <iostream>
#include <vector>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
#if defined(_MSC_VER)
#include <crtdbg.h>
#endif

#include "alife/headless/command_line.hpp"

namespace {

/// Un plantage doit donner un code de sortie et un texte, jamais une fenêtre qui attend un clic :
/// personne ne regarde l'écran d'une campagne de nuit. Fiche « conception/08 Références/Programme
/// en ligne de commande sous Linux et Windows.md », section 3.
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
    return alife::headless::run_command_line(arguments, std::cout, std::cerr);
  } catch (const std::exception& error) {
    std::cerr << "biome-headless : " << error.what() << '\n';
  } catch (...) {
    std::cerr << "biome-headless : erreur inconnue\n";
  }
  return alife::headless::code_error;
}
