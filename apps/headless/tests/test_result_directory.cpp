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
using alife::headless::code_request;
using alife::headless::code_error;
using alife::headless::code_passed;

/// Un dossier de sortie, et de quoi y lancer un scénario nommé « essai ».
class TestBench {
 public:
  TestBench() {
    write_file(file("premier"), test_scenario());
    // Même nom, une seule graine commune, une autre durée : aucun fichier de même contenu.
    write_file(
        file("second"),
        test_scenario({.seeds = "[2, 9]", .criterion = "valeur = 201", .duration = "0.2"}));
  }

  [[nodiscard]] fs::path output() const { return temporary_.path() / "sortie"; }
  [[nodiscard]] fs::path result() const { return output() / "essai"; }

  /// Lance l'un des deux scénarios vers ce dossier.
  [[nodiscard]] Outcome run_into(const fs::path& where, const std::string& scenario,
                                  bool replace) const {
    std::vector<std::string> words{
        "run", file(scenario).string(), "--sortie", where.string(), "--threads", "2"};
    if (replace) {
      words.emplace_back("--remplacer");
    }
    return run(words);
  }
  [[nodiscard]] Outcome execute(const std::string& scenario, bool replace) const {
    return run_into(output(), scenario, replace);
  }

  /// Le résultat complet d'un des deux scénarios, sans la date de son rapport.
  [[nodiscard]] Contents fresh_result(const std::string& scenario) const {
    const fs::path where = temporary_.path() / ("neuf-" + scenario);
    CHECK(run_into(where, scenario, false).code == code_passed);
    return result_in(where / "essai");
  }

 private:
  [[nodiscard]] fs::path file(const std::string& scenario) const {
    return temporary_.path() / (scenario + ".toml");
  }

  TemporaryDirectory temporary_;
};

}  // namespace

TEST_CASE("C14 T12 - remplacer seulement sur demande", "[headless][dossier][C14]") {
  const TestBench bench;
  const Contents first = bench.fresh_result("premier");
  const Contents second = bench.fresh_result("second");
  REQUIRE(first.contains("1/schema.csv"));
  REQUIRE(difference(second, first) != "");

  // Rien à remplacer : permis. À côté, le dossier d'un autre, que personne ne touchera.
  write_file(bench.output() / "autre" / "notes.txt", "a garder");
  CHECK(bench.execute("premier", true).code == code_passed);
  CHECK(difference(result_in(bench.result()), first) == "");
  // Sans le demander : refusé, rapport et sa date compris.
  const Contents before = contents_of(bench.output());
  const Outcome rejection = bench.execute("second", false);
  CHECK(rejection.code == code_request);
  CHECK(rejection.output == "");
  CHECK(rejection.errors.find("essai") != std::string::npos);
  CHECK(difference(contents_of(bench.output()), before) == "");
  // En le demandant : remplacé en entier. Il ne reste ni les graines 1 et 3, ni dossier provisoire.
  const Outcome replacement = bench.execute("second", true);
  CHECK(replacement.errors == "");
  CHECK(replacement.code == code_passed);
  CHECK(difference(result_in(bench.result()), second) == "");
  CHECK(read(bench.output() / "autre" / "notes.txt") == "a garder");
  CHECK(std::distance(fs::directory_iterator{bench.output()}, fs::directory_iterator{}) == 2);
}

