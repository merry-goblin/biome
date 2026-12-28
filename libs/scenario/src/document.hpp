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

#include "alife/scenario/parsing.hpp"

// Un fichier TOML : ses octets, sa table, et les fautes qu'on y trouve. Privé à la brique, comme
// section.hpp et graines.hpp : toml++ ne sort pas de ce dossier. Référence : « conception/08
// Références/TOML - lire un fichier avec tomlplusplus.md » (« fiche T »).

namespace alife::scenario {

/// Chemin en UTF-8, avec des « / » sur tous les systèmes. path::string() rendrait, sous Windows, la
/// page de codes du système.
[[nodiscard]] std::string to_utf8(const std::filesystem::path& path);

/// Texte lu dans un fichier, entre guillemets, à montrer dans un message d'une seule ligne : les
/// caractères de contrôle y sont écrits « \u000a », et la fin d'un long texte est coupée.
[[nodiscard]] std::string in_quotes(std::string_view contents);

/// Pourquoi le système a refusé, en français. Sous Windows, error_code::message() n'est pas en
/// UTF-8.
[[nodiscard]] std::string os_error_text(const std::error_code& error);

/// Les fautes d'un même fichier.
class ErrorList {
 public:
  explicit ErrorList(std::filesystem::path path);

  /// `cle` : son chemin entier, comme « monde.agitation ». `ligne` : voir Erreur::ligne.
  void add_error(std::size_t line, std::string_view key, std::string_view reason);

  /// Ajoute celles-ci à la fin de `liste`, par ligne croissante : toml++ parcourt une table par
  /// ordre alphabétique, et la lecture suit son propre ordre.
  void append_to(std::vector<Error>& list) const;

 private:
  std::filesystem::path file_;
  std::vector<Error> list_{};
};

/// Tout le contenu du fichier. Vide, et une faute notée, s'il est absent, illisible, ou si ce n'est
/// pas un fichier.
[[nodiscard]] std::optional<std::string> read_bytes(const std::filesystem::path& file,
                                                    ErrorList& error_list);

/// La table que décrit ce texte. Vide, et une faute notée, s'il est mal formé.
[[nodiscard]] std::optional<toml::table> parse_toml(std::string_view contents,
                                                    ErrorList& error_list);

}  // namespace alife::scenario
