// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique metrics (tranche T0.10) : type exact d'une erreur, écriture
// des fenêtres et des événements comme dans les tables de la fiche, dossier temporaire, contenu
// d'un dossier, registre et fichiers de la table X.

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <typeinfo>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/export.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé dans les tests, par précaution, comme
// dans sched_helpers.hpp : avant l'implémentation, tout appel de la brique lève une erreur.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

namespace alife::metrics::tests {

using core::EntityId;
using core::Instant;
using core::Step;

inline constexpr double infinity = std::numeric_limits<double>::infinity();
inline constexpr double positive_nan = std::numeric_limits<double>::quiet_NaN();

/// NaN dont le bit de signe est mis : celui que donne 0/0 sur un processeur x86.
inline double negative_nan() {
  return std::copysign(positive_nan, -1.0);
}

// --- Erreurs ------------------------------------------------------------------------------------

/// Type exact d'une erreur : filesystem_error dérive de std::runtime_error, invalid_argument de
/// std::logic_error, et CHECK_THROWS_AS ne les distinguerait pas.
enum class Error : std::uint8_t { None, InvalidArgument, OutOfRange, File, Other };

/// Ce que lève un appel. `code` et `culprit` (path1) n'ont de sens que pour Error::File.
struct Rejection {
  Error type{Error::None};
  std::error_code code{};
  std::filesystem::path culprit{};
};

template <class Call>
Rejection rejection_from(const Call& call) {
  try {
    call();
  } catch (const std::filesystem::filesystem_error& error) {
    if (typeid(error) == typeid(std::filesystem::filesystem_error)) {
      return {Error::File, error.code(), error.path1()};
    }
    return {Error::Other};
  } catch (const std::exception& error) {
    if (typeid(error) == typeid(std::invalid_argument)) {
      return {Error::InvalidArgument};
    }
    if (typeid(error) == typeid(std::out_of_range)) {
      return {Error::OutOfRange};
    }
    return {Error::Other};
  }
  return {};
}

template <class Call>
Error error_from(const Call& call) {
  return rejection_from(call).type;
}

// --- Textes, comme dans les tables de la fiche --------------------------------------------------

/// Nombre écrit avec assez de chiffres pour que deux valeurs différentes s'écrivent différemment :
/// « -0 » n'est pas « 0 ». Tous les NaN s'écrivent « nan ».
inline std::string to_text(double number) {
  if (std::isnan(number)) {
    return "nan";
  }
  std::array<char, 32> buffer{};
  const auto written = std::to_chars(buffer.data(), buffer.data() + buffer.size(), number,
                                     std::chars_format::general);
  return {buffer.data(), written.ptr};
}

/// Fenêtre dans la notation de la table F : « [début, fin[ nombre ; somme ; minimum ; maximum ».
inline std::string to_text(const Window& window) {
  return "[" + std::to_string(window.start.microseconds()) + ", " +
         std::to_string(window.end.microseconds()) + "[ " + std::to_string(window.count) + " ; " +
         to_text(window.sum) + " ; " + to_text(window.minimum) + " ; " + to_text(window.maximum);
}

inline std::vector<std::string> windows_of(const Series& series) {
  std::vector<std::string> texts;
  for (const Window& window : series.windows()) {
    texts.push_back(to_text(window));
  }
  return texts;
}

/// « valeur à instant », ou « rien ».
inline std::string last_of(const Series& series) {
  const auto sample = series.last();
  return sample.has_value()
             ? to_text(sample->value) + " a " + std::to_string(sample->instant.microseconds())
             : "rien";
}

/// Chaque événement : « instant ; entité ; valeurs ».
inline std::vector<std::string> events_of(const EventLog& events) {
  std::vector<std::string> texts;
  for (std::size_t index = 0; index < events.count(); ++index) {
    const Event event = events.event(index);
    std::string line =
        std::to_string(event.instant.microseconds()) + " ; " + std::to_string(event.entity.value);
    for (const double value : event.values) {
      line += " ; " + to_text(value);
    }
    texts.push_back(line);
  }
  return texts;
}

// --- Dossiers -----------------------------------------------------------------------------------

/// Dossier neuf, à ce seul test, effacé avec tout son contenu à la fin, même après un échec. ctest
/// lance plusieurs tests à la fois : un seul obtient chaque nom.
class TemporaryDirectory {
 public:
  TemporaryDirectory() : path_{create()} {}

  TemporaryDirectory(const TemporaryDirectory&) = delete;
  TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;
  TemporaryDirectory(TemporaryDirectory&&) = delete;
  TemporaryDirectory& operator=(TemporaryDirectory&&) = delete;

