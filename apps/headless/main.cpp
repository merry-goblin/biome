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
void interdire_les_fenetres_d_erreur() {
#if defined(_MSC_VER)
  _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#if defined(_DEBUG)
  for (const int genre : {_CRT_ASSERT, _CRT_ERROR}) {
    _CrtSetReportMode(genre, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(genre, _CRTDBG_FILE_STDERR);
  }
#endif
#endif
}

#if defined(_WIN32)
/// Le programme écrit en UTF-8 : la console l'affiche ainsi tant que cet objet existe, puis
/// retrouve son réglage.
class ConsoleEnUtf8 {
 public:
  ConsoleEnUtf8() : page_d_avant_{GetConsoleOutputCP()} { SetConsoleOutputCP(CP_UTF8); }
  ~ConsoleEnUtf8() { SetConsoleOutputCP(page_d_avant_); }

  ConsoleEnUtf8(const ConsoleEnUtf8&) = delete;
  ConsoleEnUtf8& operator=(const ConsoleEnUtf8&) = delete;
  ConsoleEnUtf8(ConsoleEnUtf8&&) = delete;
  ConsoleEnUtf8& operator=(ConsoleEnUtf8&&) = delete;

 private:
  UINT page_d_avant_;
};
#endif

}  // namespace

int main(int argc, char** argv) {
  interdire_les_fenetres_d_erreur();
#if defined(_WIN32)
  const ConsoleEnUtf8 console;
#endif
  try {
    const std::vector<const char*> arguments{argv + (argc > 0 ? 1 : 0), argv + argc};
    return alife::headless::executer_commande(arguments, std::cout, std::cerr);
  } catch (const std::exception& erreur) {
    std::cerr << "biome-headless : " << erreur.what() << '\n';
  } catch (...) {
    std::cerr << "biome-headless : erreur inconnue\n";
  }
  return alife::headless::code_erreur;
}
