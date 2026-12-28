// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de l'application headless (tranche T0.12) : lancer une commande sans
// processus, dossiers temporaires, contenu complet d'un dossier et première différence, scénario
// d'essai, type exact d'une erreur.

#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <typeinfo>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/headless/command_line.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé dans les tests, par précaution, comme
// dans metrics_helpers.hpp : avant l'implémentation, tout appel de la brique lève une erreur.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

namespace alife::headless::tests {

using Lines = std::vector<std::string>;

inline Lines lines_of(const std::string& contents) {
  Lines lines;
  std::istringstream stream{contents};
  for (std::string line; std::getline(stream, line);) {
    lines.push_back(line);
  }
  return lines;
}

// --- Commandes ----------------------------------------------------------------------------------

/// Ce que donne une commande.
struct Outcome {
  int code{};
  std::string output{};
  std::string errors{};
};

inline Outcome run(const std::vector<std::string>& words) {
  std::vector<const char*> arguments;
  for (const std::string& word : words) {
    arguments.push_back(word.c_str());
  }
  std::ostringstream output;
  std::ostringstream errors;
  const int code = run_command_line(arguments, output, errors);
  return {code, output.str(), errors.str()};
}

/// La dernière ligne affichée, sans sa fin de ligne.
inline std::string last_line(const std::string& contents) {
  const Lines lines = lines_of(contents);
  return lines.empty() ? std::string{} : lines.back();
}

// --- Erreurs ------------------------------------------------------------------------------------

/// Vrai si l'appel lève exactement std::invalid_argument, et non un type dérivé.
template <class Call>
bool throws_invalid_argument(const Call& call) {
  try {
    static_cast<void>(call());
  } catch (const std::exception& error) {
    return typeid(error) == typeid(std::invalid_argument);
  }
  return false;
}

// --- Dossiers -----------------------------------------------------------------------------------

/// Dossier neuf, à ce seul test, effacé avec tout son contenu à la fin, même après un échec. ctest
/// lance plusieurs tests à la fois : un seul obtient chaque nom. Une erreur fait passer au nom
/// suivant, comme un nom pris (voir metrics_helpers.hpp).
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

  static std::filesystem::path create() {
    const std::filesystem::path base = std::filesystem::temp_directory_path();
    std::error_code error;
    for (int number = 0; number < max_attempts; ++number) {
      std::filesystem::path trial = base / ("biome-headless-" + std::to_string(number));
      if (std::filesystem::create_directory(trial, error)) {
        return trial;
      }
    }
    throw std::filesystem::filesystem_error{
        "aucun dossier temporaire : tous les noms biome-headless-<n> sont pris ou refuses", base,
        error};
  }

  std::filesystem::path path_;
};

/// Change le dossier courant du programme ; revient à l'ancien à la fin, même après une erreur. À
/// déclarer après le dossier temporaire : Windows n'efface pas un dossier courant.
class WorkingDirectory {
 public:
  explicit WorkingDirectory(const std::filesystem::path& directory)
      : old_{std::filesystem::current_path()} {
    std::filesystem::current_path(directory);
  }
  WorkingDirectory(const WorkingDirectory&) = delete;
  WorkingDirectory& operator=(const WorkingDirectory&) = delete;
  WorkingDirectory(WorkingDirectory&&) = delete;
  WorkingDirectory& operator=(WorkingDirectory&&) = delete;
  ~WorkingDirectory() {
    std::error_code ignored;
    std::filesystem::current_path(old_, ignored);
  }

 private:
  std::filesystem::path old_;
};

/// Écrit ce fichier, et ses dossiers parents au besoin.
inline void write_file(const std::filesystem::path& file, std::string_view bytes) {
  std::filesystem::create_directories(file.parent_path());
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

/// Tout ce qu'il y a sous un dossier : chemin depuis lui, avec des « / », puis octets.
using Contents = std::map<std::string, std::string>;

inline Contents contents_of(const std::filesystem::path& directory) {
  Contents contents;
  if (!std::filesystem::is_directory(directory)) {
    contents["."] = "n'est pas un dossier";
    return contents;
  }
  for (const auto& entry : std::filesystem::recursive_directory_iterator{directory}) {
    const std::string name = entry.path().lexically_relative(directory).generic_string();
    if (entry.is_symlink()) {
      contents[name] =
          "un lien vers " + std::filesystem::read_symlink(entry.path()).generic_string();
    } else {
      contents[name] = entry.is_directory() ? "un dossier" : read(entry.path());
    }
  }
  return contents;
}

/// Première différence entre deux contenus, en clair ; vide s'ils sont égaux octet pour octet.
inline std::string difference(const Contents& actual, const Contents& expected) {
  for (const auto& [name, bytes] : expected) {
    const auto found = actual.find(name);
    if (found == actual.end()) {
      return name + " manque";
    }
    if (found->second != bytes) {
      const Lines parsed_values = lines_of(found->second);
      const Lines wanted = lines_of(bytes);
      std::size_t index = 0;
      while (index < parsed_values.size() && index < wanted.size() &&
             parsed_values[index] == wanted[index]) {
        ++index;
      }
      return name + ", ligne " + std::to_string(index + 1) + " : obtenu <" +
             (index < parsed_values.size() ? parsed_values[index] : "rien") + "> ; attendu <" +
             (index < wanted.size() ? wanted[index] : "rien") + ">";
    }
  }
  for (const auto& [name, bytes] : actual) {
    if (!expected.contains(name)) {
      return name + " est en trop (" + std::to_string(bytes.size()) + " octets)";
    }
  }
  return {};
}

/// Le texte d'un rapport sans sa ligne « Date : », la seule qui change d'une exécution à l'autre.
inline std::string without_date(const std::string& report) {
  std::string remaining;
  for (const std::string& line : lines_of(report)) {
    if (!line.starts_with("Date : ")) {
      remaining += line + "\n";
    }
  }
  return remaining;
}

/// Le contenu d'un dossier de résultats, sans la ligne « Date : » de son rapport.
inline Contents result_in(const std::filesystem::path& directory) {
  Contents contents = contents_of(directory);
  const auto report = contents.find("rapport.md");
  if (report != contents.end()) {
    report->second = without_date(report->second);
  }
  return contents;
}

// --- Scénario d'essai ---------------------------------------------------------------------------

/// Ce qui change d'un essai à l'autre.
struct Trial {
  std::string seeds{"[1, 2, 3]"};
  std::string criterion{"valeur = 200"};  ///< fin du critère « au plus » de particules
  std::string event{};                    ///< bloc entier, facultatif
  std::string duration{"0.1"};
};

/// Un scénario « essai » de trente particules, qui réussit, avec deux critères.
inline std::string test_scenario(const Trial& trial = {}) {
  return "[scenario]\nnom = \"essai\"\nduree_s = " + trial.duration + "\ngraines = " + trial.seeds +
         "\n\n[monde]\ntype = \"particules\"\ntaille_m = [6, 5]\nenergie_totale_j = 200\n"
         "\n[population_initiale]\nnombre = 30\nenergie_max_j = 4\n\n" +
         trial.event +
         "\n[[criteres]]\nmetrique = \"energie_totale\"\ncondition = \"constant_a\"\n"
         "valeur = 200\ntolerance_relative = 1e-12\n"
         "\n[[criteres]]\nmetrique = \"particules\"\ncondition = \"au_plus\"\n" +
         trial.criterion + "\n";
}

}  // namespace alife::headless::tests
