// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <toml++/toml.hpp>

#include "document.hpp"

// Une section d'un fichier TOML, lue clé par clé. Chaque lecture note elle-même la faute de sa clé,
// avec sa ligne : qui lit un scénario n'écrit que ce qu'il attend. Demander une clé la fait aussi
// connaître ; à la fin, refuser_inconnues signale toutes les autres.

namespace alife::scenario {

/// Valeurs permises pour un réel, bornes comprises, et l'exigence en clair.
struct Domain {
  double minimum{};
  double maximum{};
  const char* requirement{};
};

/// De même pour un entier.
struct IntegerDomain {
  std::int64_t minimum{};
  std::int64_t maximum{};
  const char* requirement{};
};

/// « Plus grand que 0 » : à partir du plus petit réel qui le soit.
inline constexpr double just_above_zero = std::numeric_limits<double>::denorm_min();

inline constexpr Domain finite_number{std::numeric_limits<double>::lowest(),
                                     (std::numeric_limits<double>::max)(),
                                     "doit être un nombre fini"};
inline constexpr Domain zero_to_one{0.0, 1.0, "doit aller de 0 à 1"};
inline constexpr Domain allowed_duration{just_above_zero, 1e9,
                                       "doit être plus grand que 0, et 1 000 000 000 s au plus"};
inline constexpr Domain allowed_time{0.0, 1e9, "doit aller de 0 à 1 000 000 000 s"};

/// Un réel dans un message, sans exposant tant qu'il reste lisible ; toujours reconnaissable comme
/// un réel : « 20.0 ». Un float garde ses propres chiffres : 8,1 ne devient pas 8,100000381.
[[nodiscard]] std::string format_real(double number);
[[nodiscard]] std::string format_real(float number);

/// Une date ou une durée dans un message : « 0.01 s ».
[[nodiscard]] std::string format_seconds(std::int64_t microseconds);

/// Emploi : une lecture sans valeur par défaut concerne une clé obligatoire. Le résultat est vide
/// si la clé est refusée, ou absente sans valeur par défaut ; la faute est alors notée. Les clés
/// sont des textes constants du programme : cet objet n'en garde que des vues.
class Section {
 public:
  /// Le fichier entier. Ses clés n'ont pas de préfixe ; ce qui y manque se cite à la ligne 0.
  Section(const toml::table& root, ErrorList& error_list);

  /// Cette clé est permise, même si rien ne la lit.
  void mark_known(std::string_view key);

  /// Vrai si cette clé est écrite, juste ou non.
  [[nodiscard]] bool contains(std::string_view key);

  /// Ce qui est écrit pour cette clé, obligatoire ; nullptr si elle manque.
  [[nodiscard]] const toml::node* require(std::string_view key);

  [[nodiscard]] std::optional<double> real(std::string_view key, const Domain& domain,
                                           std::optional<double> default_value = std::nullopt);

  /// Une liste de deux réels. `forme` : son écriture, pour un message, comme « [x, y] ».
  [[nodiscard]] std::optional<std::array<double, 2>> pair(
      std::string_view key, const Domain& domain, const char* shape,
      std::optional<std::array<double, 2>> default_value = std::nullopt);

  [[nodiscard]] std::optional<std::int64_t> integer(std::string_view key,
                                                   const IntegerDomain& domain);

  /// Une durée ou une date écrite en secondes, rendue en microsecondes.
  [[nodiscard]] std::optional<std::int64_t> microseconds(
      std::string_view key, const Domain& domain,
      std::optional<std::int64_t> default_value = std::nullopt);

  /// Un nom de scénario ou de jeu de graines : il devient un nom de fichier.
  [[nodiscard]] std::optional<std::string> file_name(std::string_view key);

  /// Un texte parmi ceux-ci : son rang.
  [[nodiscard]] std::optional<std::size_t> choice(std::string_view key,
                                                 std::span<const std::string_view> choices,
                                                 std::optional<std::size_t> default_value = std::nullopt);

  /// La section [cle].
  [[nodiscard]] std::optional<Section> section(std::string_view key, bool is_required);

  /// Les blocs [[cle]], dans l'ordre du fichier.
  [[nodiscard]] std::vector<Section> blocks(std::string_view key, bool at_least_one);

  /// Note une faute sur une clé déjà lue. Une seule par clé : ne plus l'appeler si la lecture a
  /// déjà refusé la valeur.
  void reject(std::string_view key, std::string_view reason);

  /// De même, sur un élément de la liste qu'est cette clé.
  void reject_element(std::string_view key, std::size_t index, std::string_view reason);

  /// Une faute pour chaque clé que personne n'a demandée. `genre` : ce dont dépendent les clés
  /// permises, s'il y a lieu (« retirer_particule »).
  void reject_unknown_keys(std::string_view kind = {});

 private:
  Section(const toml::table& contents, std::string name, ErrorList& error_list);

  /// Ce qui est écrit pour cette clé, ou nullptr.
  const toml::node* find(std::string_view key);

  /// De même ; si elle manque, une faute est notée, sauf si elle est facultative.
  const toml::node* find(std::string_view key, bool is_optional);

  void add_error(std::size_t line, std::string_view key, std::string_view reason);
  void add_value_error(const toml::node& value, std::string_view key, std::string_view reason);

  /// Le réel écrit dans cette valeur, s'il est permis.
  std::optional<double> real_in(const toml::node& value, std::string_view key,
                                  const Domain& domain);

  const toml::table* table_;
  std::string prefix_{};
  std::size_t line_{0};  // de l'en-tête
  ErrorList* error_list_;
  std::vector<std::string_view> known_{};
};

}  // namespace alife::scenario