TEST_CASE("C14 T12 - rien d etranger n est efface", "[headless][dossier][C14]") {
  const TestBench bench;
  REQUIRE(bench.execute("premier", false).code == code_passed);

  /// Ce qu'on trouve dans l'ancien résultat, ou à côté de lui, et le nom que le refus doit citer.
  struct Obstacle {
    std::string reason;
    std::function<void(const fs::path& result)> put;
    std::string intruder;
  };
  const auto file = [](const std::string& name) {
    return [name](const fs::path& result) { write_file(result / name, "a garder"); };
  };
  std::vector<Obstacle> obstacles{
      {"un fichier dans le dossier", file("notes.txt"), "notes.txt"},
      {"un fichier chez une graine", file("2/notes.txt"), "notes.txt"},
      {"un fichier dans un sous-dossier", file("2/images/courbe.csv"), "images"},
      {"presque un fichier de mesures", file("2/serie_particules.csv.bak"),
       "serie_particules.csv.bak"},
      {"un csv d un autre nom", file("2/mes_series.csv"), "mes_series.csv"},
      {"un verdict chez une graine", file("2/verdict.toml"), "verdict.toml"},
      {"un dossier qui n est pas une graine", file("abc/schema.csv"), "abc"},
      {"une graine mal ecrite", file("05/schema.csv"), "05"},
      {"un dossier vide de trop", [](const fs::path& r) { fs::create_directory(r / "images"); },
       "images"},
      {"un dossier a la place du rapport",
       [](const fs::path& r) {
         fs::remove(r / "rapport.md");
         write_file(r / "rapport.md" / "notes.txt", "a garder");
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
         write_file(r, "a garder");
       },
       "essai"},
      {"une execution en cours ou interrompue",
       [](const fs::path& r) { write_file(r.parent_path() / "essai.tmp" / "1" / "x", "x"); },
       "essai.tmp"},
      {"un remplacement interrompu",
       [](const fs::path& r) { fs::rename(r, r.parent_path() / "essai.ancien"); }, "essai.ancien"},
  };
#if defined(__linux__)
  // Un lien dont le nom est permis reste un lien : ce qu'il désigne est ailleurs.
  const auto link = [](const std::string& name, const std::string& target) {
    return [name, target](const fs::path& result) {
      write_file(result.parent_path() / "ailleurs" / "schema.csv", "a garder");
      fs::remove(result / name);
      fs::create_symlink(result.parent_path() / "ailleurs" / target, result / name);
    };
  };
  obstacles.push_back(
      {"un lien vers un fichier", link("2/schema.csv", "schema.csv"), "schema.csv"});
  obstacles.push_back({"un lien vers un dossier", link("77", "."), "77"});
  obstacles.push_back(
      {"un lien a la place du verdict", link("verdict.toml", "schema.csv"), "verdict.toml"});
  obstacles.push_back({"un lien vers un vrai resultat",
                       [](const fs::path& r) {
                         fs::rename(r, r.parent_path() / "ailleurs");
                         fs::create_directory_symlink(r.parent_path() / "ailleurs", r);
                       },
                       "essai"});
#endif
  for (std::size_t index = 0; index < obstacles.size(); ++index) {
    const Obstacle& obstacle = obstacles[index];
    INFO(obstacle.reason);
    // Une copie du résultat, avec cet obstacle.
    const fs::path where = bench.output().parent_path() / ("cas-" + std::to_string(index));
    fs::create_directory(where);
    fs::copy(bench.result(), where / "essai", fs::copy_options::recursive);
    obstacle.put(where / "essai");
    const Contents before = contents_of(where);
    const Outcome outcome = bench.run_into(where, "second", true);
    CHECK(outcome.code == code_request);
    CHECK(outcome.output == "");
    CHECK(outcome.errors.find(obstacle.intruder) != std::string::npos);
    CHECK(difference(contents_of(where), before) == "");
  }
  // Témoin : la même copie, sans obstacle, se remplace.
  CHECK(bench.execute("second", true).code == code_passed);
#if defined(__linux__)
  // Le dossier de sortie, lui, peut être un lien vers un dossier.
  const fs::path shortcut = bench.output().parent_path() / "raccourci";
  fs::create_directory_symlink(bench.output(), shortcut);
  CHECK(bench.run_into(shortcut, "premier", true).code == code_passed);
  CHECK(contents_of(bench.result()).contains("1/schema.csv"));
#endif
}

