// SPDX-License-Identifier: MIT
// Le dossier de résultats (tranche T0.12, C14) : rien n'est écrasé sans le demander, rien
// d'étranger n'est jamais effacé, deux exécutions ne se mélangent pas, un disque plein ne coûte pas
// l'ancien résultat.

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <functional>
#include <iterator>
#include <latch>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/headless/command_line.hpp"
#include "headless_helpers.hpp"

#if defined(__linux__)
#include <csignal>
#include <cstdlib>
#include <sys/resource.h>
#include <unistd.h>
#endif

namespace {

namespace fs = std::filesystem;
using namespace alife::headless::tests;
using alife::headless::code_demande;
using alife::headless::code_erreur;
using alife::headless::code_reussi;

/// Un dossier de sortie, et de quoi y lancer un scénario nommé « essai ».
class Banc {
 public:
  Banc() {
    ecrire_fichier(fichier("premier"), scenario_d_essai());
    // Même nom, une seule graine commune, une autre durée : aucun fichier de même contenu.
    ecrire_fichier(
        fichier("second"),
        scenario_d_essai({.graines = "[2, 9]", .critere = "valeur = 201", .duree = "0.2"}));
  }

  [[nodiscard]] fs::path sortie() const { return temporaire_.chemin() / "sortie"; }
  [[nodiscard]] fs::path resultat() const { return sortie() / "essai"; }

  /// Lance l'un des deux scénarios vers ce dossier.
  [[nodiscard]] Issue lancer_vers(const fs::path& ou, const std::string& scenario,
                                  bool remplacer) const {
    std::vector<std::string> mots{
        "run", fichier(scenario).string(), "--sortie", ou.string(), "--threads", "2"};
    if (remplacer) {
      mots.emplace_back("--remplacer");
    }
    return lancer(mots);
  }
  [[nodiscard]] Issue executer(const std::string& scenario, bool remplacer) const {
    return lancer_vers(sortie(), scenario, remplacer);
  }

  /// Le résultat complet d'un des deux scénarios, sans la date de son rapport.
  [[nodiscard]] Contenu resultat_neuf(const std::string& scenario) const {
    const fs::path ou = temporaire_.chemin() / ("neuf-" + scenario);
    CHECK(lancer_vers(ou, scenario, false).code == code_reussi);
    return resultat_de(ou / "essai");
  }

 private:
  [[nodiscard]] fs::path fichier(const std::string& scenario) const {
    return temporaire_.chemin() / (scenario + ".toml");
  }

  DossierTemporaire temporaire_;
};

}  // namespace

TEST_CASE("C14 T12 - remplacer seulement sur demande", "[headless][dossier][C14]") {
  const Banc banc;
  const Contenu premier = banc.resultat_neuf("premier");
  const Contenu second = banc.resultat_neuf("second");
  REQUIRE(premier.contains("1/schema.csv"));
  REQUIRE(difference(second, premier) != "");

  // Rien à remplacer : permis. À côté, le dossier d'un autre, que personne ne touchera.
  ecrire_fichier(banc.sortie() / "autre" / "notes.txt", "a garder");
  CHECK(banc.executer("premier", true).code == code_reussi);
  CHECK(difference(resultat_de(banc.resultat()), premier) == "");
  // Sans le demander : refusé, rapport et sa date compris.
  const Contenu avant = contenu_de(banc.sortie());
  const Issue refus = banc.executer("second", false);
  CHECK(refus.code == code_demande);
  CHECK(refus.sortie == "");
  CHECK(refus.erreurs.find("essai") != std::string::npos);
  CHECK(difference(contenu_de(banc.sortie()), avant) == "");
  // En le demandant : remplacé en entier. Il ne reste ni les graines 1 et 3, ni dossier provisoire.
  const Issue remplacement = banc.executer("second", true);
  CHECK(remplacement.erreurs == "");
  CHECK(remplacement.code == code_reussi);
  CHECK(difference(resultat_de(banc.resultat()), second) == "");
  CHECK(lire(banc.sortie() / "autre" / "notes.txt") == "a garder");
  CHECK(std::distance(fs::directory_iterator{banc.sortie()}, fs::directory_iterator{}) == 2);
}

