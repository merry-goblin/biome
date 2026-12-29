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

#include "alife/command/commands.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/headless/command_line.hpp"
#include "alife/headless/outputs.hpp"
#include "alife/metrics/series.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "headless_helpers.hpp"

#if defined(__linux__)
#include <cstdlib>
#include <unistd.h>
#endif

namespace {

namespace fs = std::filesystem;
using namespace alife::headless::tests;
using alife::command::AddParticle;
using alife::command::RemoveParticle;
using alife::command::SetParameter;
using alife::core::Energy;
using alife::core::EntityId;
using alife::core::Instant;
using alife::headless::code_error;
using alife::headless::code_failed;
using alife::headless::code_passed;
using alife::headless::code_rejected;
using alife::headless::report_text;
using alife::metrics::Sample;
using alife::scenario::Condition;
using alife::scenario::Finding;
using alife::scenario::Scenario;
using alife::scenario::SeedResult;
using alife::spatial::Space;
using alife::spatial::Topology;
using alife::world::Parameter;
using alife::world::Rejection;

bool contains(const std::string& contents, std::string_view piece) {
  return contents.find(piece) != std::string::npos;
}

// --- C6 : le rapport ----------------------------------------------------------------------------

/// Le scénario et les résultats de la table V de T0.12, avec deux refus de plus.
Scenario table_r_scenario(std::int64_t end = 2'000'000) {
  return {
      .name = "exemple",
      .end = Instant{end},
      .seeds = {7, 9'223'372'036'854'775'807U},
      .setup = {.space = Space{{8.0F, 8.0F}, Topology::Torus}},
      .criteria = {{.metric = "total_energy",
                    .condition = Condition::EqualTo,
                    .value = 100.0,
                    .relative_tolerance = 1e-12},
                   {.metric = "particles",
                    .condition = Condition::AtLeast,
                    .value = 2.5,
                    .time = Instant{500'000},
                    .min_seed_fraction = 0.5},
                   {.metric = "reservoir_energy", .condition = Condition::AtMost, .value = 1e23}}};
}

Finding finding(bool passed, double worst, std::int64_t time = 0) {
  return {passed, Sample{Instant{time}, worst}};
}

std::vector<SeedResult> table_r_results() {
  return {{.seed = 7,
           .hash = 0x2A,
           .findings = {finding(true, 100.00000000000001), finding(true, 3.0, 500'000),
                        finding(true, 1e6)}},
          {.seed = 9'223'372'036'854'775'807U,
           .hash = 0xFEDCBA9876543210U,
           .findings = {finding(false, std::numeric_limits<double>::quiet_NaN()),
                        {false, std::nullopt},
                        finding(true, -0.5)},
           .rejections = {{Instant{30}, RemoveParticle{EntityId{1}}, {Rejection::UnknownParticle}},
                          {Instant{1'234'567},
                           AddParticle{{1.0F, 1.5F}, {0.0F, -0.25F}, Energy{9.0}},
                           {Rejection::InsufficientReservoir}},
                          {Instant{2'000'000},
                           SetParameter{Parameter::ExchangeFraction, 2.0},
                           {Rejection::InvalidValue}}}}};
}

/// Combien de fois cette ligne entière est dans le texte.
std::ptrdiff_t count_matches(const std::string& contents, const std::string& line) {
  const Lines lines = lines_of(contents);
  return std::count(lines.begin(), lines.end(), line);
}

}  // namespace

TEST_CASE("C6 T13 - table R ligne par ligne", "[headless][outputs][C6]") {
  const std::string report = report_text(table_r_scenario(), table_r_results(), "un jour");
  for (const char* const line : {
           "> [!failure] Échoué",
           "> Critères remplis : 2 sur 3. Événements refusés par le monde : 3.",
           "| 1. `total_energy` | constant à 100, à 1e-12 près (écart relatif) | à tout instant "
           "| 1 sur 2 | 1 (toutes) | **non rempli** |",
           "| 2. `particles` | au moins 2.5 | à 0.5 s | 1 sur 2 | 0.5 | rempli |",
           "| 3. `reservoir_energy` | au plus 1e+23 | à tout instant | 2 sur 2 | 1 (toutes) "
           "| rempli |",
           "| 7 | 100.00000000000001 à 0 s | 3 à 0.5 s | 1e+06 à 0 s | 0 | `0x000000000000002a` |",
           "| 9223372036854775807 | **non** : nan à 0 s | **non** : aucune mesure | -0.5 à 0 s | 3 "
           "| `0xfedcba9876543210` |",
           "| 9223372036854775807 | 0.00003 s | retirer la particule 1 "
           "| particule jamais ajoutée, ou déjà retirée |",
           "| 9223372036854775807 | 1.234567 s "
           "| ajouter une particule en (1 ; 1.5), vitesse (0 ; -0.25), 9 J "
           "| le réservoir contient moins que l'énergie demandée |",
           "| 9223372036854775807 | 2 s | donner à `exchange_fraction` la valeur 2 "
           "| valeur hors des bornes de ce paramètre |",
       }) {
    INFO(line);
    CHECK(count_matches(report, line) == 1);
  }
  CHECK_FALSE(contains(report, "Réussi"));

  // La graine 7 seule : tout est rempli, rien n'est refusé.
  std::vector<SeedResult> only_one = table_r_results();
  only_one.pop_back();
  const std::string passed = report_text(table_r_scenario(), only_one, "un jour");
  CHECK(count_matches(passed, "> [!success] Réussi") == 1);
  CHECK(count_matches(
            passed, "> Critères remplis : 3 sur 3. Événements refusés par le monde : aucun.") == 1);
  CHECK_FALSE(contains(passed, "Échoué"));

  // Les deux autres réglages dont T0.18 a changé le nom : la ligne cite la clé des scénarios.
  std::vector<SeedResult> settings = only_one;
  settings[0].rejections = {
      {Instant{500'000}, SetParameter{Parameter::MaxSpeed, -1.0}, {Rejection::InvalidValue}},
      {Instant{2'000'000},
       SetParameter{Parameter::ExchangeRange, -2.5},
       {Rejection::InvalidValue}}};
  const std::string rejected = report_text(table_r_scenario(), settings, "un jour");
  for (const char* const line : {
           "| 7 | 0.5 s | donner à `max_speed_m_s` la valeur -1 "
           "| valeur hors des bornes de ce paramètre |",
           "| 7 | 2 s | donner à `exchange_range_m` la valeur -2.5 "
           "| valeur hors des bornes de ce paramètre |",
       }) {
    INFO(line);
    CHECK(count_matches(rejected, line) == 1);
  }
}

TEST_CASE("C6 T13 - la duree des fenetres est dite", "[headless][outputs][C6]") {
  // Une mesure toutes les 0,01 s, 4 096 fenêtres au plus par série. Au-delà, une fenêtre résume
  // plusieurs mesures, et une date n'est plus que celle de son début.
  const auto report = [](std::int64_t end) {
    return report_text(table_r_scenario(end), table_r_results(), "un jour");
  };
  const std::string long_series = report(100'000'000);  // 10 001 mesures, donc quatre par fenêtre
  CHECK(contains(long_series, "0.04 s"));
  const std::string just_too_many = report(40'960'000);  // 4 097 mesures, donc deux par fenêtre
  CHECK(contains(just_too_many, "0.02 s"));
  // 4 096 mesures, une par fenêtre : chaque date est exacte, il n'y a rien à dire.
  const std::string exact = report(40'950'000);
  CHECK_FALSE(contains(exact, "0.01 s"));
  CHECK_FALSE(contains(exact, "0.02 s"));
}

TEST_CASE("C6 T13 - a l ecran un critere en echec se voit", "[headless][command_line][C6]") {
  const TemporaryDirectory temporary;
  const fs::path scenario = temporary.path() / "essai.toml";
  // Trente particules, dix au plus : le second critère échoue, pas le premier.
  write_file(scenario, test_scenario({.seeds = "[1]", .criterion = "value = 10"}));
  const Outcome outcome =
      run({"run", scenario.string(), "--output", (temporary.path() / "sortie").string()});
  CHECK(outcome.code == code_failed);
  const Lines lines = lines_of(outcome.output);
  REQUIRE(lines.size() >= 3);
  INFO(outcome.output);
  CHECK(lines[0].starts_with("rempli"));
  CHECK(lines[1].starts_with("NON REMPLI"));
  CHECK(lines.back() == "VERDICT echoue");
}

// --- C8 : quelqu'un touche au dossier de résultats pendant le calcul ----------------------------

namespace {

/// Six graines, deux à la fois : quand la première est finie, il reste à calculer les deux tiers.
constexpr const char* run_seeds = "[2, 9, 4, 6, 8, 10]";
constexpr const char* first_seed = "2";
constexpr const char* last_seed = "10";

bool path_exists(const fs::path& path) {
  std::error_code ignored;
  return fs::exists(path, ignored);
}

/// Une graine est finie quand son schema.csv existe : c'est le dernier de ses fichiers.
bool is_finished(const fs::path& results, const char* seed) {
  return path_exists(results / seed / "schema.csv");
}

/// Déplace d'un coup ; faux si c'est impossible, pour l'instant ou pour toujours.
bool move_path(const fs::path& from, const fs::path& to) {
  std::error_code error;
  fs::rename(from, to, error);
  return !error;
}

/// Un dossier de sortie, avec un ancien résultat si on le demande, et un calcul qu'on dérange.
class RunningJob {
 public:
  explicit RunningJob(bool old_result) : old_result_{old_result} {
    write_file(root() / "ancien.toml", test_scenario({.seeds = "[1, 2]"}));
    write_file(root() / "nouveau.toml", test_scenario({.seeds = run_seeds, .duration = "2"}));
    CHECK(execute("nouveau", root() / "neuf").code == code_passed);
    fresh_ = result_in(root() / "neuf" / "essai");
  }

  [[nodiscard]] fs::path root() const { return temporary_.path(); }
  [[nodiscard]] fs::path output() const { return root() / "sortie"; }
  [[nodiscard]] fs::path result() const { return output() / "essai"; }
  [[nodiscard]] fs::path staging() const { return output() / "essai.tmp"; }
  /// Prêt à être mis, d'un coup, là où il gêne.
  [[nodiscard]] fs::path disturbance() const { return root() / "gene"; }

  /// Ce que le calcul écrit quand personne ne le dérange, sans la date du rapport.
  [[nodiscard]] const Contents& fresh() const { return fresh_; }

  /// Lance le calcul, et fait ce geste dès que sa première graine est finie : tous les contrôles du
  /// départ sont passés. Un geste impossible se retente jusqu'à la fin du calcul. S'il vient trop
  /// tard, quand la dernière graine est finie elle aussi, l'essai ne dit rien : tout est refait.
  /// `prepared_obstacles` : fichiers à mettre dans disturbance(). `run_directory` : où était le
  /// dossier provisoire quand le geste a été fait, s'il a changé de place.
  [[nodiscard]] Outcome disturb(const std::vector<std::string>& prepared_obstacles,
                                const std::function<bool()>& action,
                                const fs::path& run_directory = {}) {
    constexpr int max_attempts = 100;
    const fs::path seeds = run_directory.empty() ? staging() : run_directory;
    for (int attempt = 0; attempt < max_attempts; ++attempt) {
      prepare(prepared_obstacles);
      std::atomic<bool> finished{false};
      bool in_time = false;
      Outcome outcome;
      {
        const std::jthread actions{[&] {
          while (!finished && !is_finished(staging(), first_seed)) {
            std::this_thread::yield();
          }
          bool done = false;
          while (!finished && !done) {
            done = action();
            if (!done) {
              std::this_thread::yield();
            }
          }
          // Dans cet ordre : si le dossier est encore là après, il y était quand on y a regardé.
          in_time = done && !is_finished(seeds, last_seed) && path_exists(seeds);
        }};
        try {
          outcome = execute("nouveau", output());
        } catch (const std::exception& error) {
          outcome = {-1, "", error.what()};
        }
        finished = true;
      }
      if (in_time) {
        return outcome;
      }
    }
    FAIL("en cent essais, aucun geste n'est venu pendant le calcul");
    return {};
  }

 private:
  [[nodiscard]] Outcome execute(const std::string& scenario, const fs::path& where) const {
    return run({"run", (root() / (scenario + ".toml")).string(), "--output", where.string(),
                "--threads", "2", "--replace"});
  }

  void prepare(const std::vector<std::string>& prepared_obstacles) const {
    for (const char* const directory : {"sortie", "gene", "ailleurs"}) {
      fs::remove_all(root() / directory);
    }
    fs::create_directory(output());
    if (old_result_) {
      REQUIRE(execute("ancien", output()).code == code_passed);
    }
    for (const std::string& file : prepared_obstacles) {
      write_file(disturbance() / file, "a garder");
    }
  }

  TemporaryDirectory temporary_;
  bool old_result_;
  Contents fresh_{};
};

/// Le code d'une erreur, et rien à l'écran.
void check_error(const Outcome& outcome) {
  INFO(outcome.errors);
  CHECK(outcome.code == code_error);
  CHECK(outcome.output == "");
}

}  // namespace

TEST_CASE("C8 T13 - le message dit ou est chaque resultat", "[headless][result_directory][C8]") {
  // « essai.old » est pris pendant le calcul : l'ancien résultat ne peut pas s'écarter, il reste
  // donc à sa place, et le nouveau dans le dossier provisoire.
  RunningJob job{true};
  const Outcome outcome = job.disturb(
      {"notes.txt"}, [&] { return move_path(job.disturbance(), job.output() / "essai.old"); });
  check_error(outcome);
  const auto line_starting_with = [&](const std::string& start) {
    const Lines lines = lines_of(outcome.errors);
    const auto found = std::find_if(lines.begin(), lines.end(), [&](const std::string& item) {
      return item.starts_with(start);
    });
    return found == lines.end() ? "pas de ligne <" + start + ">" : *found;
  };
  CHECK(line_starting_with("Ancien résultat : « ").ends_with("/essai »"));
  CHECK(line_starting_with("Nouveau résultat, complet : « ").ends_with("/essai.tmp »"));
  CHECK(contents_of(job.result()).contains("1/schema.csv"));
  CHECK(difference(result_in(job.staging()), job.fresh()) == "");
}

TEST_CASE("C8 T13 - une note posee dans le dossier provisoire reste",
          "[headless][result_directory][C8]") {
  // Un dossier nommé comme le rapport : celui-ci ne peut pas s'écrire, c'est une erreur en cours de
  // route. Le programme efface alors ce qu'il a écrit, mais jamais la note, et dit où elle est.
  RunningJob job{false};
  const Outcome outcome = job.disturb(
      {"notes.txt"}, [&] { return move_path(job.disturbance(), job.staging() / "report.md"); });
  check_error(outcome);
  CHECK(difference(contents_of(job.staging()),
                   {{"report.md", "un dossier"}, {"report.md/notes.txt", "a garder"}}) == "");
  // La première ligne dit ce qui a échoué ; une autre, où est ce qui reste.
  const Lines lines = lines_of(outcome.errors);
  CHECK(std::any_of(std::next(lines.begin(), lines.empty() ? 0 : 1), lines.end(),
                    [](const std::string& item) { return contains(item, "essai.tmp/report.md"); }));
  CHECK_FALSE(path_exists(job.result()));
}

TEST_CASE("C8 T13 - un resultat ampute n est pas publie", "[headless][result_directory][C8]") {
  // Une graine déjà finie disparaît pendant que les autres se calculent. Déplacée plutôt
  // qu'effacée : d'un coup, donc jamais à cheval sur la fin du calcul.
  RunningJob job{false};
  const Outcome outcome =
      job.disturb({}, [&] { return move_path(job.staging() / first_seed, job.disturbance()); });
  check_error(outcome);
  CHECK(outcome.errors != "");
  CHECK_FALSE(path_exists(job.result()));
}

TEST_CASE("C8 T13 - le dossier d une autre execution reste", "[headless][result_directory][C8]") {
  // Quelqu'un a écarté le dossier provisoire, et une autre exécution a repris son nom. Ses fichiers
  // ont les noms de ceux du programme : seul leur dossier, une graine inconnue, le distingue.
  RunningJob job{false};
  const fs::path elsewhere = job.root() / "ailleurs";
  const Outcome outcome = job.disturb(
      {"99/schema.csv"},
      [&] {
        // Le premier déplacement peut réussir seul, puis le second être refusé un instant.
        return (path_exists(elsewhere) || move_path(job.staging(), elsewhere)) &&
               move_path(job.disturbance(), job.staging());
      },
      elsewhere);
  check_error(outcome);
  CHECK(read(job.staging() / "99" / "schema.csv") == "a garder");
  CHECK_FALSE(path_exists(job.result()));
}

TEST_CASE("C8 T13 - une note posee dans l ancien resultat reste",
          "[headless][result_directory][C8]") {
  // Une note rangée chez une graine de l'ancien résultat, pendant que le nouveau se calcule. Le
  // remplacement a lieu ; l'ancien n'est pas effacé, et le programme dit pourquoi.
  RunningJob job{true};
  const Outcome outcome = job.disturb({"notes.txt"}, [&] {
    return move_path(job.disturbance() / "notes.txt", job.result() / "1" / "notes.txt");
  });
  CHECK(outcome.code == code_passed);
  CHECK(last_line(outcome.output) == "VERDICT reussi");
  INFO(outcome.errors);
  CHECK(contains(outcome.errors, "essai.old"));
  CHECK(contains(outcome.errors, "notes.txt"));
  const Contents old = contents_of(job.output() / "essai.old");
  REQUIRE(old.contains("1/notes.txt"));
  CHECK(old.at("1/notes.txt") == "a garder");
  CHECK(old.contains("2/schema.csv"));  // rien n'en est effacé, pas même chez l'autre graine
  CHECK(difference(result_in(job.result()), job.fresh()) == "");
}

#if defined(__linux__)
namespace {

/// Un administrateur passe outre les droits d'un dossier : s'il lance ce test, le programme prend
/// pour un temps l'identité d'un utilisateur ordinaire (repris de test_result_directory.cpp). À
/// déclarer avant les dossiers temporaires, qui doivent lui appartenir.
class OrdinaryUser {
 public:
  OrdinaryUser() : was_root_{geteuid() == 0 && seteuid(nobody) == 0} {}
  OrdinaryUser(const OrdinaryUser&) = delete;
  OrdinaryUser& operator=(const OrdinaryUser&) = delete;
  OrdinaryUser(OrdinaryUser&&) = delete;
  OrdinaryUser& operator=(OrdinaryUser&&) = delete;
  ~OrdinaryUser() {
    if (was_root_ && seteuid(0) != 0) {
      std::abort();
    }
  }

 private:
  static constexpr uid_t nobody = 65534;  ///< « nobody », sur toutes les distributions courantes
  bool was_root_;
};

}  // namespace

TEST_CASE("C8 T13 - dossier de sortie interdit", "[headless][result_directory][C8]") {
  // « Je n'ai pas pu regarder » n'est pas « le nom est pris » : le message dit la vraie raison,
  // sans quoi l'on chercherait en vain un dossier à supprimer.
  const OrdinaryUser plain;
  const TemporaryDirectory temporary;
  const fs::path scenario = temporary.path() / "essai.toml";
  const fs::path output = temporary.path() / "sortie";
  write_file(scenario, test_scenario());
  fs::create_directory(output);
  fs::permissions(output, fs::perms::none);
  std::error_code rejection;
  fs::create_directory(output / "sonde", rejection);
  Outcome outcome;
  if (rejection) {
    outcome = run({"run", scenario.string(), "--output", output.string()});
  }
  fs::permissions(output, fs::perms::owner_all);  // avant tout échec : le dossier s'efface ensuite
  if (!rejection) {
    SKIP("les droits d'un dossier n'arretent pas ce compte : rien ne peut etre verifie");
  }
  INFO(outcome.errors);
  CHECK(outcome.code == code_rejected);
  CHECK(outcome.output == "");
  CHECK(contains(outcome.errors, "accès refusé"));
  CHECK_FALSE(contains(outcome.errors, "existe déjà"));
  CHECK(fs::is_empty(output));
}
#endif
