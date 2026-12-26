// SPDX-License-Identifier: MIT
// Trous laissés par les tests de T0.12 (tranche T0.13). Un rapport ou un écran qui mentirait (C6,
// table R de la fiche) ; ce qui arrive au dossier de résultats quand quelqu'un y touche pendant le
// calcul (C8). Le code livré était juste sur chacun, mais rien ne l'aurait dit s'il avait changé.

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <functional>
#include <iterator>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/commandes.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "alife/headless/commande.hpp"
#include "alife/headless/sorties.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_headless.hpp"

#if defined(__linux__)
#include <cstdlib>
#include <unistd.h>
#endif

namespace {

namespace fs = std::filesystem;
using namespace alife::headless::tests;
using alife::command::AjouterParticule;
using alife::command::ModifierParametre;
using alife::command::RetirerParticule;
using alife::core::Energie;
using alife::core::IdEntite;
using alife::core::Instant;
using alife::headless::code_demande;
using alife::headless::code_echoue;
using alife::headless::code_erreur;
using alife::headless::code_reussi;
using alife::headless::texte_rapport;
using alife::metrics::Mesure;
using alife::scenario::Condition;
using alife::scenario::Constat;
using alife::scenario::ResultatGraine;
using alife::scenario::Scenario;
using alife::spatial::Espace;
using alife::spatial::Topologie;
using alife::world::Parametre;
using alife::world::Refus;

bool contient(const std::string& contenu, std::string_view morceau) {
  return contenu.find(morceau) != std::string::npos;
}

// --- C6 : le rapport ----------------------------------------------------------------------------

/// Le scénario et les résultats de la table V de T0.12, avec deux refus de plus.
Scenario scenario_de_la_table_r(std::int64_t fin = 2'000'000) {
  return {.nom = "exemple",
          .fin = Instant{fin},
          .graines = {7, 9'223'372'036'854'775'807U},
          .depart = {.espace = Espace{{8.0F, 8.0F}, Topologie::Tore}},
          .criteres = {
              {.metrique = "energie_totale",
               .condition = Condition::ConstantA,
               .valeur = 100.0,
               .tolerance_relative = 1e-12},
              {.metrique = "particules",
               .condition = Condition::AuMoins,
               .valeur = 2.5,
               .date = Instant{500'000},
               .proportion_graines_min = 0.5},
              {.metrique = "energie_reservoir", .condition = Condition::AuPlus, .valeur = 1e23}}};
}

Constat constat(bool reussi, double pire, std::int64_t date = 0) {
  return {reussi, Mesure{Instant{date}, pire}};
}

std::vector<ResultatGraine> resultats_de_la_table_r() {
  return {{.graine = 7,
           .hash = 0x2A,
           .constats = {constat(true, 100.00000000000001), constat(true, 3.0, 500'000),
                        constat(true, 1e6)}},
          {.graine = 9'223'372'036'854'775'807U,
           .hash = 0xFEDCBA9876543210U,
           .constats = {constat(false, std::numeric_limits<double>::quiet_NaN()),
                        {false, std::nullopt},
                        constat(true, -0.5)},
           .refus = {{Instant{30}, RetirerParticule{IdEntite{1}}, {Refus::ParticuleInconnue}},
                     {Instant{1'234'567},
                      AjouterParticule{{1.0F, 1.5F}, {0.0F, -0.25F}, Energie{9.0}},
                      {Refus::ReservoirInsuffisant}},
                     {Instant{2'000'000},
                      ModifierParametre{Parametre::PartEchangee, 2.0},
                      {Refus::ValeurInvalide}}}}};
}

/// Combien de fois cette ligne entière est dans le texte.
std::ptrdiff_t compter(const std::string& contenu, const std::string& ligne) {
  const Lignes lignes = lignes_de(contenu);
  return std::count(lignes.begin(), lignes.end(), ligne);
}

}  // namespace

TEST_CASE("C6 T13 - table R ligne par ligne", "[headless][sorties][C6]") {
  const std::string rapport =
      texte_rapport(scenario_de_la_table_r(), resultats_de_la_table_r(), "un jour");
  for (const char* const ligne : {
           "> [!failure] Échoué",
           "> Critères remplis : 2 sur 3. Événements refusés par le monde : 3.",
           "| 1. `energie_totale` | constant à 100, à 1e-12 près (écart relatif) | à tout instant "
           "| 1 sur 2 | 1 (toutes) | **non rempli** |",
           "| 2. `particules` | au moins 2.5 | à 0.5 s | 1 sur 2 | 0.5 | rempli |",
           "| 3. `energie_reservoir` | au plus 1e+23 | à tout instant | 2 sur 2 | 1 (toutes) "
           "| rempli |",
           "| 7 | 100.00000000000001 à 0 s | 3 à 0.5 s | 1e+06 à 0 s | 0 | `0x000000000000002a` |",
           "| 9223372036854775807 | **non** : nan à 0 s | **non** : aucune mesure | -0.5 à 0 s | 3 "
           "| `0xfedcba9876543210` |",
           "| 9223372036854775807 | 0.00003 s | retirer la particule 1 "
           "| particule jamais ajoutée, ou déjà retirée |",
           "| 9223372036854775807 | 1.234567 s "
           "| ajouter une particule en (1 ; 1.5), vitesse (0 ; -0.25), 9 J "
           "| le réservoir contient moins que l'énergie demandée |",
           "| 9223372036854775807 | 2 s | donner à `part_echangee` la valeur 2 "
           "| valeur hors des bornes de ce paramètre |",
       }) {
    INFO(ligne);
    CHECK(compter(rapport, ligne) == 1);
  }
  CHECK_FALSE(contient(rapport, "Réussi"));

  // La graine 7 seule : tout est rempli, rien n'est refusé.
  std::vector<ResultatGraine> une_seule = resultats_de_la_table_r();
  une_seule.pop_back();
  const std::string reussi = texte_rapport(scenario_de_la_table_r(), une_seule, "un jour");
  CHECK(compter(reussi, "> [!success] Réussi") == 1);
  CHECK(compter(reussi, "> Critères remplis : 3 sur 3. Événements refusés par le monde : aucun.") ==
        1);
  CHECK_FALSE(contient(reussi, "Échoué"));
}

TEST_CASE("C6 T13 - la duree des fenetres est dite", "[headless][sorties][C6]") {
  // Une mesure toutes les 0,01 s, 4 096 fenêtres au plus par série. Au-delà, une fenêtre résume
  // plusieurs mesures, et une date n'est plus que celle de son début.
  const auto rapport = [](std::int64_t fin) {
    return texte_rapport(scenario_de_la_table_r(fin), resultats_de_la_table_r(), "un jour");
  };
  const std::string longue = rapport(100'000'000);  // 10 001 mesures, donc quatre par fenêtre
  CHECK(contient(longue, "0.04 s"));
  const std::string juste_trop = rapport(40'960'000);  // 4 097 mesures, donc deux par fenêtre
  CHECK(contient(juste_trop, "0.02 s"));
  // 4 096 mesures, une par fenêtre : chaque date est exacte, il n'y a rien à dire.
  const std::string exacte = rapport(40'950'000);
  CHECK_FALSE(contient(exacte, "0.01 s"));
  CHECK_FALSE(contient(exacte, "0.02 s"));
}

TEST_CASE("C6 T13 - a l ecran un critere en echec se voit", "[headless][commande][C6]") {
  const DossierTemporaire temporaire;
  const fs::path scenario = temporaire.chemin() / "essai.toml";
  // Trente particules, dix au plus : le second critère échoue, pas le premier.
  ecrire_fichier(scenario, scenario_d_essai({.graines = "[1]", .critere = "valeur = 10"}));
  const Issue issue =
      lancer({"run", scenario.string(), "--sortie", (temporaire.chemin() / "sortie").string()});
  CHECK(issue.code == code_echoue);
  const Lignes lignes = lignes_de(issue.sortie);
  REQUIRE(lignes.size() >= 3);
  INFO(issue.sortie);
  CHECK(lignes[0].starts_with("rempli"));
  CHECK(lignes[1].starts_with("NON REMPLI"));
  CHECK(lignes.back() == "VERDICT echoue");
}

// --- C8 : quelqu'un touche au dossier de résultats pendant le calcul ----------------------------

namespace {

/// Six graines, deux à la fois : quand la première est finie, il reste à calculer les deux tiers.
constexpr const char* graines_du_calcul = "[2, 9, 4, 6, 8, 10]";
constexpr const char* premiere_graine = "2";
constexpr const char* derniere_graine = "10";

bool existe(const fs::path& chemin) {
  std::error_code ignore;
  return fs::exists(chemin, ignore);
}

/// Une graine est finie quand son schema.csv existe : c'est le dernier de ses fichiers.
bool finie(const fs::path& resultats, const char* graine) {
  return existe(resultats / graine / "schema.csv");
}

/// Déplace d'un coup ; faux si c'est impossible, pour l'instant ou pour toujours.
bool deplacer(const fs::path& de, const fs::path& vers) {
  std::error_code erreur;
  fs::rename(de, vers, erreur);
  return !erreur;
}

/// Un dossier de sortie, avec un ancien résultat si on le demande, et un calcul qu'on dérange.
class Chantier {
 public:
  explicit Chantier(bool ancien_resultat) : ancien_resultat_{ancien_resultat} {
    ecrire_fichier(racine() / "ancien.toml", scenario_d_essai({.graines = "[1, 2]"}));
    ecrire_fichier(racine() / "nouveau.toml",
                   scenario_d_essai({.graines = graines_du_calcul, .duree = "2"}));
    CHECK(executer("nouveau", racine() / "neuf").code == code_reussi);
    neuf_ = resultat_de(racine() / "neuf" / "essai");
  }

  [[nodiscard]] fs::path racine() const { return temporaire_.chemin(); }
  [[nodiscard]] fs::path sortie() const { return racine() / "sortie"; }
  [[nodiscard]] fs::path resultat() const { return sortie() / "essai"; }
  [[nodiscard]] fs::path provisoire() const { return sortie() / "essai.tmp"; }
  /// Prêt à être mis, d'un coup, là où il gêne.
  [[nodiscard]] fs::path gene() const { return racine() / "gene"; }

  /// Ce que le calcul écrit quand personne ne le dérange, sans la date du rapport.
  [[nodiscard]] const Contenu& neuf() const { return neuf_; }

  /// Lance le calcul, et fait ce geste dès que sa première graine est finie : tous les contrôles du
  /// départ sont passés. Un geste impossible se retente jusqu'à la fin du calcul. S'il vient trop
  /// tard, quand la dernière graine est finie elle aussi, l'essai ne dit rien : tout est refait.
  /// `gene_a_preparer` : fichiers à mettre dans gene(). `calcul` : où était le dossier provisoire
  /// quand le geste a été fait, s'il a changé de place.
  [[nodiscard]] Issue deranger(const std::vector<std::string>& gene_a_preparer,
                               const std::function<bool()>& geste, const fs::path& calcul = {}) {
    constexpr int essais_max = 100;
    const fs::path graines = calcul.empty() ? provisoire() : calcul;
    for (int essai = 0; essai < essais_max; ++essai) {
      preparer(gene_a_preparer);
      std::atomic<bool> fini{false};
      bool a_temps = false;
      Issue issue;
      {
        const std::jthread gestes{[&] {
          while (!fini && !finie(provisoire(), premiere_graine)) {
            std::this_thread::yield();
          }
          bool fait = false;
          while (!fini && !fait) {
            fait = geste();
            if (!fait) {
              std::this_thread::yield();
            }
          }
          // Dans cet ordre : si le dossier est encore là après, il y était quand on y a regardé.
          a_temps = fait && !finie(graines, derniere_graine) && existe(graines);
        }};
        try {
          issue = executer("nouveau", sortie());
        } catch (const std::exception& erreur) {
          issue = {-1, "", erreur.what()};
        }
        fini = true;
      }
      if (a_temps) {
        return issue;
      }
    }
    FAIL("en cent essais, aucun geste n'est venu pendant le calcul");
    return {};
  }

 private:
  [[nodiscard]] Issue executer(const std::string& scenario, const fs::path& ou) const {
    return lancer({"run", (racine() / (scenario + ".toml")).string(), "--sortie", ou.string(),
                   "--threads", "2", "--remplacer"});
  }

  void preparer(const std::vector<std::string>& gene_a_preparer) const {
    for (const char* const dossier : {"sortie", "gene", "ailleurs"}) {
      fs::remove_all(racine() / dossier);
    }
    fs::create_directory(sortie());
    if (ancien_resultat_) {
      REQUIRE(executer("ancien", sortie()).code == code_reussi);
    }
    for (const std::string& fichier : gene_a_preparer) {
      ecrire_fichier(gene() / fichier, "a garder");
    }
  }

  DossierTemporaire temporaire_;
  bool ancien_resultat_;
  Contenu neuf_{};
};

/// Le code d'une erreur, et rien à l'écran.
void verifier_l_erreur(const Issue& issue) {
  INFO(issue.erreurs);
  CHECK(issue.code == code_erreur);
  CHECK(issue.sortie == "");
}

}  // namespace

TEST_CASE("C8 T13 - le message dit ou est chaque resultat", "[headless][dossier][C8]") {
  // « essai.ancien » est pris pendant le calcul : l'ancien résultat ne peut pas s'écarter, il reste
  // donc à sa place, et le nouveau dans le dossier provisoire.
  Chantier chantier{true};
  const Issue issue = chantier.deranger(
      {"notes.txt"}, [&] { return deplacer(chantier.gene(), chantier.sortie() / "essai.ancien"); });
  verifier_l_erreur(issue);
  const auto ligne_de = [&](const std::string& debut) {
    const Lignes lignes = lignes_de(issue.erreurs);
    const auto trouvee = std::find_if(lignes.begin(), lignes.end(), [&](const std::string& une) {
      return une.starts_with(debut);
    });
    return trouvee == lignes.end() ? "pas de ligne <" + debut + ">" : *trouvee;
  };
  CHECK(ligne_de("Ancien résultat : « ").ends_with("/essai »"));
  CHECK(ligne_de("Nouveau résultat, complet : « ").ends_with("/essai.tmp »"));
  CHECK(contenu_de(chantier.resultat()).contains("1/schema.csv"));
  CHECK(difference(resultat_de(chantier.provisoire()), chantier.neuf()) == "");
}

TEST_CASE("C8 T13 - une note posee dans le dossier provisoire reste", "[headless][dossier][C8]") {
  // Un dossier nommé comme le rapport : celui-ci ne peut pas s'écrire, c'est une erreur en cours de
  // route. Le programme efface alors ce qu'il a écrit, mais jamais la note, et dit où elle est.
  Chantier chantier{false};
  const Issue issue = chantier.deranger({"notes.txt"}, [&] {
    return deplacer(chantier.gene(), chantier.provisoire() / "rapport.md");
  });
  verifier_l_erreur(issue);
  CHECK(difference(contenu_de(chantier.provisoire()),
                   {{"rapport.md", "un dossier"}, {"rapport.md/notes.txt", "a garder"}}) == "");
  // La première ligne dit ce qui a échoué ; une autre, où est ce qui reste.
  const Lignes lignes = lignes_de(issue.erreurs);
  CHECK(std::any_of(std::next(lignes.begin(), lignes.empty() ? 0 : 1), lignes.end(),
                    [](const std::string& une) { return contient(une, "essai.tmp/rapport.md"); }));
  CHECK_FALSE(existe(chantier.resultat()));
}

TEST_CASE("C8 T13 - un resultat ampute n est pas publie", "[headless][dossier][C8]") {
  // Une graine déjà finie disparaît pendant que les autres se calculent. Déplacée plutôt
  // qu'effacée : d'un coup, donc jamais à cheval sur la fin du calcul.
  Chantier chantier{false};
  const Issue issue = chantier.deranger(
      {}, [&] { return deplacer(chantier.provisoire() / premiere_graine, chantier.gene()); });
  verifier_l_erreur(issue);
  CHECK(issue.erreurs != "");
  CHECK_FALSE(existe(chantier.resultat()));
}

TEST_CASE("C8 T13 - le dossier d une autre execution reste", "[headless][dossier][C8]") {
  // Quelqu'un a écarté le dossier provisoire, et une autre exécution a repris son nom. Ses fichiers
  // ont les noms de ceux du programme : seul leur dossier, une graine inconnue, le distingue.
  Chantier chantier{false};
  const fs::path ailleurs = chantier.racine() / "ailleurs";
  const Issue issue = chantier.deranger(
      {"99/schema.csv"},
      [&] {
        // Le premier déplacement peut réussir seul, puis le second être refusé un instant.
        return (existe(ailleurs) || deplacer(chantier.provisoire(), ailleurs)) &&
               deplacer(chantier.gene(), chantier.provisoire());
      },
      ailleurs);
  verifier_l_erreur(issue);
  CHECK(lire(chantier.provisoire() / "99" / "schema.csv") == "a garder");
  CHECK_FALSE(existe(chantier.resultat()));
}

TEST_CASE("C8 T13 - une note posee dans l ancien resultat reste", "[headless][dossier][C8]") {
  // Une note rangée chez une graine de l'ancien résultat, pendant que le nouveau se calcule. Le
  // remplacement a lieu ; l'ancien n'est pas effacé, et le programme dit pourquoi.
  Chantier chantier{true};
  const Issue issue = chantier.deranger({"notes.txt"}, [&] {
    return deplacer(chantier.gene() / "notes.txt", chantier.resultat() / "1" / "notes.txt");
  });
  CHECK(issue.code == code_reussi);
  CHECK(derniere_ligne(issue.sortie) == "VERDICT reussi");
  INFO(issue.erreurs);
  CHECK(contient(issue.erreurs, "essai.ancien"));
  CHECK(contient(issue.erreurs, "notes.txt"));
  const Contenu ancien = contenu_de(chantier.sortie() / "essai.ancien");
  REQUIRE(ancien.contains("1/notes.txt"));
  CHECK(ancien.at("1/notes.txt") == "a garder");
  CHECK(ancien.contains("2/schema.csv"));  // rien n'en est effacé, pas même chez l'autre graine
  CHECK(difference(resultat_de(chantier.resultat()), chantier.neuf()) == "");
}

#if defined(__linux__)
namespace {

/// Un administrateur passe outre les droits d'un dossier : s'il lance ce test, le programme prend
/// pour un temps l'identité d'un utilisateur ordinaire (repris de test_dossier.cpp). À déclarer
/// avant les dossiers temporaires, qui doivent lui appartenir.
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

}  // namespace

TEST_CASE("C8 T13 - dossier de sortie interdit", "[headless][dossier][C8]") {
  // « Je n'ai pas pu regarder » n'est pas « le nom est pris » : le message dit la vraie raison,
  // sans quoi l'on chercherait en vain un dossier à supprimer.
  const UtilisateurOrdinaire ordinaire;
  const DossierTemporaire temporaire;
  const fs::path scenario = temporaire.chemin() / "essai.toml";
  const fs::path sortie = temporaire.chemin() / "sortie";
  ecrire_fichier(scenario, scenario_d_essai());
  fs::create_directory(sortie);
  fs::permissions(sortie, fs::perms::none);
  std::error_code refus;
  fs::create_directory(sortie / "sonde", refus);
  Issue issue;
  if (refus) {
    issue = lancer({"run", scenario.string(), "--sortie", sortie.string()});
  }
  fs::permissions(sortie, fs::perms::owner_all);  // avant tout échec : le dossier s'efface ensuite
  if (!refus) {
    SKIP("les droits d'un dossier n'arretent pas ce compte : rien ne peut etre verifie");
  }
  INFO(issue.erreurs);
  CHECK(issue.code == code_demande);
  CHECK(issue.sortie == "");
  CHECK(contient(issue.erreurs, "accès refusé"));
  CHECK_FALSE(contient(issue.erreurs, "existe déjà"));
  CHECK(fs::is_empty(sortie));
}
#endif
