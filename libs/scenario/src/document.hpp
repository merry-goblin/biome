// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include <toml++/toml.hpp>

#include "alife/scenario/lecture.hpp"

// Un fichier TOML : ses octets, sa table, et les fautes qu'on y trouve. Privé à la brique, comme
// section.hpp et graines.hpp : toml++ ne sort pas de ce dossier. Référence : « conception/08
// Références/TOML - lire un fichier avec tomlplusplus.md » (« fiche T »).

namespace alife::scenario {

/// Chemin en UTF-8, avec des « / » sur tous les systèmes. path::string() rendrait, sous Windows, la
/// page de codes du système.
[[nodiscard]] std::string en_utf8(const std::filesystem::path& chemin);

/// Texte lu dans un fichier, entre guillemets, à montrer dans un message d'une seule ligne : les
/// caractères de contrôle y sont écrits « \u000a », et la fin d'un long texte est coupée.
[[nodiscard]] std::string entre_guillemets(std::string_view contenu);

/// Pourquoi le système a refusé, en français. Sous Windows, error_code::message() n'est pas en
/// UTF-8.
[[nodiscard]] std::string refus_du_systeme(const std::error_code& erreur);

/// Les fautes d'un même fichier.
class Fautes {
 public:
  explicit Fautes(std::filesystem::path chemin);

  /// `cle` : son chemin entier, comme « monde.agitation ». `ligne` : voir Erreur::ligne.
  void noter(std::size_t ligne, std::string_view cle, std::string_view raison);

  /// Ajoute celles-ci à la fin de `liste`, par ligne croissante : toml++ parcourt une table par
  /// ordre alphabétique, et la lecture suit son propre ordre.
  void verser_dans(std::vector<Erreur>& liste) const;

 private:
  std::filesystem::path fichier_;
  std::vector<Erreur> liste_{};
};

/// Tout le contenu du fichier. Vide, et une faute notée, s'il est absent, illisible, ou si ce n'est
/// pas un fichier.
[[nodiscard]] std::optional<std::string> lire_octets(const std::filesystem::path& fichier,
                                                     Fautes& fautes);

/// La table que décrit ce texte. Vide, et une faute notée, s'il est mal formé.
[[nodiscard]] std::optional<toml::table> analyser_toml(std::string_view contenu, Fautes& fautes);

}  // namespace alife::scenario