TEST_CASE("C14 T12 - rien d etranger n est efface", "[headless][dossier][C14]") {
  const Banc banc;
  REQUIRE(banc.executer("premier", false).code == code_reussi);

  /// Ce qu'on trouve dans l'ancien résultat, ou à côté de lui, et le nom que le refus doit citer.
  struct Obstacle {
    std::string raison;
    std::function<void(const fs::path& resultat)> poser;
    std::string intrus;
  };
  const auto fichier = [](const std::string& nom) {
    return [nom](const fs::path& resultat) { ecrire_fichier(resultat / nom, "a garder"); };
  };
  std::vector<Obstacle> obstacles{
      {"un fichier dans le dossier", fichier("notes.txt"), "notes.txt"},
      {"un fichier chez une graine", fichier("2/notes.txt"), "notes.txt"},
      {"un fichier dans un sous-dossier", fichier("2/images/courbe.csv"), "images"},
      {"presque un fichier de mesures", fichier("2/serie_particules.csv.bak"),
       "serie_particules.csv.bak"},
      {"un csv d un autre nom", fichier("2/mes_series.csv"), "mes_series.csv"},
      {"un verdict chez une graine", fichier("2/verdict.toml"), "verdict.toml"},
      {"un dossier qui n est pas une graine", fichier("abc/schema.csv"), "abc"},
      {"une graine mal ecrite", fichier("05/schema.csv"), "05"},
      {"un dossier vide de trop", [](const fs::path& r) { fs::create_directory(r / "images"); },
       "images"},
      {"un dossier a la place du rapport",
       [](const fs::path& r) {
         fs::remove(r / "rapport.md");
         ecrire_fichier(r / "rapport.md" / "notes.txt", "a garder");
       },
       "rapport.md"},
      {"pas de verdict", [](const fs::path& r) { fs::remove(r / "verdict.toml"); }, "essai"},
      {"un dossier vide",
       [](const fs::path& r) {
         fs::remove_all(r);
         fs::create_directory(r);
       },
       "essai"},
      {"un fichier a la place du dossier",
       [](const fs::path& r) {
         fs::remove_all(r);
         ecrire_fichier(r, "a garder");
       },
       "essai"},
      {"une execution en cours ou interrompue",
       [](const fs::path& r) { ecrire_fichier(r.parent_path() / "essai.tmp" / "1" / "x", "x"); },
       "essai.tmp"},
      {"un remplacement interrompu",
       [](const fs::path& r) { fs::rename(r, r.parent_path() / "essai.ancien"); }, "essai.ancien"},
  };
#if defined(__linux__)
  // Un lien dont le nom est permis reste un lien : ce qu'il désigne est ailleurs.
  const auto lien = [](const std::string& nom, const std::string& cible) {
    return [nom, cible](const fs::path& resultat) {
      ecrire_fichier(resultat.parent_path() / "ailleurs" / "schema.csv", "a garder");
      fs::remove(resultat / nom);
      fs::create_symlink(resultat.parent_path() / "ailleurs" / cible, resultat / nom);
    };
  };
  obstacles.push_back(
      {"un lien vers un fichier", lien("2/schema.csv", "schema.csv"), "schema.csv"});
  obstacles.push_back({"un lien vers un dossier", lien("77", "."), "77"});
  obstacles.push_back(
      {"un lien a la place du verdict", lien("verdict.toml", "schema.csv"), "verdict.toml"});
  obstacles.push_back({"un lien vers un vrai resultat",
                       [](const fs::path& r) {
                         fs::rename(r, r.parent_path() / "ailleurs");
                         fs::create_directory_symlink(r.parent_path() / "ailleurs", r);
                       },
                       "essai"});
#endif
  for (std::size_t rang = 0; rang < obstacles.size(); ++rang) {
    const Obstacle& obstacle = obstacles[rang];
    INFO(obstacle.raison);
    // Une copie du résultat, avec cet obstacle.
    const fs::path ou = banc.sortie().parent_path() / ("cas-" + std::to_string(rang));
    fs::create_directory(ou);
    fs::copy(banc.resultat(), ou / "essai", fs::copy_options::recursive);
    obstacle.poser(ou / "essai");
    const Contenu avant = contenu_de(ou);
    const Issue issue = banc.lancer_vers(ou, "second", true);
    CHECK(issue.code == code_demande);
    CHECK(issue.sortie == "");
    CHECK(issue.erreurs.find(obstacle.intrus) != std::string::npos);
    CHECK(difference(contenu_de(ou), avant) == "");
  }
  // Témoin : la même copie, sans obstacle, se remplace.
  CHECK(banc.executer("second", true).code == code_reussi);
#if defined(__linux__)
  // Le dossier de sortie, lui, peut être un lien vers un dossier.
  const fs::path raccourci = banc.sortie().parent_path() / "raccourci";
  fs::create_directory_symlink(banc.sortie(), raccourci);
  CHECK(banc.lancer_vers(raccourci, "premier", true).code == code_reussi);
  CHECK(contenu_de(banc.resultat()).contains("1/schema.csv"));
#endif
}

