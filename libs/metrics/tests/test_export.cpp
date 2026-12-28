// SPDX-License-Identifier: MIT
// Fichiers écrits par exporter (tranche T0.10) : textes exacts (C6), nombres en texte (C7), mêmes
// octets partout (C9), dossier et disque (C10). Valeurs attendues : tables X, N et E de la fiche de
// tranche, section 1. La relecture contre le schéma (C8) est dans test_relecture.cpp.

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <latch>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/export.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "metrics_helpers.hpp"

#if defined(__linux__)
#include <csignal>
#include <sys/resource.h>
#endif

namespace {

using namespace alife::metrics::tests;
using alife::metrics::EventLog;
using alife::metrics::export_csv;
using alife::metrics::Registry;
using alife::metrics::Series;

}  // namespace

// --- C6 : textes exacts -------------------------------------------------------------------------

TEST_CASE("C6 T10 - table X octet par octet", "[metrics][export][C6]") {
  const TemporaryDirectory temporary;
  SECTION("les cinq fichiers et aucun autre") {
    Registry registry{table_x_windows};
    fill_table_x(registry);
    const std::filesystem::path directory = temporary.path() / "essai" / "42";  // parents à créer
    export_csv(registry, directory);
    CHECK(difference_from_table_x(directory) == "");
  }
  SECTION("registre vide") {
    const Registry registry;
    export_csv(registry, temporary.path() / "vide");
    const Contents expected{{"schema.csv", std::string{schema_header}}};
    CHECK(difference(contents_of(temporary.path() / "vide"), expected) == "");
  }
}

// --- C7 : nombres en texte ----------------------------------------------------------------------

TEST_CASE("C7 T10 - table N", "[metrics][export][C7]") {
  struct Row {
    double value;
    const char* text;
  };
  using Limits = std::numeric_limits<double>;
  const std::vector<Row> table{
      {0.0, "0"},
      {-0.0, "0"},
      {1.0, "1"},
      {-1.5, "-1.5"},
      {0.1, "0.1"},
      {0.1 + 0.2, "0.30000000000000004"},
      {1.0 / 3.0, "0.3333333333333333"},
      {0.0001, "0.0001"},
      {0.00001, "1e-05"},
      {123456.0, "123456"},
      {999999.5, "999999.5"},
      {1000000.0, "1e+06"},
      {1234567.0, "1.234567e+06"},
      {240000000.0, "2.4e+08"},
      {9007199254740993.0, "9.007199254740992e+15"},
      {1e23, "1e+23"},
      {(Limits::max)(), "1.7976931348623157e+308"},
      {(Limits::min)(), "2.2250738585072014e-308"},
      {Limits::denorm_min(), "5e-324"},
      {infinity, "inf"},
      {-infinity, "-inf"},
      {positive_nan, "nan"},
      {negative_nan(), "nan"},
  };
  Registry registry;
  EventLog& numbers = registry.add_event_log(
      {.name = "nombre",
       .description = "table N",
       .fields = {{.name = "valeur", .unit = "1", .description = "valeur"}}});
  // Les mêmes, une par fenêtre : moyenne, minimum et maximum s'écrivent comme eux.
  Series& series = registry.add_series(
      {.name = "nombre", .unit = "1", .description = "table N", .period = Step{1}});
  std::string expected_events = "t_us,entite,valeur\n";
  std::string expected_series = "debut_us,fin_us,nombre,moyenne,minimum,maximum\n";
  std::int64_t instant = 0;
  for (const Row& row : table) {
    const std::string count = row.text;
    numbers.append(Instant{instant}, EntityId{}, {row.value});
    series.record(Instant{instant}, row.value);
    const std::string start = std::to_string(instant);
    ++instant;
    expected_events += start + ",0," + count + "\n";
    expected_series +=
        start + "," + std::to_string(instant) + ",1," + count + "," + count + "," + count + "\n";
  }
  // Plus grande date et plus grand identifiant : des entiers, écrits en entier. La fin de la
  // dernière fenêtre est ramenée au dernier instant.
  const Instant last{(std::numeric_limits<std::int64_t>::max)()};
  numbers.append(last, EntityId{(std::numeric_limits<std::uint64_t>::max)()}, {0.0});
  series.record(last, 0.0);
  expected_events += "9223372036854775807,18446744073709551615,0\n";
  expected_series += "9223372036854775807,9223372036854775807,1,0,0,0\n";

  const TemporaryDirectory temporary;
  export_csv(registry, temporary.path() / "nombres");
  Contents actual = contents_of(temporary.path() / "nombres");
  actual.erase("schema.csv");
  const Contents expected{{"evenements_nombre.csv", expected_events},
                          {"serie_nombre.csv", expected_series}};
  CHECK(difference(actual, expected) == "");
}

// --- C9 : mêmes octets --------------------------------------------------------------------------