TEST_CASE("C14 T12 - six executions en meme temps", "[headless][dossier][C14]") {
  constexpr std::size_t execution_count = 6;
  constexpr int rounds = 15;
  const TestBench bench;
  const Contents first = bench.fresh_result("premier");

  /// Combien de commandes ont rendu chaque code.
  struct Tally {
    std::size_t passed_counts{};
    std::size_t rejected{};
    std::size_t others{};
  };
  // Six threads lancent le même scénario vers le même dossier, au même instant, puis recommencent
  // jusqu'à ce qu'un résultat existe, et une fois encore : il en arrive ainsi à tout moment du
  // calcul des autres, et juste quand il se termine.
  const auto run_together = [&](const fs::path& where, bool replace) {
    std::array<Tally, execution_count> tallies{};
    std::latch start{static_cast<std::ptrdiff_t>(execution_count)};
    {
      std::vector<std::jthread> threads;
      for (std::size_t number = 0; number < execution_count; ++number) {
        threads.emplace_back([&, number] {
          Tally& tally = tallies[number];
          start.arrive_and_wait();
          // Une erreur qui sortirait d'ici arrêterait tout le programme.
          try {
            for (bool last = false;;) {
              const int code = bench.run_into(where, "premier", replace).code;
              tally.passed_counts += code == code_passed ? 1U : 0U;
              tally.rejected += code == code_request ? 1U : 0U;
              tally.others += code != code_passed && code != code_request ? 1U : 0U;
              if (last) {
                break;
              }
              last = fs::exists(where / "essai");
            }
          } catch (const std::exception&) {
            ++tally.others;
          }
        });
      }
    }
    Tally total;
    for (const Tally& tally : tallies) {
      total.passed_counts += tally.passed_counts;
      total.rejected += tally.rejected;
      total.others += tally.others;
    }
    return total;
  };
  for (int round = 0; round < rounds; ++round) {
    INFO("tour " << round);
    const fs::path where = bench.output() / std::to_string(round);
    // Vers un dossier neuf : une seule écrit, toutes les autres sont refusées.
    const Tally fresh_runs = run_together(where, false);
    CHECK(fresh_runs.passed_counts == 1);
    CHECK(fresh_runs.rejected >= execution_count);
    CHECK(fresh_runs.others == 0);
    CHECK(difference(result_in(where / "essai"), first) == "");
    // En remplaçant, plusieurs peuvent réussir, l'une après l'autre ; jamais mélangées.
    const Tally next_runs = run_together(where, true);
    CHECK(next_runs.passed_counts >= 1);
    CHECK(next_runs.others == 0);
    CHECK(difference(result_in(where / "essai"), first) == "");
    CHECK(std::distance(fs::directory_iterator{where}, fs::directory_iterator{}) == 1);
  }
}

TEST_CASE("C14 T12 - renommage impossible sans rien perdre", "[headless][dossier][C14]") {
  // Un renommage qui échoue est rare, sauf sous Windows, où un fichier resté ouvert suffit. Ici, un
  // dossier d'un autre prend le nom voulu pendant le calcul, après les contrôles. Rien ne doit se
  // perdre : ni l'ancien résultat, ni le nouveau, ni ce dossier ; et le message dit où est le
  // nouveau.
  const TestBench bench;
  const fs::path root = bench.output().parent_path();
  const fs::path staging = bench.output() / "essai.tmp";
  // Un calcul assez long pour que le dossier ait le temps d'apparaître.
  write_file(root / "long.toml",
                 test_scenario({.seeds = "[2, 9, 4, 6, 8, 10]", .duration = "0.5"}));
  const Contents fresh = bench.fresh_result("long");
  constexpr int max_attempts = 100;
  for (const bool replace : {true, false}) {
    const std::string taken = replace ? "essai.ancien" : "essai";
    INFO("nom pris pendant le calcul : " << taken);
    // Si le dossier apparaît trop tôt ou trop tard, l'essai ne dit rien : on le refait.
    bool in_time = false;
    for (int attempt = 0; attempt < max_attempts && !in_time; ++attempt) {
      fs::remove_all(bench.output());
      fs::create_directory(bench.output());
      if (replace) {
        REQUIRE(bench.execute("premier", false).code == code_passed);
      }
      Contents expected = contents_of(bench.output());
      write_file(root / "gene" / "notes.txt", "a garder");
      std::atomic<bool> finished{false};
      Outcome outcome;
      {
        const std::jthread disturbance{[&] {
          std::error_code ignored;
          while (!finished && !fs::exists(staging, ignored)) {
            std::this_thread::yield();
          }
          fs::rename(root / "gene", bench.output() / taken, ignored);  // d'un coup, avec sa note
        }};
        try {
          outcome = bench.execute("long", replace);
        } catch (const std::exception&) {
          outcome.code = -1;
        }
        finished = true;
      }
      const bool too_early = outcome.code == code_request;
      const bool too_late = result_in(bench.result()) == fresh;
      if (too_early || too_late) {
        continue;
      }
      in_time = true;
      CHECK(outcome.code == code_error);
      CHECK(outcome.output == "");
      CHECK(outcome.errors.find("essai.tmp") != std::string::npos);
      CHECK(difference(result_in(staging), fresh) == "");
      fs::remove_all(staging);
      expected[taken] = "un dossier";
      expected[taken + "/notes.txt"] = "a garder";
      CHECK(difference(contents_of(bench.output()), expected) == "");
    }
    CHECK(in_time);
  }
}

