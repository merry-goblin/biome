// SPDX-License-Identifier: MIT
#include "arguments.hpp"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>

#include "messages.hpp"

// Un argument ne se montre qu'une fois passé par std::filesystem::path : sous Windows, il est dans
// la page de codes du système, que path connaît, et non en UTF-8 (fiche « Programme en ligne de
// commande sous Linux et Windows », section 1).

namespace alife::headless {

namespace {

constexpr std::size_t max_threads = 256;

[[noreturn]] void reject(const std::string& rejection_reason) {
  throw RequestRejected(rejection_reason + "\nMode d'emploi : biome-headless --aide");
}

std::size_t read_threads(std::string_view option, std::string_view word) {
  std::size_t count = 0;
  const char* const end = word.data() + word.size();
  const auto [stop, error] = std::from_chars(word.data(), end, count);
  if (error != std::errc{} || stop != end || count < 1 || count > max_threads) {
    reject(std::string{option} + " attend un nombre entier de 1 à " + std::to_string(max_threads) +
            " (lu : " + quote(word) + ")");
  }
  return count;
}

/// Lit les mots qui suivent « run », dans l'ordre.
class Reader {
 public:
  explicit Reader(std::span<const char* const> words) : remaining_{words} {}

  Request read() {
    while (!remaining_.empty()) {
      const std::string_view word = take();
      if (word == "--sortie") {
        store(word, output_, value_of(word, "un dossier"));
      } else if (word == "--threads") {
        store(word, threads_, value_of(word, "un nombre"));
      } else if (word == "--threads-par-graine") {
        store(word, threads_per_seed_, value_of(word, "un nombre"));
      } else if (word == "--remplacer") {
        store(word, replace_, word);
      } else if (word.starts_with("-")) {
        reject("option inconnue : " + quote(word) +
                " ; possibles : --sortie <dossier>, --remplacer, --threads <N> ou "
                "--threads-par-graine <M>");
      } else if (scenario_) {
        reject("un seul scénario à la fois : " + quote(*scenario_) + ", puis " + quote(word));
      } else {
        scenario_ = word;
      }
    }
    return request();
  }

 private:
  std::string_view take() {
    const std::string_view word = remaining_.front();
    remaining_ = remaining_.subspan(1);
    return word;
  }

  /// Le mot qui suit cette option. Une autre option à sa place : la valeur a été oubliée.
  std::string_view value_of(std::string_view option, const char* expected) {
    if (remaining_.empty() || std::string_view{remaining_.front()}.starts_with("--")) {
      reject(std::string{option} + " attend " + expected + ", juste après");
    }
    return take();
  }

  static void store(std::string_view option, std::optional<std::string_view>& slot,
                    std::string_view word) {
    if (slot) {
      reject(std::string{option} + " est écrit deux fois");
    }
    slot = word;
  }

  [[nodiscard]] Request request() const {
    if (!scenario_ || scenario_->empty()) {
      reject("il manque le scénario : biome-headless run <scénario.toml>");
    }
    Request parsed;
    parsed.scenario = *scenario_;
    if (output_) {
      if (output_->empty()) {
        reject("--sortie attend un dossier, et son nom est vide");
      }
      parsed.output = *output_;
    }
    parsed.replace = replace_.has_value();
    // 0 : le système ne sait pas combien il a de processeurs.
    parsed.parallel_seeds =
        threads_ ? read_threads("--threads", *threads_)
                 : std::clamp<std::size_t>(std::thread::hardware_concurrency(), 1, max_threads);
    if (threads_per_seed_) {
      parsed.threads_per_seed = read_threads("--threads-par-graine", *threads_per_seed_);
    }
    return parsed;
  }

  std::span<const char* const> remaining_;
  std::optional<std::string_view> scenario_{};
  std::optional<std::string_view> output_{};
  std::optional<std::string_view> replace_{};
  std::optional<std::string_view> threads_{};
  std::optional<std::string_view> threads_per_seed_{};
};

}  // namespace

Request parse_arguments(std::span<const char* const> arguments) {
  if (arguments.empty()) {
    reject("rien à faire : il manque « run <scénario.toml> »");
  }
  const std::string_view verb = arguments.front();
  if (verb == "--aide") {
    if (arguments.size() > 1) {
      reject("--aide s'emploie seul");
    }
    Request parsed;
    parsed.help = true;
    return parsed;
  }
  if (verb != "run") {
    reject("commande inconnue : " + quote(verb) + " ; possibles : run ou --aide");
  }
  return Reader{arguments.subspan(1)}.read();
}

std::string_view help_text() {
  return R"(biome-headless : exécuter un scénario, et dire s'il réussit.

Emploi :
  biome-headless run <scénario.toml> [options]
  biome-headless --aide

Le scénario est simulé une fois par graine aléatoire, puis chacun de ses critères est jugé.
Pour en écrire un : scenarios/README.md.

Options :
  --sortie <dossier>        où écrire les résultats ; « runs », dans le dossier courant, par défaut
  --remplacer               remplacer le résultat précédent de ce scénario ; sans cette option, il
                            n'est jamais touché, et la commande est refusée
  --threads <N>             graines simulées à la fois, de 1 à 256 ; par défaut, le nombre de
                            processeurs
  --threads-par-graine <M>  threads de chaque simulation, de 1 à 256 ; 1 par défaut
Le nombre de threads ne change que la vitesse, jamais un résultat.

Résultats, dans <dossier>/<nom du scénario>/ :
  rapport.md                à lire : le verdict, critère par critère et graine par graine
  verdict.toml              la même chose, pour un programme
  <graine>/                 les mesures de cette graine, en CSV

Code de sortie :
  0  réussi : tous les critères sont remplis, et aucun événement n'est refusé par le monde
  1  échoué
  2  demande impossible : arguments, scénario mal écrit, dossier de résultats déjà occupé
  4  erreur en cours de route : disque plein, mémoire épuisée, défaut du programme

Exemple :
  biome-headless run scenarios/temoins/reussi.toml --sortie essais
)";
}

}  // namespace alife::headless
