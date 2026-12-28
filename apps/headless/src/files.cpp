// SPDX-License-Identifier: MIT
#include "files.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <vector>

#include "messages.hpp"

// Raisons de ces précautions : fiche « conception/08 Références/Programme en ligne de commande sous
// Linux et Windows.md », section 6. Un dossier est toujours lu en entier avant d'agir : sous
// Windows, un parcours encore ouvert empêche de le renommer.

namespace alife::headless {

namespace {

namespace fs = std::filesystem;
using namespace std::chrono_literals;

// --- Nouveaux essais ----------------------------------------------------------------------------

enum class Attempt : std::uint8_t { Succeeded, Retry, Hopeless };

/// Fait cette opération, et la refait tant qu'elle est à refaire, pendant trois secondes au plus.
/// Les pauses laissent la main au programme qui tient le fichier.
template <class Operation>
void retry(const Operation& operation) {
  constexpr std::chrono::milliseconds patience = 3s;
  constexpr std::chrono::milliseconds max_wait = 100ms;
  const auto deadline = std::chrono::steady_clock::now() + patience;
  std::chrono::milliseconds wait = 10ms;
  while (operation() == Attempt::Retry && std::chrono::steady_clock::now() + wait < deadline) {
    std::this_thread::sleep_for(wait);
    wait = std::min(2 * wait, max_wait);
  }
}

// --- Noms que ce programme écrit ----------------------------------------------------------------

/// Le nom, s'il est en ASCII ; vide sinon, car ce programme n'en écrit pas d'autres. Sans passer
/// par une conversion, qui lèverait une erreur pour certains noms de Windows.
std::string ascii_name(const fs::path& path) {
  const fs::path alone = path.filename();
  std::string name;
  for (const auto character : alone.native()) {
    if (character < 0x20 || character > 0x7E) {
      return {};
    }
    name += static_cast<char>(character);
  }
  return name;
}

/// Un nombre de 0 à 2^63 - 1, écrit comme le fait std::to_string : « 5 », pas « 05 ».
bool is_seed_name(const std::string& name) {
  std::int64_t seed = -1;
  const auto [stop, error] = std::from_chars(name.data(), name.data() + name.size(), seed);
  return error == std::errc{} && seed >= 0 && std::to_string(seed) == name;
}

/// Ce que metrics::export_csv écrit pour une graine : « schema.csv », d'abord sous un nom
/// provisoire, « serie_<nom>.csv » et « evenements_<nom>.csv », où <nom> est un nom simple de
/// metrics. Plus étroit que « serie_*.csv » : « serie_particules - Copie.csv » est à l'utilisateur.
bool is_csv_name(std::string_view name) {
  constexpr std::string_view extension = ".csv";
  if (name == "schema.csv" || name == "schema.csv.tmp") {
    return true;
  }
  if (!name.ends_with(extension)) {
    return false;
  }
  name.remove_suffix(extension.size());
  for (const std::string_view start : {"serie_", "evenements_"}) {
    if (name.starts_with(start)) {
      name.remove_prefix(start.size());
      return !name.empty() && std::ranges::all_of(name, [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
      });
    }
  }
  return false;
}

// --- Inventaire ---------------------------------------------------------------------------------

void note_failure(Inventory& inventory, const fs::path& location, const std::error_code& cause) {
  if (!inventory.error) {
    inventory.unreadable = location;
    inventory.error = cause;
  }
}

/// Range chaque élément de ce dossier par `sort_entry(path, kind)`. Un élément qui disparaît
/// entre-temps n'y est plus ; les liens ne sont pas suivis, ce qu'ils désignent est ailleurs.
template <class SortEntry>
void sort_entries(Inventory& inventory, const fs::path& directory, const SortEntry& sort_entry) {
  std::vector<fs::directory_entry> entries;
  try {
    for (const fs::directory_entry& entry : fs::directory_iterator{directory}) {
      entries.push_back(entry);
    }
  } catch (const fs::filesystem_error& cause) {
    note_failure(inventory, directory, cause.code());
    return;
  }
  for (const fs::directory_entry& entry : entries) {
    std::error_code cause;
    const fs::file_type kind = entry.symlink_status(cause).type();
    if (kind == fs::file_type::none) {
      note_failure(inventory, entry.path(), cause);
    } else if (kind != fs::file_type::not_found) {
      sort_entry(entry.path(), kind);
    }
  }
}

}  // namespace

Inspection inspect(const std::filesystem::path& path) {
  std::error_code cause;
  switch (fs::symlink_status(path, cause).type()) {
    case fs::file_type::not_found:
      return {.presence = Presence::Nothing};
    case fs::file_type::none:
      return {.presence = Presence::Unknown, .error = cause};
    default:
      return {.presence = Presence::Something};
  }
}

bool Inventory::complete() const {
  return !files.empty() && ascii_name(files.front()) == "verdict.toml";
}

Inventory take_inventory(const std::filesystem::path& directory) {
  Inventory inventory;
  std::error_code cause;
  const fs::file_type kind = fs::symlink_status(directory, cause).type();
  if (kind == fs::file_type::none) {
    note_failure(inventory, directory, cause);
    return inventory;
  }
  if (kind != fs::file_type::directory) {
    if (kind != fs::file_type::not_found) {
      inventory.foreign_entries.push_back(directory);
    }
    return inventory;
  }
  sort_entries(inventory, directory, [&](const fs::path& path, fs::file_type type) {
    const std::string name = ascii_name(path);
    if (type == fs::file_type::regular && name == "verdict.toml") {
      inventory.files.insert(inventory.files.begin(), path);
    } else if (type == fs::file_type::regular && name == "rapport.md") {
      inventory.files.push_back(path);
    } else if (type == fs::file_type::directory && is_seed_name(name)) {
      inventory.seeds.push_back(path);
    } else {
      inventory.foreign_entries.push_back(path);
    }
  });
  for (const fs::path& seed : inventory.seeds) {
    sort_entries(inventory, seed, [&](const fs::path& path, fs::file_type type) {
      const bool is_ours = type == fs::file_type::regular && is_csv_name(ascii_name(path));
      (is_ours ? inventory.files : inventory.foreign_entries).push_back(path);
    });
  }
  return inventory;
}

// --- Renommer, effacer, mesurer -----------------------------------------------------------------

void rename_with_retry(const std::filesystem::path& from, const std::filesystem::path& to,
                       std::error_code& error) {
  retry([&] {
    // Un dossier vide serait remplacé sans bruit par Linux ; et sous Windows, un nom pris et un
    // fichier tenu donnent parfois la même erreur. Seul le nom dit s'il faut insister.
    const Inspection target = inspect(to);
    if (target.presence == Presence::Something) {
      error = std::make_error_code(std::errc::file_exists);
      return Attempt::Hopeless;
    }
    if (target.presence == Presence::Unknown) {
      error = target.error;
      return Attempt::Retry;
    }
    fs::rename(from, to, error);
    if (!error) {
      return Attempt::Succeeded;
    }
    return inspect(from).presence == Presence::Nothing ? Attempt::Hopeless : Attempt::Retry;
  });
}

void erase(const std::filesystem::path& directory, std::error_code& error) {
  retry([&] {
    const Inventory inventory = take_inventory(directory);
    error = inventory.error;
    // Ne jamais vérifier après coup que le nom est libre : une autre exécution peut déjà l'avoir
    // repris, et c'est son dossier qu'un nouvel essai effacerait.
    const auto remove = [&](const fs::path& path) {
      std::error_code cause;
      fs::remove(path, cause);  // un fichier, ou un dossier vide ; rien d'autre
      if (cause && !error) {
        error = cause;
      }
    };
    std::ranges::for_each(inventory.files, remove);
    for (const fs::path& seed : inventory.seeds) {
      if (std::ranges::none_of(inventory.foreign_entries, [&](const fs::path& foreign) {
            return foreign.parent_path() == seed;
          })) {
        remove(seed);
      }
    }
    if (error) {
      return Attempt::Retry;
    }
    if (!inventory.foreign_entries.empty()) {
      error = std::make_error_code(std::errc::directory_not_empty);
      return Attempt::Hopeless;
    }
    remove(directory);
    return error ? Attempt::Retry : Attempt::Succeeded;
  });
}

std::uintmax_t size(const std::filesystem::path& file, std::error_code& error) {
  std::uintmax_t bytes = 0;
  retry([&] {
    bytes = fs::file_size(file, error);
    if (!error) {
      return Attempt::Succeeded;
    }
    return inspect(file).presence == Presence::Nothing ? Attempt::Hopeless : Attempt::Retry;
  });
  return error ? 0 : bytes;
}

std::string advice_for(const std::filesystem::path& directory) {
  const Inventory inventory = take_inventory(directory);
  std::string removal_advice = "supprimer " + quote(directory);
  if (!inventory.foreign_entries.empty()) {
    const fs::path& foreign = inventory.foreign_entries.front();
    if (foreign == directory) {
      return "ranger ailleurs " + quote(directory) + ", que ce programme n'a pas écrit";
    }
    return "ranger ailleurs " + quote(foreign) +
           ", que ce programme n'a pas écrit, et tout ce qui est à garder, puis " + removal_advice;
  }
  if (inventory.error) {
    return "regarder ce que contient " + quote(inventory.unreadable) +
           ", que ce programme n'a pas pu lire (" + reason(inventory.error) + "), puis " +
           removal_advice;
  }
  return removal_advice;
}

}  // namespace alife::headless