TEST_CASE("C14 T12 - six executions en meme temps", "[headless][dossier][C14]") {
  constexpr std::size_t nb_executions = 6;
  constexpr int tours = 15;
  const Banc banc;
  const Contenu premier = banc.resultat_neuf("premier");

  /// Combien de commandes ont rendu chaque code.
  struct Compte {
    std::size_t reussies{};
    std::size_t refusees{};
    std::size_t autres{};
  };
  // Six threads lancent le même scénario vers le même dossier, au même instant, puis recommencent
  // jusqu'à ce qu'un résultat existe, et une fois encore : il en arrive ainsi à tout moment du
  // calcul des autres, et juste quand il se termine.
  const auto lancer_ensemble = [&](const fs::path& ou, bool remplacer) {
    std::array<Compte, nb_executions> comptes{};
    std::latch depart{static_cast<std::ptrdiff_t>(nb_executions)};
    {
      std::vector<std::jthread> threads;
      for (std::size_t numero = 0; numero < nb_executions; ++numero) {
        threads.emplace_back([&, numero] {
          Compte& compte = comptes[numero];
          depart.arrive_and_wait();
          // Une erreur qui sortirait d'ici arrêterait tout le programme.
          try {
            for (bool derniere = false;;) {
              const int code = banc.lancer_vers(ou, "premier", remplacer).code;
              compte.reussies += code == code_reussi ? 1U : 0U;
              compte.refusees += code == code_demande ? 1U : 0U;
              compte.autres += code != code_reussi && code != code_demande ? 1U : 0U;
              if (derniere) {
                break;
              }
              derniere = fs::exists(ou / "essai");
            }
          } catch (const std::exception&) {
            ++compte.autres;
          }
        });
      }
    }
    Compte total;
    for (const Compte& compte : comptes) {
      total.reussies += compte.reussies;
      total.refusees += compte.refusees;
      total.autres += compte.autres;
    }
    return total;
  };
  for (int tour = 0; tour < tours; ++tour) {
    INFO("tour " << tour);
    const fs::path ou = banc.sortie() / std::to_string(tour);
    // Vers un dossier neuf : une seule écrit, toutes les autres sont refusées.
    const Compte neuves = lancer_ensemble(ou, false);
    CHECK(neuves.reussies == 1);
    CHECK(neuves.refusees >= nb_executions);
    CHECK(neuves.autres == 0);
    CHECK(difference(resultat_de(ou / "essai"), premier) == "");
    // En remplaçant, plusieurs peuvent réussir, l'une après l'autre ; jamais mélangées.
    const Compte suivantes = lancer_ensemble(ou, true);
    CHECK(suivantes.reussies >= 1);
    CHECK(suivantes.autres == 0);
    CHECK(difference(resultat_de(ou / "essai"), premier) == "");
    CHECK(std::distance(fs::directory_iterator{ou}, fs::directory_iterator{}) == 1);
  }
}