namespace {

/// Écriture des nombres à la française : virgule décimale, espace entre les milliers.
class FrenchPunctuation final : public std::numpunct<char> {
 public:
  /// Jamais détruite par une « locale » (argument 1) : elle appartient au test.
  FrenchPunctuation() : std::numpunct<char>{1} {}
  ~FrenchPunctuation() override = default;

 protected:
  char do_decimal_point() const override { return ','; }
  char do_thousands_sep() const override { return ' '; }
  std::string do_grouping() const override { return "\3"; }
};

/// Change la « locale » globale du programme ; remet l'ancienne à la fin, même après une erreur.
class GlobalLocale {
 public:
  explicit GlobalLocale(const std::locale& incoming) : previous_{std::locale::global(incoming)} {}
  GlobalLocale(const GlobalLocale&) = delete;
  GlobalLocale& operator=(const GlobalLocale&) = delete;
  GlobalLocale(GlobalLocale&&) = delete;
  GlobalLocale& operator=(GlobalLocale&&) = delete;
  ~GlobalLocale() { std::locale::global(previous_); }

 private:
  std::locale previous_;
};

/// 1234,5 écrit par un flux ordinaire, donc selon la « locale » globale.
std::string locale_probe() {
  std::ostringstream stream;
  stream << 1234.5;
  return stream.str();
}

/// Premier octet qui n'est ni LF ni de l'ASCII imprimable, ou dernière ligne sans LF ; vide sinon.
std::string forbidden_byte(const std::filesystem::path& directory) {
  for (const auto& [name, bytes] : contents_of(directory)) {
    for (const char byte : bytes) {
      if (byte != '\n' && (byte < ' ' || byte > '~')) {
        return name + " : octet " + std::to_string(static_cast<unsigned char>(byte));
      }
    }
    if (bytes.empty() || bytes.back() != '\n') {
      return name + " : derniere ligne sans fin";
    }
  }
  return {};
}

}  // namespace

TEST_CASE("C9 T10 - memes octets a chaque export", "[metrics][export][C9]") {
  const TemporaryDirectory temporary;
  const std::filesystem::path& root = temporary.path();
  Registry registry{table_x_windows};
  fill_table_x(registry);

  export_csv(registry, root / "premier");
  export_csv(registry, root / "second");
  CHECK(difference_from_table_x(root / "premier") == "");
  CHECK(difference_from_table_x(root / "second") == "");
  CHECK(forbidden_byte(root / "premier") == "");

  const FrenchPunctuation punctuation;
  std::string before;
  std::string after;
  Error error = Error::None;
  {
    const GlobalLocale french{std::locale{std::locale::classic(), &punctuation}};
    before = locale_probe();
    error = error_from([&] { export_csv(registry, root / "troisieme"); });
    after = locale_probe();
  }
  CHECK(before == "1 234,5");  // le réglage du test agit bien
  CHECK(after == "1 234,5");   // et l'export n'y a pas touché
  CHECK(error == Error::None);
  CHECK(difference_from_table_x(root / "troisieme") == "");
}

TEST_CASE("C9 T10 - quatre registres dans quatre threads", "[metrics][export][C9]") {
  constexpr std::size_t thread_count = 4;
  constexpr int rounds = 5;
  const TemporaryDirectory temporary;
  std::array<std::string, thread_count> differences{};
  std::array<int, thread_count> exports{};
  {
    std::latch start{static_cast<std::ptrdiff_t>(thread_count)};
    std::vector<std::jthread> threads;
    for (std::size_t number = 0; number < thread_count; ++number) {
      threads.emplace_back([&, number] {
        start.arrive_and_wait();
        // Une erreur qui sortirait d'ici arrêterait tout le programme.
        try {
          for (int round = 0; round < rounds && differences[number].empty(); ++round) {
            const std::filesystem::path directory =
                temporary.path() / std::to_string(number) / std::to_string(round);
            Registry registry{table_x_windows};
            fill_table_x(registry);
            export_csv(registry, directory);
            differences[number] = difference_from_table_x(directory);
            ++exports[number];
          }
        } catch (const std::exception& error) {
          differences[number] = std::string{"erreur : "} + error.what();
        }
      });
    }
  }
  for (std::size_t number = 0; number < thread_count; ++number) {
    INFO("thread " << number);
    CHECK(differences[number] == "");
    CHECK(exports[number] == rounds);
  }
}

// --- C10 : dossier et disque --------------------------------------------------------------------

