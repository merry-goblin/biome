// SPDX-License-Identifier: MIT
// La commande run (tranche T0.12), appelée sans lancer de processus : arguments (C11, table A),
// fichiers produits et verdict (C12), mêmes octets quel que soit le nombre de threads (C13).

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/headless/command_line.hpp"
#include "alife/headless/outputs.hpp"
#include "alife/metrics/export.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/parsing.hpp"
#include "alife/scenario/scenario.hpp"
#include "headless_helpers.hpp"

namespace {

using namespace alife::headless::tests;
using alife::headless::code_demande;
using alife::headless::code_echoue;
using alife::headless::code_reussi;

bool contient(const std::string& contenu, const std::string& morceau) {
  return contenu.find(morceau) != std::string::npos;
}

}  // namespace

// --- C11 : arguments ----------------------------------------------------------------------------

TEST_CASE("C11 T12 - table A demandes refusees", "[headless][commande][C11]") {
  const DossierTemporaire temporaire;
  const std::filesystem::path& racine = temporaire.chemin();
  // Sans --sortie, le programme écrit dans le dossier courant : que ce soit celui de ce test.
  const DossierCourant ici{racine};
  ecrire_fichier(racine / "s.toml", scenario_d_essai());
  ecrire_fichier(racine / "faux.toml",
                 scenario_d_essai({.graines = "[1, 1]", .critere = "valeur = 3\nx = 1"}));
  ecrire_fichier(racine / "occupe", "a garder");
  std::filesystem::create_directory(racine / "dossier");
  const Contenu avant = contenu_de(racine);

  const std::vector<std::vector<std::string>> demandes{
      {},
      {"lancer", "s.toml"},
      {"s.toml"},
      {"run"},
      {"run", "s.toml", "s.toml"},
      {"--aide", "run"},
      {"run", "s.toml", "--inconnue"},
      {"run", "s.toml", "--threads=2"},
      {"run", "s.toml", "--sortie"},
      {"run", "s.toml", "--sortie", ""},
      {"run", "s.toml", "--sortie", "x", "--sortie", "x"},
      {"run", "s.toml", "--remplacer", "--remplacer"},
      {"run", "s.toml", "--threads"},
      {"run", "s.toml", "--threads", "0"},
      {"run", "s.toml", "--threads", "257"},
      {"run", "s.toml", "--threads", "-1"},
      {"run", "s.toml", "--threads", "1.5"},
      {"run", "s.toml", "--threads", "2x"},
      {"run", "s.toml", "--threads", ""},
      {"run", "s.toml", "--threads", "1", "--threads", "1"},
      {"run", "s.toml", "--threads-par-graine", "0"},
      {"run", "s.toml", "--threads-par-graine", "257"},
      {"run", "absent.toml"},
      {"run", "dossier"},
      {"run", "faux.toml"},
      {"run", "s.toml", "--threads", "1", "--sortie", "occupe"},
      {"run", "s.toml", "--threads", "1", "--sortie", "occupe/sous"},
  };
  for (const std::vector<std::string>& mots : demandes) {
    std::string commande;
    for (const std::string& mot : mots) {
      commande += "<" + mot + "> ";
    }
    INFO(commande);
    const Issue issue = lancer(mots);
    CHECK(issue.code == code_demande);
    CHECK(issue.sortie == "");
    CHECK(issue.erreurs != "");
    CHECK(difference(contenu_de(racine), avant) == "");
  }

  // Un scénario refusé : toutes ses fautes, une par ligne, avec leur fichier et leur ligne.
  Lignes attendues;
  try {
    static_cast<void>(alife::scenario::lire_scenario("faux.toml"));
  } catch (const alife::scenario::ScenarioRefuse& refus) {
    for (const auto& erreur : refus.erreurs()) {
      attendues.push_back(alife::scenario::texte(erreur));
    }
  }
  REQUIRE(attendues.size() == 2);
  const Lignes affichees = lignes_de(lancer({"run", "faux.toml"}).erreurs);
  for (const std::string& attendue : attendues) {
    INFO(attendue);
    CHECK(attendue.starts_with("faux.toml:"));
    CHECK(std::count(affichees.begin(), affichees.end(), attendue) == 1);
  }
  CHECK(contient(lancer({"run", "absent.toml"}).erreurs, "absent.toml"));
}

TEST_CASE("C11 T12 - aide et ordre des options", "[headless][commande][C11]") {
  const Issue aide = lancer({"--aide"});
  CHECK(aide.code == code_reussi);
  CHECK(aide.erreurs == "");
  for (const char* const mot :
       {"run", "--sortie", "--remplacer", "--threads", "--threads-par-graine"}) {
    CHECK(contient(aide.sortie, mot));
  }

  const DossierTemporaire temporaire;
  const std::string scenario = (temporaire.chemin() / "s.toml").string();
  ecrire_fichier(temporaire.chemin() / "s.toml", scenario_d_essai({.graines = "[1]"}));
  const auto dossier = [&](const char* const nom) { return (temporaire.chemin() / nom).string(); };
  // Avant, après, de part et d'autre ; et les plus grands nombres de threads permis.
  const std::vector<std::vector<std::string>> demandes{
      {"run", "--sortie", dossier("avant"), "--threads", "1", scenario},
      {"run", scenario, "--threads", "256", "--sortie", dossier("apres"), "--remplacer"},
      {"run", "--threads-par-graine", "256", scenario, "--sortie", dossier("autour"), "--threads",
       "1"},
  };
  for (const std::vector<std::string>& mots : demandes) {
    INFO(mots[1]);
    const Issue issue = lancer(mots);
    CHECK(issue.erreurs == "");
    CHECK(issue.code == code_reussi);
  }
  const Contenu reference = resultat_de(temporaire.chemin() / "avant" / "essai");
  CHECK(reference.contains("verdict.toml"));
  CHECK(difference(resultat_de(temporaire.chemin() / "apres" / "essai"), reference) == "");
  CHECK(difference(resultat_de(temporaire.chemin() / "autour" / "essai"), reference) == "");
}

