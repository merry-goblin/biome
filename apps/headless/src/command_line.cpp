// SPDX-License-Identifier: MIT
#include "alife/headless/command_line.hpp"

#include <chrono>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <ostream>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "alife/headless/outputs.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/parsing.hpp"
#include "alife/scenario/scenario.hpp"
#include "arguments.hpp"
#include "campaign.hpp"
#include "result_directory.hpp"
#include "formatting.hpp"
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
              std::to_string(resultats.size()) + ", part exigée " + part_exigee(critere) + "\n";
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

  scenario::Bilan bilan;
  std::string resume;
  try {
    const std::vector<scenario::ResultatGraine> resultats = simuler_les_graines(
        scenario, dossier.provisoire(), demande.graines_a_la_fois, demande.threads_par_graine);
    dossier.ecrire_fichier("rapport.md", texte_rapport(scenario, resultats, maintenant()));
    dossier.ecrire_fichier("verdict.toml", texte_verdict(scenario, resultats));  // en dernier
    bilan = dresser_bilan(scenario, resultats);
    resume = resumer(scenario, resultats, bilan, dossier.definitif());
  } catch (const DossierModifie&) {
    dossier.laisser_en_place();
    throw;
  } catch (const std::exception& erreur) {
    throw std::runtime_error(expliquer(erreur) + dossier.abandonner());
  }

  const std::string ancien = citer(dossier.ancien());
  dossier.publier();
  // Le résultat est en place : le code est celui du verdict, quoi qu'il arrive ensuite.
  sortie << resume << std::flush;
  try {
    const std::string avertissement = dossier.effacer_l_ancien();
    if (!avertissement.empty()) {
      erreurs << "biome-headless : avertissement : " << avertissement << '\n';
    }
  } catch (const std::exception&) {
    erreurs << "biome-headless : avertissement : le nouveau résultat est en place, mais l'ancien, "
            << ancien << ", n'est peut-être pas effacé en entier\n";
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