TEST_CASE("C14 T12 - renommage impossible sans rien perdre", "[headless][dossier][C14]") {
  // Un renommage qui échoue est rare, sauf sous Windows, où un fichier resté ouvert suffit. Ici, un
  // dossier d'un autre prend le nom voulu pendant le calcul, après les contrôles. Rien ne doit se
  // perdre : ni l'ancien résultat, ni le nouveau, ni ce dossier ; et le message dit où est le
  // nouveau.
  const Banc banc;
  const fs::path racine = banc.sortie().parent_path();
  const fs::path provisoire = banc.sortie() / "essai.tmp";
  // Un calcul assez long pour que le dossier ait le temps d'apparaître.
  ecrire_fichier(racine / "long.toml",
                 scenario_d_essai({.graines = "[2, 9, 4, 6, 8, 10]", .duree = "0.5"}));
  const Contenu nouveau = banc.resultat_neuf("long");
  constexpr int essais_max = 100;
  for (const bool remplacer : {true, false}) {
    const std::string pris = remplacer ? "essai.ancien" : "essai";
    INFO("nom pris pendant le calcul : " << pris);
    // Si le dossier apparaît trop tôt ou trop tard, l'essai ne dit rien : on le refait.
    bool a_temps = false;
    for (int essai = 0; essai < essais_max && !a_temps; ++essai) {
      fs::remove_all(banc.sortie());
      fs::create_directory(banc.sortie());
      if (remplacer) {
        REQUIRE(banc.executer("premier", false).code == code_reussi);
      }
      Contenu attendu = contenu_de(banc.sortie());
      ecrire_fichier(racine / "gene" / "notes.txt", "a garder");
      std::atomic<bool> fini{false};
      Issue issue;
      {
        const std::jthread gene{[&] {
          std::error_code ignore;
          while (!fini && !fs::exists(provisoire, ignore)) {
            std::this_thread::yield();
          }
          fs::rename(racine / "gene", banc.sortie() / pris, ignore);  // d'un coup, avec sa note
        }};
        try {
          issue = banc.executer("long", remplacer);
        } catch (const std::exception&) {
          issue.code = -1;
        }
        fini = true;
      }
      const bool trop_tot = issue.code == code_demande;
      const bool trop_tard = resultat_de(banc.resultat()) == nouveau;
      if (trop_tot || trop_tard) {
        continue;
      }
      a_temps = true;
      CHECK(issue.code == code_erreur);
      CHECK(issue.sortie == "");
      CHECK(issue.erreurs.find("essai.tmp") != std::string::npos);
      CHECK(difference(resultat_de(provisoire), nouveau) == "");
      fs::remove_all(provisoire);
      attendu[pris] = "un dossier";
      attendu[pris + "/notes.txt"] = "a garder";
      CHECK(difference(contenu_de(banc.sortie()), attendu) == "");
    }
    CHECK(a_temps);
  }
}

#if defined(__linux__)
namespace {

/// Limite la taille des fichiers que ce programme peut écrire, comme un disque plein. Aucune
/// assertion pendant ce temps : elle pourrait écrire elle aussi.
class LimiteDeTaille {
 public:
  explicit LimiteDeTaille(rlim_t octets) : ancien_signal_{std::signal(SIGXFSZ, SIG_IGN)} {
    getrlimit(RLIMIT_FSIZE, &ancienne_);
    const rlimit nouvelle{octets, ancienne_.rlim_max};
    setrlimit(RLIMIT_FSIZE, &nouvelle);
  }
  LimiteDeTaille(const LimiteDeTaille&) = delete;
  LimiteDeTaille& operator=(const LimiteDeTaille&) = delete;
  LimiteDeTaille(LimiteDeTaille&&) = delete;
  LimiteDeTaille& operator=(LimiteDeTaille&&) = delete;
  ~LimiteDeTaille() {
    setrlimit(RLIMIT_FSIZE, &ancienne_);
    static_cast<void>(std::signal(SIGXFSZ, ancien_signal_));
  }

 private:
  void (*ancien_signal_)(int);
  rlimit ancienne_{};
};

}  // namespace