// --- C12 : fichiers produits --------------------------------------------------------------------

namespace {

/// Tout ce que doit contenir le dossier de sortie, refait sans l'application : chaque graine
/// simulée, puis exportée par metrics. Le rapport est donné sans sa date.
Contenu resultat_attendu(const std::filesystem::path& fichier, const std::filesystem::path& ou) {
  const alife::scenario::Scenario scenario = alife::scenario::lire_scenario(fichier);
  std::vector<alife::scenario::ResultatGraine> resultats;
  const std::filesystem::path dossier = ou / scenario.nom;
  for (const std::uint64_t graine : scenario.graines) {
    alife::metrics::Registre registre;
    resultats.push_back(alife::scenario::executer_graine(scenario, graine, 1, registre));
    alife::metrics::exporter(registre, dossier / std::to_string(graine));
  }
  Contenu contenu = contenu_de(ou);
  contenu[scenario.nom + "/verdict.toml"] = alife::headless::texte_verdict(scenario, resultats);
  contenu[scenario.nom + "/rapport.md"] =
      sans_date(alife::headless::texte_rapport(scenario, resultats, ""));
  return contenu;
}

}  // namespace

TEST_CASE("C12 T12 - fichiers produits et verdict affiche", "[headless][commande][C12]") {
  const DossierTemporaire temporaire;
  struct Cas {
    const char* nom;
    Essai essai;
    int code;
    const char* derniere;
  };
  const std::vector<Cas> cas{
      // Des graines dans le désordre, dont une de 63 bits.
      {"reussi", {.graines = "[11, 2, 9223372036854775807]"}, code_reussi, "VERDICT reussi"},
      {"critere", {.critere = "valeur = 29"}, code_echoue, "VERDICT echoue"},
      // Tous les critères sont remplis, mais un événement est refusé.
      {"refus",
       {.evenement = "[[evenements]]\ndate_s = 0.05\ntype = \"retirer_particule\"\n"
                     "particule = 999\n"},
       code_echoue,
       "VERDICT echoue"},
  };
  for (const Cas& un : cas) {
    INFO(un.nom);
    const std::filesystem::path scenario = temporaire.chemin() / (std::string{un.nom} + ".toml");
    const std::filesystem::path sortie = temporaire.chemin() / un.nom / "sortie";  // à créer
    ecrire_fichier(scenario, scenario_d_essai(un.essai));
    const Issue issue =
        lancer({"run", scenario.string(), "--sortie", sortie.string(), "--threads", "2"});
    CHECK(issue.code == un.code);
    CHECK(issue.erreurs == "");
    // Une ligne par critère, le dossier écrit, puis le verdict.
    CHECK(derniere_ligne(issue.sortie) == un.derniere);
    CHECK(contient(issue.sortie, "energie_totale"));
    CHECK(contient(issue.sortie, "particules"));
    CHECK(contient(issue.sortie, "sortie/essai"));

    // Exactement ces fichiers sous le dossier de sortie, et rien d'autre.
    Contenu obtenu = contenu_de(sortie);
    const std::string rapport = obtenu["essai/rapport.md"];
    CHECK(contient(rapport, "\nDate : "));
    obtenu["essai/rapport.md"] = sans_date(rapport);
    CHECK(difference(obtenu, resultat_attendu(scenario, temporaire.chemin() / un.nom / "refait")) ==
          "");
  }
}

// --- C13 : mêmes octets -------------------------------------------------------------------------

TEST_CASE("C13 T12 - memes octets avec 1 2 et 8 graines a la fois", "[headless][commande][C13]") {
  const DossierTemporaire temporaire;
  const std::filesystem::path scenario = temporaire.chemin() / "s.toml";
  // Neuf graines, plus que de threads, et des événements, dont un refusé : tout y est écrit.
  ecrire_fichier(
      scenario,
      scenario_d_essai({.graines = "[11, 3, 1099511627781, 5, 8, 1, 21, 2, 4294967297]",
                        .evenement = "[[evenements]]\ndate_s = 0.2\ntype = \"ajouter_particule\"\n"
                                     "position_m = [2, 3]\nenergie_j = 5\n\n"
                                     "[[evenements]]\ndate_s = 0.25\ntype = \"retirer_particule\"\n"
                                     "particule = 40\n",
                        .duree = "0.5"}));
  const auto resultat = [&](const std::string& threads, const std::string& threads_par_graine) {
    const std::filesystem::path sortie = temporaire.chemin() / (threads + "-" + threads_par_graine);
    CHECK(lancer({"run", scenario.string(), "--sortie", sortie.string(), "--threads", threads,
                  "--threads-par-graine", threads_par_graine})
              .code == code_echoue);
    return resultat_de(sortie / "essai");
  };
  const Contenu reference = resultat("1", "1");
  REQUIRE(reference.size() == 9 * 8 + 2);  // neuf dossiers de sept fichiers, verdict et rapport
  CHECK(difference(resultat("2", "1"), reference) == "");
  CHECK(difference(resultat("8", "1"), reference) == "");
  CHECK(difference(resultat("2", "4"), reference) == "");
}
