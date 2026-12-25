// SPDX-License-Identifier: MIT
#include "alife/headless/commande.hpp"

#include <chrono>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <ostream>
#include <span>
#include <string>
#include <vector>

#include "alife/headless/sorties.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/lecture.hpp"
#include "alife/scenario/scenario.hpp"
#include "arguments.hpp"
#include "campagne.hpp"
#include "dossier.hpp"
#include "en_clair.hpp"
#include "messages.hpp"

// Contrat : alife/headless/commande.hpp, et fiche T0.12, section 1. Chaque étape est dans son
// fichier ; ici, leur enchaînement.

namespace alife::headless {

namespace {

/// « 2026-12-25 14:03:12 UTC ». Le seul endroit où le programme lit la date réelle.
std::string maintenant() {
  const auto secondes = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
  const auto minuit = std::chrono::floor<std::chrono::days>(secondes);
  const std::chrono::year_month_day jour{minuit};
  const std::chrono::hh_mm_ss heure{secondes - minuit};
  const auto deux_chiffres = [](auto nombre) {
    return (nombre < 10 ? "0" : "") + std::to_string(nombre);
  };
  return std::to_string(static_cast<int>(jour.year())) + "-" +
         deux_chiffres(static_cast<unsigned>(jour.month())) + "-" +
         deux_chiffres(static_cast<unsigned>(jour.day())) + " " +
         deux_chiffres(heure.hours().count()) + ":" + deux_chiffres(heure.minutes().count()) + ":" +
         deux_chiffres(heure.seconds().count()) + " UTC";
}

/// Ce qui s'affiche : une ligne par critère, le dossier, le verdict.
std::string resumer(const scenario::Scenario& scenario,
                    const std::vector<scenario::ResultatGraine>& resultats,
                    const scenario::Bilan& bilan, const std::filesystem::path& dossier) {
  std::string lignes;
  for (std::size_t rang = 0; rang < scenario.criteres.size(); ++rang) {
    const scenario::Critere& critere = scenario.criteres[rang];
    const scenario::BilanCritere& constat = bilan.criteres[rang];
    lignes += std::string{constat.reussi ? "rempli      " : "NON REMPLI  "} + critere.metrique +
              ", " + exigence(critere) + ", " + moment(critere) +
              " ; graines : " + std::to_string(constat.graines_reussies) + " sur " +
              std::to_string(resultats.size()) + ", part exigée " +
              ecrire(critere.proportion_graines_min) + "\n";
  }
  std::size_t nb_refus = 0;
  for (const scenario::ResultatGraine& resultat : resultats) {
    nb_refus += resultat.refus.size();
  }
  lignes += "Résultats : " + en_utf8(dossier);
  if (nb_refus > 0) {
    lignes +=
        " (événements refusés par le monde : " + std::to_string(nb_refus) + ", voir rapport.md)";
  }
  return lignes + "\nVERDICT " + (bilan.reussi ? "reussi" : "echoue") + "\n";
}

int executer(std::span<const char* const> arguments, std::ostream& sortie, std::ostream& erreurs) {
  const Demande demande = lire_arguments(arguments);
  if (demande.aide) {
    sortie << texte_d_aide();
    return code_reussi;
  }
  const scenario::Scenario scenario = scenario::lire_scenario(demande.scenario);
  DossierDeResultats dossier{demande.sortie, scenario.nom, demande.remplacer};

  const std::vector<scenario::ResultatGraine> resultats = simuler_les_graines(
      scenario, dossier.provisoire(), demande.graines_a_la_fois, demande.threads_par_graine);
  dossier.ecrire_fichier("rapport.md", texte_rapport(scenario, resultats, maintenant()));
  dossier.ecrire_fichier("verdict.toml", texte_verdict(scenario, resultats));  // en dernier

  const scenario::Bilan bilan = dresser_bilan(scenario, resultats);
  const std::string resume = resumer(scenario, resultats, bilan, dossier.definitif());
  const std::string avertissement = dossier.publier();
  sortie << resume << std::flush;  // avant l'avertissement, dans un terminal où les deux se suivent
  if (!avertissement.empty()) {
    erreurs << "biome-headless : avertissement : " << avertissement << '\n';
  }
  return bilan.reussi ? code_reussi : code_echoue;
}

}  // namespace

int executer_commande(std::span<const char* const> arguments, std::ostream& sortie,
                      std::ostream& erreurs) {
  try {
    return executer(arguments, sortie, erreurs);
  } catch (const scenario::ScenarioRefuse& refus) {
    erreurs << refus.what() << '\n';
    return code_demande;
  } catch (const DemandeRefusee& refus) {
    erreurs << "biome-headless : " << refus.what() << '\n';
    return code_demande;
  } catch (const std::exception& erreur) {
    try {
      erreurs << "biome-headless : " << expliquer(erreur) << '\n';
    } catch (const std::exception&) {
      erreurs << "biome-headless : mémoire épuisée\n";  // jusque dans l'écriture du message
    }
    return code_erreur;
  }
}

}  // namespace alife::headless