TEST_CASE("C14 T12 - disque plein", "[headless][dossier][C14]") {
  const Banc banc;
  const auto verifier_l_echec = [&](const std::string& scenario, rlim_t octets) {
    const Contenu avant = contenu_de(banc.sortie());
    Issue issue;
    {
      const LimiteDeTaille limite{octets};
      issue = banc.executer(scenario, true);
    }
    CHECK(issue.code == code_erreur);
    CHECK(issue.sortie == "");
    CHECK(issue.erreurs != "");
    CHECK(difference(contenu_de(banc.sortie()), avant) == "");
  };
  // Sans ancien résultat, il ne reste rien ; avec lui, il reste lui, et pas de « essai.tmp ».
  fs::create_directory(banc.sortie());
  verifier_l_echec("premier", 100);
  REQUIRE(banc.executer("premier", false).code == code_reussi);
  verifier_l_echec("second", 100);
  // Une seule graine. Les deux textes tiendraient, mais pas tous les fichiers de mesures : un
  // résultat incomplet ne se publie pas.
  ecrire_fichier(banc.sortie().parent_path() / "seule.toml", scenario_d_essai({.graines = "[2]"}));
  verifier_l_echec("seule", 2000);
  REQUIRE(lire(banc.resultat() / "1" / "schema.csv").size() > 2000);

  // Les mesures s'écrivent, trois par série, mais pas les deux textes qui les résument : le
  // scénario a cent critères.
  std::string criteres = "valeur = 200\n";
  for (int numero = 0; numero < 100; ++numero) {
    criteres += "\n[[criteres]]\nmetrique = \"particules\"\ncondition = \"au_plus\"\nvaleur = 99\n";
  }
  ecrire_fichier(banc.sortie().parent_path() / "bavard.toml",
                 scenario_d_essai({.critere = criteres, .duree = "0.02"}));
  verifier_l_echec("bavard", 4000);
  // Sans limite, il s'exécute ; ses mesures tenaient, pas son verdict.
  CHECK(banc.executer("bavard", true).code == code_reussi);
  CHECK(lire(banc.resultat() / "verdict.toml").size() > 4000);
  CHECK(lire(banc.resultat() / "1" / "schema.csv").size() < 4000);

  // Le disque libéré, l'exécution refusée plus haut passe.
  CHECK(banc.executer("second", true).code == code_reussi);
}

// --- Renommage ou effacement refusé -------------------------------------------------------------

namespace {

/// Un administrateur passe outre les droits d'un dossier. S'il lance ce test, le programme prend
/// pour un temps l'identité d'un utilisateur ordinaire. À déclarer avant les dossiers temporaires,
/// qui doivent lui appartenir.
class UtilisateurOrdinaire {
 public:
  UtilisateurOrdinaire() : administrateur_{geteuid() == 0 && seteuid(personne) == 0} {}
  UtilisateurOrdinaire(const UtilisateurOrdinaire&) = delete;
  UtilisateurOrdinaire& operator=(const UtilisateurOrdinaire&) = delete;
  UtilisateurOrdinaire(UtilisateurOrdinaire&&) = delete;
  UtilisateurOrdinaire& operator=(UtilisateurOrdinaire&&) = delete;
  ~UtilisateurOrdinaire() {
    if (administrateur_ && seteuid(0) != 0) {
      std::abort();
    }
  }

