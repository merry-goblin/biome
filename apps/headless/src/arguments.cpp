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

constexpr std::size_t threads_max = 256;

[[noreturn]] void refuser(const std::string& raison_du_refus) {
  throw DemandeRefusee(raison_du_refus + "\nMode d'emploi : biome-headless --aide");
}

std::size_t lire_threads(std::string_view option, std::string_view mot) {
  std::size_t nombre = 0;
  const char* const fin = mot.data() + mot.size();
  const auto [arret, erreur] = std::from_chars(mot.data(), fin, nombre);
  if (erreur != std::errc{} || arret != fin || nombre < 1 || nombre > threads_max) {
    refuser(std::string{option} + " attend un nombre entier de 1 à " + std::to_string(threads_max) +
            " (lu : " + citer(mot) + ")");
  }
  return nombre;
}

/// Lit les mots qui suivent « run », dans l'ordre.
class Lecteur {
 public:
  explicit Lecteur(std::span<const char* const> mots) : reste_{mots} {}

  Demande lire() {
    while (!reste_.empty()) {
      const std::string_view mot = prendre();
      if (mot == "--sortie") {
        noter(mot, sortie_, valeur_de(mot, "un dossier"));
      } else if (mot == "--threads") {
        noter(mot, threads_, valeur_de(mot, "un nombre"));
      } else if (mot == "--threads-par-graine") {
        noter(mot, threads_par_graine_, valeur_de(mot, "un nombre"));
      } else if (mot == "--remplacer") {
        noter(mot, remplacer_, mot);
      } else if (mot.starts_with("-")) {
        refuser("option inconnue : " + citer(mot) +
                " ; possibles : --sortie <dossier>, --remplacer, --threads <N> ou "
                "--threads-par-graine <M>");
      } else if (scenario_) {
        refuser("un seul scénario à la fois : " + citer(*scenario_) + ", puis " + citer(mot));
      } else {
        scenario_ = mot;
      }
    }
    return demande();
  }

 private:
  std::string_view prendre() {
    const std::string_view mot = reste_.front();
    reste_ = reste_.subspan(1);
    return mot;
  }

  /// Le mot qui suit cette option. Une autre option à sa place : la valeur a été oubliée.
  std::string_view valeur_de(std::string_view option, const char* attendu) {
    if (reste_.empty() || std::string_view{reste_.front()}.starts_with("--")) {
      refuser(std::string{option} + " attend " + attendu + ", juste après");
    }
    return prendre();
  }

  static void noter(std::string_view option, std::optional<std::string_view>& place,
                    std::string_view mot) {
    if (place) {
      refuser(std::string{option} + " est écrit deux fois");
    }
    place = mot;
  }

  [[nodiscard]] Demande demande() const {
    if (!scenario_ || scenario_->empty()) {
      refuser("il manque le scénario : biome-headless run <scénario.toml>");
    }
    Demande lue;
    lue.scenario = *scenario_;
    if (sortie_) {
      if (sortie_->empty()) {
        refuser("--sortie attend un dossier, et son nom est vide");
      }
      lue.sortie = *sortie_;
    }
    lue.remplacer = remplacer_.has_value();
    // 0 : le système ne sait pas combien il a de processeurs.
    lue.graines_a_la_fois =
        threads_ ? lire_threads("--threads", *threads_)
                 : std::clamp<std::size_t>(std::thread::hardware_concurrency(), 1, threads_max);
    if (threads_par_graine_) {
      lue.threads_par_graine = lire_threads("--threads-par-graine", *threads_par_graine_);
    }
    return lue;
  }

  std::span<const char* const> reste_;
  std::optional<std::string_view> scenario_{};
  std::optional<std::string_view> sortie_{};
  std::optional<std::string_view> remplacer_{};
  std::optional<std::string_view> threads_{};
  std::optional<std::string_view> threads_par_graine_{};
};

}  // namespace

Demande lire_arguments(std::span<const char* const> arguments) {
  if (arguments.empty()) {
    refuser("rien à faire : il manque « run <scénario.toml> »");
  }
  const std::string_view verbe = arguments.front();
  if (verbe == "--aide") {
    if (arguments.size() > 1) {
      refuser("--aide s'emploie seul");
    }
    Demande lue;
    lue.aide = true;
    return lue;
  }
  if (verbe != "run") {
    refuser("commande inconnue : " + citer(verbe) + " ; possibles : run ou --aide");
  }
  return Lecteur{arguments.subspan(1)}.lire();
}

std::string_view texte_d_aide() {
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