TEST_CASE("C10 T10 - dossiers refuses ou acceptes", "[metrics][export][C10]") {
  const TemporaryDirectory temporary;
  const std::filesystem::path& root = temporary.path();
  Registry registry{table_x_windows};
  fill_table_x(registry);
  const auto export_to = [&](const std::filesystem::path& directory) {
    return rejection_from([&] { export_csv(registry, directory); });
  };

  SECTION("dossier occupe par un fichier etranger") {
    std::filesystem::create_directory(root / "occupe");
    write_file(root / "occupe" / "notes.txt", "a garder");
    const Rejection rejection = export_to(root / "occupe");
    CHECK(rejection.type == Error::File);
    CHECK((rejection.code == std::errc::directory_not_empty));
    CHECK((rejection.culprit == root / "occupe"));
    CHECK(difference(contents_of(root / "occupe"), {{"notes.txt", "a garder"}}) == "");
    // Un dossier qui n'a qu'un sous-dossier est occupé lui aussi.
    CHECK((export_to(root).code == std::errc::directory_not_empty));
    CHECK(difference(contents_of(root), {{"occupe", "un dossier"}}) == "");
  }
  SECTION("dossier d un export precedent") {
    CHECK(export_to(root / "export").type == Error::None);
    const Registry empty;  // écrirait un autre schema.csv
    const Rejection rejection = rejection_from([&] { export_csv(empty, root / "export"); });
    CHECK(rejection.type == Error::File);
    CHECK((rejection.code == std::errc::directory_not_empty));
    CHECK((rejection.culprit == root / "export"));
    CHECK(difference_from_table_x(root / "export") == "");
  }
  SECTION("fichier a la place du dossier ou de son parent") {
    write_file(root / "vide", "");
    write_file(root / "plein", "a garder");
    for (const std::filesystem::path& directory :
         {root / "vide", root / "plein", root / "plein" / "42"}) {
      INFO(directory.filename().string());
      const Rejection rejection = export_to(directory);
      CHECK(rejection.type == Error::File);
      CHECK_FALSE((rejection.code == std::errc::directory_not_empty));
      CHECK((rejection.culprit == directory));
    }
    CHECK(difference(contents_of(root), {{"vide", ""}, {"plein", "a garder"}}) == "");
  }
  // Après l'erreur, le même registre s'exporte ailleurs : ici, dans un dossier existant et vide.
  std::filesystem::create_directory(root / "ailleurs");
  CHECK(export_to(root / "ailleurs").type == Error::None);
  CHECK(difference_from_table_x(root / "ailleurs") == "");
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

TEST_CASE("C10 T10 - disque plein", "[metrics][export][C10]") {
  const TemporaryDirectory temporary;
  Registry registry{table_x_windows};
  fill_table_x(registry);
  // Avec 0 octet, aucun fichier ne s'écrit. Avec 100, tous sauf schema.csv.
  for (const rlim_t bytes : {rlim_t{0}, rlim_t{100}}) {
    INFO(bytes << " octets au plus par fichier");
    const std::filesystem::path directory = temporary.path() / std::to_string(bytes);
    Rejection rejection;
    {
      const FileSizeLimit limit{bytes};
      rejection = rejection_from([&] { export_csv(registry, directory); });
    }
    CHECK(rejection.type == Error::File);
    CHECK((rejection.culprit.parent_path() == directory));
    REQUIRE(std::filesystem::is_directory(directory));
    CHECK_FALSE(contents_of(directory).contains("schema.csv"));
  }
  const std::filesystem::path elsewhere = temporary.path() / "ailleurs";
  CHECK(error_from([&] { export_csv(registry, elsewhere); }) == Error::None);
  CHECK(difference_from_table_x(elsewhere) == "");

  // Un fichier de mesures dépasse, seul dans son registre, alors que schema.csv tiendrait. Deux
  // tailles, car le texte attend dans un tampon : l'erreur peut n'apparaître qu'à la fermeture (500
  // lignes) ou dès l'écriture (20 000).
  const auto check = [&](const Registry& filled, const std::string& name) {
    const TemporaryDirectory separate;
    const std::filesystem::path directory = separate.path() / "limite";
    Rejection rejection;
    {
      const FileSizeLimit limit{1000};
      rejection = rejection_from([&] { export_csv(filled, directory); });
    }
    CHECK(rejection.type == Error::File);
    CHECK((rejection.culprit == directory / name));
    REQUIRE(std::filesystem::is_directory(directory));
    CHECK_FALSE(contents_of(directory).contains("schema.csv"));
    // Sans limite, tout s'écrit, et schema.csv tient bien en 1 000 octets.
    const std::filesystem::path complete = separate.path() / "complet";
    CHECK(error_from([&] { export_csv(filled, complete); }) == Error::None);
    CHECK(read(complete / name).size() > 1000);
    CHECK(read(complete / "schema.csv").starts_with(schema_header));
    CHECK(read(complete / "schema.csv").size() < 1000);
  };
  for (const std::int64_t lines : {500, 20'000}) {
    INFO(lines << " lignes");
    Registry single_series{20'000};
    Series& long_series = single_series.add_series(
        {.name = "longue", .unit = "1", .description = "essai", .period = Step{1}});
    Registry single_type;
    EventLog& many_events =
        single_type.add_event_log({.name = "nombreux", .description = "sans champ"});
    for (std::int64_t instant = 0; instant < lines; ++instant) {
      long_series.record(Instant{instant}, 0.5);
      many_events.append(Instant{instant}, EntityId{1}, {});
    }
    check(single_series, "serie_longue.csv");
    check(single_type, "evenements_nombreux.csv");
  }
}
#endif