#if defined(__linux__)
namespace {

/// Limite la taille des fichiers que ce programme peut écrire, comme un disque plein. Aucune
/// assertion pendant ce temps : elle pourrait écrire elle aussi.
class FileSizeLimit {
 public:
  explicit FileSizeLimit(rlim_t bytes) : previous_handler_{std::signal(SIGXFSZ, SIG_IGN)} {
    getrlimit(RLIMIT_FSIZE, &previous_);
    const rlimit incoming{bytes, previous_.rlim_max};
    setrlimit(RLIMIT_FSIZE, &incoming);
  }
  FileSizeLimit(const FileSizeLimit&) = delete;
  FileSizeLimit& operator=(const FileSizeLimit&) = delete;
  FileSizeLimit(FileSizeLimit&&) = delete;
  FileSizeLimit& operator=(FileSizeLimit&&) = delete;
  ~FileSizeLimit() {
    setrlimit(RLIMIT_FSIZE, &previous_);
    static_cast<void>(std::signal(SIGXFSZ, previous_handler_));
  }

 private:
  void (*previous_handler_)(int);
  rlimit previous_{};
};

}  // namespace

TEST_CASE("C14 T12 - disque plein", "[headless][dossier][C14]") {
  const TestBench bench;
  const auto check_failure = [&](const std::string& scenario, rlim_t bytes) {
    const Contents before = contents_of(bench.output());
    Outcome outcome;
    {
      const FileSizeLimit limit{bytes};
      outcome = bench.execute(scenario, true);
    }
    CHECK(outcome.code == code_error);
    CHECK(outcome.output == "");
    CHECK(outcome.errors != "");
    CHECK(difference(contents_of(bench.output()), before) == "");
  };
  // Sans ancien résultat, il ne reste rien ; avec lui, il reste lui, et pas de « essai.tmp ».
  fs::create_directory(bench.output());
  check_failure("premier", 100);
  REQUIRE(bench.execute("premier", false).code == code_passed);
  check_failure("second", 100);
  // Une seule graine. Les deux textes tiendraient, mais pas tous les fichiers de mesures : un
  // résultat incomplet ne se publie pas.
  write_file(bench.output().parent_path() / "seule.toml", test_scenario({.seeds = "[2]"}));
  check_failure("seule", 2000);
  REQUIRE(read(bench.result() / "1" / "schema.csv").size() > 2000);

  // Les mesures s'écrivent, trois par série, mais pas les deux textes qui les résument : le
  // scénario a cent critères.
  std::string criteria = "valeur = 200\n";
  for (int number = 0; number < 100; ++number) {
    criteria += "\n[[criteres]]\nmetrique = \"particules\"\ncondition = \"au_plus\"\nvaleur = 99\n";
  }
  write_file(bench.output().parent_path() / "bavard.toml",
                 test_scenario({.criterion = criteria, .duration = "0.02"}));
  check_failure("bavard", 4000);
  // Sans limite, il s'exécute ; ses mesures tenaient, pas son verdict.
  CHECK(bench.execute("bavard", true).code == code_passed);
  CHECK(read(bench.result() / "verdict.toml").size() > 4000);
  CHECK(read(bench.result() / "1" / "schema.csv").size() < 4000);

  // Le disque libéré, l'exécution refusée plus haut passe.
  CHECK(bench.execute("second", true).code == code_passed);
}

// --- Renommage ou effacement refusé -------------------------------------------------------------

