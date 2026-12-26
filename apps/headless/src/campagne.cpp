// SPDX-License-Identifier: MIT
#include "campagne.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <set>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include "alife/metrics/evenements.hpp"
#include "alife/metrics/export.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "fichiers.hpp"
#include "messages.hpp"

namespace alife::headless {

namespace {

namespace fs = std::filesystem;

/// Un fichier de mesures, tel qu'il vient d'être écrit.
struct FichierEcrit {
  fs::path chemin;
  std::uintmax_t octets{};
};

[[noreturn]] void signaler_un_changement(const std::string& changement, const fs::path& dossier) {
  throw DossierModifie(
      "le dossier provisoire a été supprimé ou modifié pendant le calcul : " + changement +
      "\nRien n'est publié, et rien n'est effacé : " + citer(dossier) +
      " est peut-être maintenant à une autre exécution ; si aucune n'est en cours, " +
      (regarder(dossier).presence == Presence::Rien
           ? std::string{}
           : std::string{conseil_sans_regarder} + ", puis ") +
      "recommencer");
}

/// Écrit les mesures d'une graine dans `dossier`/<graine>, et retient ce qui est écrit.
std::vector<FichierEcrit> exporter_la_graine(const metrics::Registre& registre,
                                             const fs::path& dossier, std::uint64_t graine) {
  // Créer soi-même ce dossier : metrics recréerait le dossier provisoire s'il a disparu, et ne dit
  // pas si une autre exécution vient de commencer la même graine.
  const fs::path le_sien = dossier / std::to_string(graine);
  std::error_code refus;
  if (!fs::create_directory(le_sien, refus)) {
    if (regarder(dossier).presence == Presence::Rien) {
      signaler_un_changement("il n'y est plus", dossier);
    }
    if (!refus) {
      signaler_un_changement(citer(le_sien) + " existait déjà", dossier);
    }
    throw fs::filesystem_error{"création", le_sien, refus};
  }
  metrics::exporter(registre, le_sien);
  std::vector<FichierEcrit> ecrits;
  const auto noter = [&](const std::string& nom) {
    std::error_code erreur;
    const fs::path chemin = le_sien / nom;
    ecrits.push_back({chemin, taille(chemin, erreur)});
    if (erreur) {
      throw fs::filesystem_error{"taille", chemin, erreur};
    }
  };
  for (const metrics::Serie& serie : registre.series()) {
    noter("serie_" + serie.definition().nom + ".csv");
  }
  for (const metrics::Evenements& evenements : registre.evenements()) {
    noter("evenements_" + evenements.definition().nom + ".csv");
  }
  noter("schema.csv");
  return ecrits;
}

/// Ce qui n'est plus comme cette exécution l'a laissé ; vide si tout y est, et rien de trop.
std::string chercher_un_changement(const std::vector<std::vector<FichierEcrit>>& ecrits,
                                   const scenario::Scenario& scenario, const fs::path& dossier) {
  for (const std::vector<FichierEcrit>& graine : ecrits) {
    for (const FichierEcrit& fichier : graine) {
      std::error_code erreur;
      if (taille(fichier.chemin, erreur) != fichier.octets || erreur) {
        return citer(fichier.chemin) + (!erreur ? " a changé de taille"
                                        : erreur == std::errc::no_such_file_or_directory
                                            ? " n'y est plus"
                                            : " : " + raison(erreur));
      }
    }
  }
  std::set<fs::path> attendues;
  for (const std::uint64_t graine : scenario.graines) {
    attendues.insert(std::to_string(graine));
  }
  const Inventaire inventaire = inventorier(dossier);
  for (const fs::path& chemin : inventaire.graines) {
    if (!attendues.contains(chemin.filename())) {
      return citer(chemin) + " n'est pas de cette exécution";
    }
  }
  for (const fs::path& chemin : inventaire.fichiers) {
    if (chemin.parent_path() == dossier) {
      return citer(chemin) + " n'est pas de cette exécution";
    }
  }
  return {};
}

}  // namespace

std::vector<scenario::ResultatGraine> simuler_les_graines(const scenario::Scenario& scenario,
                                                          const std::filesystem::path& dossier,
                                                          std::size_t graines_a_la_fois,
                                                          std::size_t threads_par_graine) {
  const std::size_t nombre = scenario.graines.size();
  // Une case par graine : deux threads n'écrivent jamais dans la même.
  std::vector<scenario::ResultatGraine> resultats(nombre);
  std::vector<std::vector<FichierEcrit>> ecrits(nombre);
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
        ecrits[rang] = exporter_la_graine(registre, dossier, scenario.graines[rang]);
      } catch (...) {
        // Une exception qui sortirait d'un thread arrêterait le programme.
        erreurs[rang] = std::current_exception();
        arret = true;
      }
    }
  };

  std::string echec;
  {
    // Le thread appelant travaille aussi. Tous les autres sont attendus à la fin de ce bloc.
    std::vector<std::jthread> ouvriers;
    try {
      for (std::size_t rang = 1; rang < std::min(graines_a_la_fois, nombre); ++rang) {
        ouvriers.emplace_back(travailler);
      }
    } catch (const std::exception& refus) {
      arret = true;
      echec = "impossible de créer un thread de plus (" + expliquer(refus) +
              ") ; en demander moins avec --threads";
    }
    travailler();
  }

  const auto fautive =
      std::ranges::find_if(erreurs, [](const auto& une) { return une != nullptr; });
  if (fautive != erreurs.end()) {
    const auto rang = static_cast<std::size_t>(fautive - erreurs.begin());
    try {
      std::rethrow_exception(*fautive);
    } catch (const DossierModifie&) {
      throw;
    } catch (const std::exception& erreur) {
      echec = expliquer(erreur);
    }
    echec = "graine " + std::to_string(scenario.graines[rang]) + " : " + echec;
  }
  const std::string changement = chercher_un_changement(ecrits, scenario, dossier);
  if (!changement.empty()) {
    signaler_un_changement(changement + (echec.empty() ? "" : "\n" + echec), dossier);
  }
  if (!echec.empty()) {
    throw std::runtime_error(echec);
  }
  return resultats;
}

}  // namespace alife::headless