  ~TemporaryDirectory() {
    std::error_code ignored;
    std::filesystem::remove_all(path_, ignored);
  }

  [[nodiscard]] const std::filesystem::path& path() const { return path_; }

 private:
  static constexpr int max_attempts = 1000;

  /// Essaie les noms l'un après l'autre. Une erreur fait passer au suivant, comme un nom pris : si
  /// un autre test efface son dossier au même instant, create_directory peut voir le nom occupé,
  /// puis ne plus trouver de dossier, et signaler une erreur au lieu de rendre « faux ».
  static std::filesystem::path create() {
    const std::filesystem::path base = std::filesystem::temp_directory_path();
    std::error_code error;
    for (int number = 0; number < max_attempts; ++number) {
      std::filesystem::path trial = base / ("biome-metrics-" + std::to_string(number));
      if (std::filesystem::create_directory(trial, error)) {
        return trial;
      }
    }
    throw std::filesystem::filesystem_error{
        "aucun dossier temporaire : tous les noms biome-metrics-<n> sont pris ou refuses", base,
        error};
  }

  std::filesystem::path path_;
};

inline void write_file(const std::filesystem::path& file, std::string_view bytes) {
  std::ofstream stream{file, std::ios::binary};
  stream << bytes;
}

/// Octets du fichier, sans aucune traduction des fins de ligne.
inline std::string read(const std::filesystem::path& file) {
  std::ifstream stream{file, std::ios::binary};
  if (!stream.is_open()) {
    return "fichier illisible";
  }
  return {std::istreambuf_iterator<char>{stream}, std::istreambuf_iterator<char>{}};
}

/// Fichiers d'un dossier : nom, puis octets.
using Contents = std::map<std::string, std::string>;

inline Contents contents_of(const std::filesystem::path& directory) {
  Contents contents;
  for (const auto& entry : std::filesystem::directory_iterator{directory}) {
    contents[entry.path().filename().string()] =
        entry.is_directory() ? "un dossier" : read(entry.path());
  }
  return contents;
}

/// Ligne qui contient cet octet, sans sa fin de ligne.
inline std::string line_around(const std::string& bytes, std::size_t index) {
  const std::size_t previous = index == 0 ? std::string::npos : bytes.rfind('\n', index - 1);
  const std::size_t start = previous == std::string::npos ? 0 : previous + 1;
  return bytes.substr(start, bytes.find('\n', index) - start);
}

/// Première différence entre deux contenus, en clair ; vide s'ils sont égaux octet pour octet.
inline std::string difference(const Contents& actual, const Contents& expected) {
  for (const auto& [name, bytes] : expected) {
    const auto found = actual.find(name);
    if (found == actual.end()) {
      return name + " manque";
    }
    const std::string& actual_bytes = found->second;
    if (actual_bytes != bytes) {
      std::size_t index = 0;
      while (index < actual_bytes.size() && index < bytes.size() &&
             actual_bytes[index] == bytes[index]) {
        ++index;
      }
      return name + ", octet " + std::to_string(index) + " sur " + std::to_string(bytes.size()) +
             " : obtenu <" + line_around(actual_bytes, index) + "> ; attendu <" +
             line_around(bytes, index) + ">";
    }
  }
  for (const auto& [name, bytes] : actual) {
    if (!expected.contains(name)) {
      return name + " est en trop (" + std::to_string(bytes.size()) + " octets)";
    }
  }
  return {};
}

// --- Table X ------------------------------------------------------------------------------------

inline constexpr std::size_t table_x_windows = 4;

/// Les neuf mesures de la table F (1), aux instants 0, 10, 20…
inline constexpr std::array<double, 9> table_f_samples{5, 3, 8, 8, 1, 9, 2, 7, 4};

/// Remplit ce registre vide, de `table_x_windows` fenêtres, comme le dit la table X.
inline void fill_table_x(Registry& registry) {
  Series& energy = registry.add_series({.name = "energie",
                                        .unit = "J",
                                        .description = "particules et reservoir",
                                        .period = Step{10}});
  std::int64_t instant = 0;
  for (const double value : table_f_samples) {
    energy.record(Instant{instant}, value);
    instant += 10;
  }
  registry.add_series(
      {.name = "taille", .unit = "1", .description = "jamais mesuree", .period = Step{1'000'000}});
  EventLog& removal = registry.add_event_log(
      {.name = "retrait",
       .description = "particule retiree",
       .fields = {{.name = "energie", .unit = "J", .description = "rendue au reservoir"},
                  {.name = "x", .unit = "m", .description = "position"}}});
  removal.append(Instant{0}, EntityId{7}, {0.1, -0.5});
  removal.append(Instant{25}, EntityId{3}, {1e23, positive_nan});
  removal.append(Instant{25}, EntityId{std::uint64_t{1} << 40U}, {-0.0, 2.0});
  EventLog& shower =
      registry.add_event_log({.name = "averse", .description = "pluie sur tout le monde"});
  shower.append(Instant{40}, EntityId{}, {});
}

struct ExpectedFile {
  std::string_view name;
  std::string_view bytes;
};

inline constexpr std::string_view schema_header = "file,column,type,unit,description\n";

/// Les cinq fichiers de la table X de la fiche T0.10, avec les noms que T0.18 donne aux formats.
/// Les noms inventés par la table (« energie », « retrait »…) n'ont pas changé.
inline constexpr std::array<ExpectedFile, 5> table_x{{
    {"series_energie.csv",
     "start_us,end_us,count,mean,minimum,maximum\n"
     "0,40,4,6,3,8\n"
     "40,80,4,4.75,1,9\n"
     "80,120,1,4,4,4\n"},
    {"series_taille.csv", "start_us,end_us,count,mean,minimum,maximum\n"},
    {"events_retrait.csv",
     "t_us,entity,energie,x\n"
     "0,7,0.1,-0.5\n"
     "25,3,1e+23,nan\n"
     "25,1099511627776,0,2\n"},
    {"events_averse.csv",
     "t_us,entity\n"
     "40,0\n"},
    {"schema.csv",
     "file,column,type,unit,description\n"
     "series_energie.csv,start_us,integer,us,debut de la fenetre\n"
     "series_energie.csv,end_us,integer,us,fin de la fenetre (non comprise)\n"
     "series_energie.csv,count,integer,1,nombre de mesures (au plus une toutes les 10 us)\n"
     "series_energie.csv,mean,real,J,moyenne : particules et reservoir\n"
     "series_energie.csv,minimum,real,J,minimum : particules et reservoir\n"
     "series_energie.csv,maximum,real,J,maximum : particules et reservoir\n"
     "series_taille.csv,start_us,integer,us,debut de la fenetre\n"
     "series_taille.csv,end_us,integer,us,fin de la fenetre (non comprise)\n"
     "series_taille.csv,count,integer,1,nombre de mesures (au plus une toutes les 1000000 us)\n"
     "series_taille.csv,mean,real,1,moyenne : jamais mesuree\n"
     "series_taille.csv,minimum,real,1,minimum : jamais mesuree\n"
     "series_taille.csv,maximum,real,1,maximum : jamais mesuree\n"
     "events_retrait.csv,t_us,integer,us,date : particule retiree\n"
     "events_retrait.csv,entity,integer,1,identifiant de l'entite (0 : aucune)\n"
     "events_retrait.csv,energie,real,J,rendue au reservoir\n"
     "events_retrait.csv,x,real,m,position\n"
     "events_averse.csv,t_us,integer,us,date : pluie sur tout le monde\n"
     "events_averse.csv,entity,integer,1,identifiant de l'entite (0 : aucune)\n"},
}};

// Tailles données par la fiche T0.10, moins ce que les nouveaux noms retirent : 4, 4, 0, 0 et 15
// octets. Une faute de copie ci-dessus ne compile pas.
static_assert(table_x[0].bytes.size() == 88);
static_assert(table_x[1].bytes.size() == 43);
static_assert(table_x[2].bytes.size() == 71);
static_assert(table_x[3].bytes.size() == 17);
static_assert(table_x[4].bytes.size() == 1195);

/// Écart entre ce dossier et la table X, en clair ; vide s'il contient ces cinq fichiers, avec ces
/// octets, et rien d'autre.
inline std::string difference_from_table_x(const std::filesystem::path& directory) {
  Contents expected;
  for (const ExpectedFile& file : table_x) {
    expected.emplace(file.name, file.bytes);
  }
  return difference(contents_of(directory), expected);
}

}  // namespace alife::metrics::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::metrics::tests::Error> {
  static std::string convert(alife::metrics::tests::Error error) {
    switch (error) {
      case alife::metrics::tests::Error::None:
        return "aucune erreur";
      case alife::metrics::tests::Error::InvalidArgument:
        return "std::invalid_argument";
      case alife::metrics::tests::Error::OutOfRange:
        return "std::out_of_range";
      case alife::metrics::tests::Error::File:
        return "std::filesystem::filesystem_error";
      case alife::metrics::tests::Error::Other:
        break;
    }
    return "une erreur d'un autre type";
  }
};

}  // namespace Catch