namespace {

/// Un administrateur passe outre les droits d'un dossier. S'il lance ce test, le programme prend
/// pour un temps l'identité d'un utilisateur ordinaire. À déclarer avant les dossiers temporaires,
/// qui doivent lui appartenir.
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

/// Donne ou retire à son propriétaire le droit d'écrire dans ce dossier : d'y créer, d'y renommer,
/// d'en effacer un élément.
void allow_writing(const fs::path& directory, bool is_allowed) {
  std::error_code ignored;
  fs::permissions(directory, fs::perms::owner_write,
                  is_allowed ? fs::perm_options::add : fs::perm_options::remove, ignored);
}

/// Vrai si retirer ce droit empêche bien d'écrire.
bool permissions_enforced() {
  const TemporaryDirectory temporary;
  std::error_code rejection;
  allow_writing(temporary.path(), false);
  fs::create_directory(temporary.path() / "sonde", rejection);
  allow_writing(temporary.path(), true);
  return static_cast<bool>(rejection);
}

/// Ce qui est refusé au programme quand il publie un résultat, et pour combien de temps.
struct Disturbance {
  bool replace{};   ///< un ancien résultat, « premier », est à remplacer par « second »
  bool on_erase{};  ///< effacer l'ancien résultat ; sinon, renommer
  bool endless{};    ///< sinon, un instant : 0,3 s
};

/// Ce qu'on trouve après l'exécution.
struct Aftermath {
  bool in_time{false};  ///< la gêne est venue et partie quand il fallait
  Outcome outcome{};
  Lines names{};  ///< du dossier de sortie, dans l'ordre alphabétique
  Contents attempt{};
  Contents staging{};
  Outcome next{};  ///< d'une seconde exécution, si l'ancien résultat est resté
};

/// Une exécution sous cette gêne. Aucune assertion ici : elle tourne dans un thread du test.
Aftermath publish_despite(const Disturbance& disturbance) {
  using std::chrono::steady_clock;
  const TestBench bench;
  const fs::path staging = bench.output() / "essai.tmp";
  const fs::path old = bench.output() / "essai.ancien";
  const auto path_exists = [](const fs::path& path) {
    std::error_code ignored;
    return fs::exists(path, ignored);
  };
  fs::create_directory(bench.output());
  if (disturbance.replace) {
    static_cast<void>(bench.execute("premier", false));
  }
  if (disturbance.on_erase) {
    allow_writing(bench.result() / "1", false);
  }
  Aftermath aftermath;
  std::atomic<bool> finished{false};
  const auto start = steady_clock::now();
  {
    const std::jthread watcher{[&] {
      const auto wait_for = [&](const auto& condition) {
        while (!finished && !condition()) {
          std::this_thread::yield();
        }
      };
      if (!disturbance.on_erase) {
        // Dès que le programme a pris « essai.tmp », et avant qu'il ne le renomme. Il ne peut plus
        // le faire disparaître : s'il est encore là, la gêne est venue à temps.
        wait_for([&] { return path_exists(staging); });
        allow_writing(bench.output(), false);
        aftermath.in_time = path_exists(staging);
      }
      if (disturbance.endless) {
        return;
      }
      // Du moment où le programme va être refusé. « essai.ancien », lui, ne peut pas s'effacer
      // avant la fin de la gêne : on ne le manque jamais.
      wait_for([&] { return path_exists(disturbance.on_erase ? old : staging / "verdict.toml"); });
      if (!finished) {
        std::this_thread::sleep_for(std::chrono::milliseconds{300});
      }
      allow_writing(disturbance.on_erase ? old / "1" : bench.output(), true);
      // La gêne a duré moins que cela, donc moins que les trois secondes du programme. Sinon, sur
      // une machine très chargée, l'essai ne dit rien.
      const bool quickly = steady_clock::now() - start < std::chrono::milliseconds{2500};
      aftermath.in_time = quickly && (disturbance.on_erase || aftermath.in_time);
    }};
    try {
      aftermath.outcome = bench.execute("second", disturbance.replace);
    } catch (const std::exception&) {
      aftermath.outcome.code = -1;
    }
    finished = true;
  }
  if (disturbance.on_erase && disturbance.endless) {
    aftermath.in_time = true;
    aftermath.next = bench.execute("second", true);
  }
  allow_writing(bench.output(), true);
  allow_writing(old / "1", true);
  allow_writing(bench.result() / "1", true);
  for (const auto& entry : fs::directory_iterator{bench.output()}) {
    aftermath.names.push_back(entry.path().filename().string());
  }
  std::sort(aftermath.names.begin(), aftermath.names.end());
  aftermath.attempt = result_in(bench.result());
  aftermath.staging = result_in(staging);
  return aftermath;
}

/// Toutes ces exécutions à la fois, chacune dans son dossier : elles attendent, sans calculer. Si
/// la gêne arrive trop tôt ou trop tard, l'essai ne dit rien : il est refait.
std::vector<Aftermath> publish_together(const std::vector<Disturbance>& disturbances) {
  constexpr int max_attempts = 100;
  std::vector<Aftermath> all(disturbances.size());
  std::vector<std::jthread> threads;
  for (std::size_t index = 0; index < disturbances.size(); ++index) {
    threads.emplace_back([&, index] {
      try {
        for (int attempt = 0; attempt < max_attempts && !all[index].in_time; ++attempt) {
          all[index] = publish_despite(disturbances[index]);
        }
      } catch (const std::exception& error) {
        all[index].outcome = {-1, "", error.what()};
      }
    });
  }
  threads.clear();  // les attend tous
  return all;
}

constexpr const char* without_permissions =
    "les droits d'un dossier n'arretent pas ce compte : rien ne peut etre verifie";

}  // namespace

