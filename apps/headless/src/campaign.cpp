// SPDX-License-Identifier: MIT
#include "campaign.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <set>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include "alife/metrics/events.hpp"
#include "alife/metrics/export.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "files.hpp"
#include "messages.hpp"

namespace alife::headless {

namespace {

namespace fs = std::filesystem;

/// Un fichier de mesures, tel qu'il vient d'être écrit.
struct WrittenFile {
  fs::path path;
  std::uintmax_t bytes{};
};

[[noreturn]] void report_change(const std::string& change, const fs::path& directory) {
  throw DirectoryChanged(
      "le dossier provisoire a été supprimé ou modifié pendant le calcul : " + change +
      "\nRien n'est publié, et rien n'est effacé : " + quote(directory) +
      " est peut-être maintenant à une autre exécution ; si aucune n'est en cours, " +
      (inspect(directory).presence == Presence::Nothing
           ? std::string{}
           : std::string{unchecked_advice} + ", puis ") +
      "recommencer");
}

/// Écrit les mesures d'une graine dans `dossier`/<graine>, et retient ce qui est écrit.
std::vector<WrittenFile> export_seed(const metrics::Registry& registry,
                                             const fs::path& directory, std::uint64_t seed) {
  // Créer soi-même ce dossier : metrics recréerait le dossier provisoire s'il a disparu, et ne dit
  // pas si une autre exécution vient de commencer la même graine.
  const fs::path own_directory = directory / std::to_string(seed);
  std::error_code cause;
  if (!fs::create_directory(own_directory, cause)) {
    if (inspect(directory).presence == Presence::Nothing) {
      report_change("il n'y est plus", directory);
    }
    if (!cause) {
      report_change(quote(own_directory) + " existait déjà", directory);
    }
    throw fs::filesystem_error{"création", own_directory, cause};
  }
  metrics::export_csv(registry, own_directory);
  std::vector<WrittenFile> written_files;
  const auto add_file = [&](const std::string& name) {
    std::error_code error;
    const fs::path path = own_directory / name;
    written_files.push_back({path, size(path, error)});
    if (error) {
      throw fs::filesystem_error{"taille", path, error};
    }
  };
  for (const metrics::Series& series : registry.series_list()) {
    add_file("serie_" + series.definition().name + ".csv");
  }
  for (const metrics::EventLog& events : registry.event_logs()) {
    add_file("evenements_" + events.definition().name + ".csv");
  }
  add_file("schema.csv");
  return written_files;
}

/// Ce qui n'est plus comme cette exécution l'a laissé ; vide si tout y est, et rien de trop.
std::string find_change(const std::vector<std::vector<WrittenFile>>& written_files,
                                   const scenario::Scenario& scenario, const fs::path& directory) {
  for (const std::vector<WrittenFile>& seed : written_files) {
    for (const WrittenFile& file : seed) {
      std::error_code error;
      if (size(file.path, error) != file.bytes || error) {
        return quote(file.path) + (!error ? " a changé de taille"
                                        : error == std::errc::no_such_file_or_directory
                                            ? " n'y est plus"
                                            : " : " + reason(error));
      }
    }
  }
  std::set<fs::path> expected_names;
  for (const std::uint64_t seed : scenario.seeds) {
    expected_names.insert(std::to_string(seed));
  }
  const Inventory inventory = take_inventory(directory);
  for (const fs::path& path : inventory.seeds) {
    if (!expected_names.contains(path.filename())) {
      return quote(path) + " n'est pas de cette exécution";
    }
  }
  for (const fs::path& path : inventory.files) {
    if (path.parent_path() == directory) {
      return quote(path) + " n'est pas de cette exécution";
    }
  }
  return {};
}

}  // namespace

std::vector<scenario::SeedResult> run_all_seeds(const scenario::Scenario& scenario,
                                                          const std::filesystem::path& directory,
                                                          std::size_t parallel_seeds,
                                                          std::size_t threads_per_seed) {
  const std::size_t count = scenario.seeds.size();
  // Une case par graine : deux threads n'écrivent jamais dans la même.
  std::vector<scenario::SeedResult> results(count);
  std::vector<std::vector<WrittenFile>> written_files(count);
  std::vector<std::exception_ptr> errors(count);
  std::atomic<std::size_t> next{0};
  std::atomic<bool> stop{false};

  // Chaque ouvrier prend la prochaine graine, dans l'ordre. Prise, elle est toujours simulée : la
  // première en erreur est donc la même, quel que soit le nombre d'ouvriers.
  const auto work = [&] {
    while (!stop) {
      const std::size_t index = next.fetch_add(1);
      if (index >= count) {
        return;
      }
      try {
        // Libéré à chaque tour : la mémoire ne croît pas avec le nombre de graines.
        metrics::Registry registry;
        results[index] =
            run_seed(scenario, scenario.seeds[index], threads_per_seed, registry);
        written_files[index] = export_seed(registry, directory, scenario.seeds[index]);
      } catch (...) {
        // Une exception qui sortirait d'un thread arrêterait le programme.
        errors[index] = std::current_exception();
        stop = true;
      }
    }
  };

  std::string failure;
  {
    // Le thread appelant travaille aussi. Tous les autres sont attendus à la fin de ce bloc.
    std::vector<std::jthread> workers;
    try {
      for (std::size_t index = 1; index < std::min(parallel_seeds, count); ++index) {
        workers.emplace_back(work);
      }
    } catch (const std::exception& cause) {
      stop = true;
      failure = "impossible de créer un thread de plus (" + explain(cause) +
              ") ; en demander moins avec --threads";
    }
    work();
  }

  const auto faulty =
      std::ranges::find_if(errors, [](const auto& item) { return item != nullptr; });
  if (faulty != errors.end()) {
    const auto index = static_cast<std::size_t>(faulty - errors.begin());
    try {
      std::rethrow_exception(*faulty);
    } catch (const DirectoryChanged&) {
      throw;
    } catch (const std::exception& error) {
      failure = explain(error);
    }
    failure = "graine " + std::to_string(scenario.seeds[index]) + " : " + failure;
  }
  const std::string change = find_change(written_files, scenario, directory);
  if (!change.empty()) {
    report_change(change + (failure.empty() ? "" : "\n" + failure), directory);
  }
  if (!failure.empty()) {
    throw std::runtime_error(failure);
  }
  return results;
}

}  // namespace alife::headless