 private:
  static constexpr uid_t personne = 65534;  ///< « nobody », sur toutes les distributions courantes
  bool administrateur_;
};

/// Donne ou retire à son propriétaire le droit d'écrire dans ce dossier : d'y créer, d'y renommer,
/// d'en effacer un élément.
void permettre_d_ecrire(const fs::path& dossier, bool permis) {
  std::error_code ignore;
  fs::permissions(dossier, fs::perms::owner_write,
                  permis ? fs::perm_options::add : fs::perm_options::remove, ignore);
}

/// Vrai si retirer ce droit empêche bien d'écrire.
bool droits_respectes() {
  const DossierTemporaire temporaire;
  std::error_code refus;
  permettre_d_ecrire(temporaire.chemin(), false);
  fs::create_directory(temporaire.chemin() / "sonde", refus);
  permettre_d_ecrire(temporaire.chemin(), true);
  return static_cast<bool>(refus);
}

/// Ce qui est refusé au programme quand il publie un résultat, et pour combien de temps.
struct Gene {
  bool remplacer{};   ///< un ancien résultat, « premier », est à remplacer par « second »
  bool effacement{};  ///< effacer l'ancien résultat ; sinon, renommer
  bool sans_fin{};    ///< sinon, un instant : 0,3 s
};

/// Ce qu'on trouve après l'exécution.
struct Suites {
  bool a_temps{false};  ///< la gêne est venue et partie quand il fallait
  Issue issue{};
  Lignes noms{};  ///< du dossier de sortie, dans l'ordre alphabétique
  Contenu essai{};
  Contenu provisoire{};
  Issue suivante{};  ///< d'une seconde exécution, si l'ancien résultat est resté
};

/// Une exécution sous cette gêne. Aucune assertion ici : elle tourne dans un thread du test.
Suites publier_malgre(const Gene& gene) {
  using std::chrono::steady_clock;
  const Banc banc;
  const fs::path provisoire = banc.sortie() / "essai.tmp";
  const fs::path ancien = banc.sortie() / "essai.ancien";
  const auto existe = [](const fs::path& chemin) {
    std::error_code ignore;
    return fs::exists(chemin, ignore);
  };
  fs::create_directory(banc.sortie());
  if (gene.remplacer) {
    static_cast<void>(banc.executer("premier", false));
  }
  if (gene.effacement) {
    permettre_d_ecrire(banc.resultat() / "1", false);
  }
  Suites suites;
  std::atomic<bool> fini{false};
  const auto depart = steady_clock::now();
  {
    const std::jthread surveillant{[&] {
      const auto attendre = [&](const auto& condition) {
        while (!fini && !condition()) {
          std::this_thread::yield();
        }
      };
      if (!gene.effacement) {
        // Dès que le programme a pris « essai.tmp », et avant qu'il ne le renomme. Il ne peut plus
        // le faire disparaître : s'il est encore là, la gêne est venue à temps.
        attendre([&] { return existe(provisoire); });
        permettre_d_ecrire(banc.sortie(), false);
        suites.a_temps = existe(provisoire);
      }
      if (gene.sans_fin) {
        return;
      }
      // Du moment où le programme va être refusé. « essai.ancien », lui, ne peut pas s'effacer
      // avant la fin de la gêne : on ne le manque jamais.
      attendre([&] { return existe(gene.effacement ? ancien : provisoire / "verdict.toml"); });
      if (!fini) {
        std::this_thread::sleep_for(std::chrono::milliseconds{300});
      }
      permettre_d_ecrire(gene.effacement ? ancien / "1" : banc.sortie(), true);
      // La gêne a duré moins que cela, donc moins que les trois secondes du programme. Sinon, sur
      // une machine très chargée, l'essai ne dit rien.
      const bool vite = steady_clock::now() - depart < std::chrono::milliseconds{2500};
      suites.a_temps = vite && (gene.effacement || suites.a_temps);
    }};
    try {
      suites.issue = banc.executer("second", gene.remplacer);
    } catch (const std::exception&) {
      suites.issue.code = -1;
    }
    fini = true;
  }
  if (gene.effacement && gene.sans_fin) {
    suites.a_temps = true;
    suites.suivante = banc.executer("second", true);
  }
  permettre_d_ecrire(banc.sortie(), true);
  permettre_d_ecrire(ancien / "1", true);
  permettre_d_ecrire(banc.resultat() / "1", true);
  for (const auto& entree : fs::directory_iterator{banc.sortie()}) {
    suites.noms.push_back(entree.path().filename().string());
  }
  std::sort(suites.noms.begin(), suites.noms.end());
  suites.essai = resultat_de(banc.resultat());
  suites.provisoire = resultat_de(provisoire);
  return suites;
}

/// Toutes ces exécutions à la fois, chacune dans son dossier : elles attendent, sans calculer. Si
/// la gêne arrive trop tôt ou trop tard, l'essai ne dit rien : il est refait.
std::vector<Suites> publier_ensemble(const std::vector<Gene>& genes) {
  constexpr int essais_max = 100;
  std::vector<Suites> toutes(genes.size());
  std::vector<std::jthread> threads;
  for (std::size_t rang = 0; rang < genes.size(); ++rang) {
    threads.emplace_back([&, rang] {
      try {
        for (int essai = 0; essai < essais_max && !toutes[rang].a_temps; ++essai) {
          toutes[rang] = publier_malgre(genes[rang]);
        }
      } catch (const std::exception& erreur) {
        toutes[rang].issue = {-1, "", erreur.what()};
      }
    });
  }
  threads.clear();  // les attend tous
  return toutes;
}

constexpr const char* sans_droits =
    "les droits d'un dossier n'arretent pas ce compte : rien ne peut etre verifie";

}  // namespace

