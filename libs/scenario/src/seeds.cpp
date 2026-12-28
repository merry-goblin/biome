// SPDX-License-Identifier: MIT
#include "seeds.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

#include "alife/scenario/parsing.hpp"
#include "document.hpp"
#include "section.hpp"

namespace alife::scenario {

namespace {

namespace fs = std::filesystem;

constexpr const char* seeds_key = "graines";

/// Les graines écrites dans cette liste ; s'arrête à la première faute, une seule par clé.
std::vector<std::uint64_t> read_list(Section& section, const toml::array& list) {
  if (list.empty()) {
    section.reject(seeds_key, "doit contenir une graine au moins");
    return {};
  }
  std::vector<std::uint64_t> seeds;
  std::set<std::int64_t> already_seen;
  for (std::size_t index = 0; index < list.size(); ++index) {
    const std::optional<std::int64_t> seed = list[index].value_exact<std::int64_t>();
    if (!seed || *seed < 0) {
      section.reject_element(seeds_key, index,
                              "une graine est un nombre entier de 0 à 9223372036854775807, écrit "
                              "sans point");
      return {};
    }
    if (!already_seen.insert(*seed).second) {
      section.reject_element(seeds_key, index, "cette graine est déjà dans la liste");
      return {};
    }
    seeds.push_back(static_cast<std::uint64_t>(*seed));
  }
  return seeds;
}

/// Le dossier où est ce fichier, en chemin absolu et sans « .. » : on peut en remonter les parents.
std::filesystem::path directory_of(const std::filesystem::path& path) {
  std::error_code error;
  return std::filesystem::absolute(path.parent_path() / "graines", error)
      .lexically_normal()
      .parent_path();
}

/// Le jeu de ce nom le plus proche : dans ce dossier, puis dans chacun de ses parents.
struct Lookup {
  fs::path file{};         ///< vide si aucun dossier n'a rien à ce nom
  std::string blocker{};  ///< pourquoi ce fichier ne peut pas servir ; vide s'il le peut
};

/// Vrai s'il n'y a rien à cet endroit ; faux dans le doute, et pour un lien sans cible.
bool is_absent(const fs::path& path) {
  std::error_code error;
  return fs::symlink_status(path, error).type() == fs::file_type::not_found;
}

/// Pourquoi ce qu'il y a là ne peut pas servir de jeu ; vide si c'est un fichier.
std::string blocker_of(const fs::path& path) {
  std::error_code error;
  switch (fs::status(path, error).type()) {  // au bout des liens
    case fs::file_type::regular:
      return {};
    case fs::file_type::not_found:
      return "c'est un lien sans cible";
    case fs::file_type::none:
      return os_error_text(error);
    default:
      return "ce n'est pas un fichier";
  }
}

/// Seule une absence certaine fait remonter d'un dossier. Tout le reste arrête la recherche : le
/// jeu du même nom d'un dossier parent aurait sans doute d'autres graines.
Lookup find_seed_set(const std::string& name, fs::path directory) {
  while (true) {
    const fs::path seeds_directory = directory / "graines";
    std::error_code error;
    if (!is_absent(seeds_directory) && fs::status(seeds_directory, error).type() == fs::file_type::not_found) {
      return {seeds_directory, "c'est un lien sans cible"};
    }
    const fs::path file = seeds_directory / (name + ".toml");
    if (!is_absent(file)) {
      return {file, blocker_of(file)};
    }
    fs::path parent = directory.parent_path();
    if (parent == directory) {
      return {};
    }
    directory = std::move(parent);
  }
}

std::vector<std::uint64_t> read_seed_set(const std::filesystem::path& file, ErrorList& error_list) {
  const std::optional<std::string> contents = read_bytes(file, error_list);
  if (!contents) {
    return {};
  }
  const std::optional<toml::table> table = parse_toml(*contents, error_list);
  if (!table) {
    return {};
  }
  Section root{*table, error_list};
  std::vector<std::uint64_t> seeds;
  if (const toml::node* const value = root.require(seeds_key)) {
    if (const toml::array* const list = value->as_array()) {
      seeds = read_list(root, *list);
    } else {
      root.reject(seeds_key, "doit être une liste de graines, comme [1, 2, 3]");
    }
  }
  root.reject_unknown_keys();
  return seeds;
}

}  // namespace

std::vector<std::uint64_t> read_seeds(Section& header, const std::filesystem::path& path,
                                        std::vector<Error>& seed_set_errors) {
  const toml::node* const value = header.require(seeds_key);
  if (value == nullptr) {
    return {};
  }
  if (const toml::array* const list = value->as_array()) {
    return read_list(header, *list);
  }
  if (!value->is_string()) {
    header.reject(seeds_key,
                    "doit être une liste de graines, comme [1, 2, 3], ou le nom d'un jeu, comme "
                    "\"reference_20\"");
    return {};
  }
  const std::optional<std::string> name = header.file_name(seeds_key);
  if (!name) {
    return {};
  }
  const std::filesystem::path directory = directory_of(path);
  const Lookup seed_set = find_seed_set(*name, directory);
  if (seed_set.file.empty()) {
    header.reject(seeds_key, "jeu introuvable ; cherché sous le nom graines/" + *name +
                                     ".toml dans " + to_utf8(directory) +
                                     " et dans chacun de ses dossiers parents");
    return {};
  }
  if (!seed_set.blocker.empty()) {
    header.reject(seeds_key,
                    "le jeu le plus proche ne peut pas être lu, et aucun autre n'est "
                    "pris à sa place : " +
                        to_utf8(seed_set.file) + " (" + seed_set.blocker + ")");
    return {};
  }
  ErrorList error_list{seed_set.file};
  std::vector<std::uint64_t> seeds = read_seed_set(seed_set.file, error_list);
  error_list.append_to(seed_set_errors);
  return seeds;
}

}  // namespace alife::scenario
