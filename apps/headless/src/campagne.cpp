// SPDX-License-Identifier: MIT
#include "campagne.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "alife/metrics/export.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "messages.hpp"

namespace alife::headless {

std::vector<scenario::ResultatGraine> simuler_les_graines(const scenario::Scenario& scenario,
                                                          const std::filesystem::path& dossier,
                                                          std::size_t graines_a_la_fois,
                                                          std::size_t threads_par_graine) {
  const std::size_t nombre = scenario.graines.size();
  // Une case par graine : deux threads n'écrivent jamais dans la même.
  std::vector<scenario::ResultatGraine> resultats(nombre);
  std::vector<std::exception_ptr> erreurs(nombre);
  std::atomic<std::size_t> suivante{0};
  std::atomic<bool> arret{false};

  // Chaque ouvrier prend la prochaine graine, dans l'ordre. Prise, elle est toujours simulée : la
  // première en erreur est donc la même, quel que soit le nombre d'ouvriers.
  const auto travailler = [&] {
    while (!arret) {
      const std::size_t rang = suivante.fetch_add(1);
      if (rang >= nombre) {
        return;
      }
      try {
        // Libéré à chaque tour : la mémoire ne croît pas avec le nombre de graines.
        metrics::Registre registre;
        resultats[rang] =
            executer_graine(scenario, scenario.graines[rang], threads_par_graine, registre);
        metrics::exporter(registre, dossier / std::to_string(scenario.graines[rang]));
      } catch (...) {
        // Une exception qui sortirait d'un thread arrêterait le programme.
        erreurs[rang] = std::current_exception();
        arret = true;
      }
    }
  };

  std::string thread_refuse;
  {
    // Le thread appelant travaille aussi. Tous les autres sont attendus à la fin de ce bloc.
    std::vector<std::jthread> ouvriers;
    try {
      for (std::size_t rang = 1; rang < std::min(graines_a_la_fois, nombre); ++rang) {
        ouvriers.emplace_back(travailler);
      }
    } catch (const std::exception& refus) {
      arret = true;
      thread_refuse = "impossible de créer un thread de plus (" + expliquer(refus) +
                      ") ; en demander moins avec --threads";
    }
    travailler();
  }

  for (std::size_t rang = 0; rang < nombre; ++rang) {
    if (erreurs[rang]) {
      try {
        std::rethrow_exception(erreurs[rang]);
      } catch (const std::exception& erreur) {
        throw std::runtime_error("graine " + std::to_string(scenario.graines[rang]) + " : " +
                                 expliquer(erreur));
      }
    }
  }
  if (!thread_refuse.empty()) {
    throw std::runtime_error(thread_refuse);
  }
  return resultats;
}

}  // namespace alife::headless