TEST_CASE("C14 T12 - refus passager reessaye", "[headless][dossier][C14]") {
  // Ce que fait un antivirus sous Windows : pendant 0,3 s, un dossier ne se renomme pas, ou ne
  // s'efface pas. Le programme insiste, et l'on n'en voit rien.
  const UtilisateurOrdinaire ordinaire;
  if (!droits_respectes()) {
    SKIP(sans_droits);
  }
  const Contenu second = Banc{}.resultat_neuf("second");
  const std::vector<Gene> genes{
      {.remplacer = true}, {.remplacer = false}, {.remplacer = true, .effacement = true}};
  const std::vector<Suites> toutes = publier_ensemble(genes);
  for (std::size_t rang = 0; rang < genes.size(); ++rang) {
    const Suites& suites = toutes[rang];
    INFO((genes[rang].effacement ? "effacement" : "renommage")
         << " refuse, " << (genes[rang].remplacer ? "avec" : "sans") << " ancien resultat");
    CHECK(suites.a_temps);
    CHECK(suites.issue.erreurs == "");
    CHECK(suites.issue.code == code_reussi);
    CHECK(derniere_ligne(suites.issue.sortie) == "VERDICT reussi");
    CHECK(suites.noms == Lignes{"essai"});
    CHECK(difference(suites.essai, second) == "");
  }
}

TEST_CASE("C14 T12 - refus sans fin", "[headless][dossier][C14]") {
  // Le programme renonce au bout de trois secondes. Les deux cas attendent en même temps.
  const UtilisateurOrdinaire ordinaire;
  if (!droits_respectes()) {
    SKIP(sans_droits);
  }
  const Banc banc;
  const Contenu premier = banc.resultat_neuf("premier");
  const Contenu second = banc.resultat_neuf("second");
  const std::vector<Suites> toutes =
      publier_ensemble({{.remplacer = true, .sans_fin = true},
                        {.remplacer = true, .effacement = true, .sans_fin = true}});
  {
    INFO("renommage refuse");
    const Suites& suites = toutes[0];
    CHECK(suites.a_temps);
    CHECK(suites.issue.code == code_erreur);
    CHECK(suites.issue.sortie == "");
    CHECK(suites.issue.erreurs.find("essai.tmp") != std::string::npos);
    CHECK(suites.noms == Lignes{"essai", "essai.tmp"});
    CHECK(difference(suites.essai, premier) == "");
    CHECK(difference(suites.provisoire, second) == "");
  }
  {
    // Le nouveau résultat est en place : c'est un succès, avec un avertissement.
    INFO("effacement refuse");
    const Suites& suites = toutes[1];
    CHECK(suites.issue.code == code_reussi);
    CHECK(derniere_ligne(suites.issue.sortie) == "VERDICT reussi");
    CHECK(suites.issue.erreurs.find("essai.ancien") != std::string::npos);
    CHECK(suites.noms == Lignes{"essai", "essai.ancien"});
    CHECK(difference(suites.essai, second) == "");
    // L'exécution suivante le rappelle, au lieu de tout mélanger.
    CHECK(suites.suivante.code == code_demande);
    CHECK(suites.suivante.erreurs.find("essai.ancien") != std::string::npos);
  }
}
#endif