TEST_CASE("C14 T12 - refus passager reessaye", "[headless][dossier][C14]") {
  // Ce que fait un antivirus sous Windows : pendant 0,3 s, un dossier ne se renomme pas, ou ne
  // s'efface pas. Le programme insiste, et l'on n'en voit rien.
  const OrdinaryUser plain;
  if (!permissions_enforced()) {
    SKIP(without_permissions);
  }
  const Contents second = TestBench{}.fresh_result("second");
  const std::vector<Disturbance> disturbances{
      {.replace = true}, {.replace = false}, {.replace = true, .on_erase = true}};
  const std::vector<Aftermath> all = publish_together(disturbances);
  for (std::size_t index = 0; index < disturbances.size(); ++index) {
    const Aftermath& aftermath = all[index];
    INFO((disturbances[index].on_erase ? "effacement" : "renommage")
         << " refuse, " << (disturbances[index].replace ? "avec" : "sans") << " ancien resultat");
    CHECK(aftermath.in_time);
    CHECK(aftermath.outcome.errors == "");
    CHECK(aftermath.outcome.code == code_passed);
    CHECK(last_line(aftermath.outcome.output) == "VERDICT reussi");
    CHECK(aftermath.names == Lines{"essai"});
    CHECK(difference(aftermath.attempt, second) == "");
  }
}

TEST_CASE("C14 T12 - refus sans fin", "[headless][dossier][C14]") {
  // Le programme renonce au bout de trois secondes. Les deux cas attendent en même temps.
  const OrdinaryUser plain;
  if (!permissions_enforced()) {
    SKIP(without_permissions);
  }
  const TestBench bench;
  const Contents first = bench.fresh_result("premier");
  const Contents second = bench.fresh_result("second");
  const std::vector<Aftermath> all =
      publish_together({{.replace = true, .endless = true},
                        {.replace = true, .on_erase = true, .endless = true}});
  {
    INFO("renommage refuse");
    const Aftermath& aftermath = all[0];
    CHECK(aftermath.in_time);
    CHECK(aftermath.outcome.code == code_error);
    CHECK(aftermath.outcome.output == "");
    CHECK(aftermath.outcome.errors.find("essai.tmp") != std::string::npos);
    CHECK(aftermath.names == Lines{"essai", "essai.tmp"});
    CHECK(difference(aftermath.attempt, first) == "");
    CHECK(difference(aftermath.staging, second) == "");
  }
  {
    // Le nouveau résultat est en place : c'est un succès, avec un avertissement.
    INFO("effacement refuse");
    const Aftermath& aftermath = all[1];
    CHECK(aftermath.outcome.code == code_passed);
    CHECK(last_line(aftermath.outcome.output) == "VERDICT reussi");
    CHECK(aftermath.outcome.errors.find("essai.ancien") != std::string::npos);
    CHECK(aftermath.names == Lines{"essai", "essai.ancien"});
    CHECK(difference(aftermath.attempt, second) == "");
    // L'exécution suivante le rappelle, au lieu de tout mélanger.
    CHECK(aftermath.next.code == code_request);
    CHECK(aftermath.next.errors.find("essai.ancien") != std::string::npos);
  }
}
#endif
