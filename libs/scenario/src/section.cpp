// SPDX-License-Identifier: MIT
#include "section.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

#include "document.hpp"

// Types : `1` convient là où un réel est attendu, jamais `1.0` pour un entier, ni `true` pour un
// nombre. D'où value_exact partout : value convertirait en silence (fiche T, section 4).

namespace alife::scenario {

namespace {

// --- Textes des messages ------------------------------------------------------------------------

/// Ce qui est écrit dans le fichier, tel qu'on le reconnaît : « "8" », « 20.0 », « true ».
std::string describe(const toml::node& value) {
  if (const auto word = value.value_exact<std::string>()) {
    return in_quotes(*word);
  }
  if (const auto number = value.value_exact<std::int64_t>()) {
    return std::to_string(*number);
  }
  if (const auto number = value.value_exact<double>()) {
    return format_real(*number);
  }
  if (const auto answer = value.value_exact<bool>()) {
    return *answer ? "true" : "false";
  }
  if (const toml::array* const list = value.as_array()) {
    return list->empty() ? "une liste vide"
                         : "une liste de longueur " + std::to_string(list->size());
  }
  return value.is_table() ? "une section" : "une date de calendrier";
}

/// « a, b ou c ».
std::string join_choices(std::span<const std::string_view> words) {
  std::string list;
  for (std::size_t index = 0; index < words.size(); ++index) {
    if (index > 0) {
      list += index + 1 == words.size() ? " ou " : ", ";
    }
    list += words[index];
  }
  return list;
}

/// Une clé telle qu'elle s'écrit : sans guillemets si elle peut s'en passer (TOML 1.0).
std::string format_key(std::string_view key) {
  const bool simple = !key.empty() && std::ranges::all_of(key, [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
           c == '-';
  });
  return simple ? std::string{key} : in_quotes(key);
}

/// Le texte le plus court qui redonne ce nombre.
template <class Real>
std::string format_shortest(Real number) {
  constexpr auto min_without_exponent = static_cast<Real>(1e-6);
  constexpr auto max_without_exponent = static_cast<Real>(1e15);
  const Real magnitude = std::abs(number);
  const bool without_exponent = magnitude == Real{0} || (magnitude >= min_without_exponent &&
                                                         magnitude < max_without_exponent);
  std::array<char, 32> digits{};  // assez : 25 caractères au plus, « -0.0000012… »
  const auto written =
      std::to_chars(digits.data(), digits.data() + digits.size(), number,
                    without_exponent ? std::chars_format::fixed : std::chars_format::scientific);
  std::string result{digits.data(), written.ptr};
  if (without_exponent && result.find('.') == std::string::npos) {
    result += ".0";
  }
  return result;
}

// --- Règles -------------------------------------------------------------------------------------

/// Le `double` de ce nombre, écrit avec ou sans point ; un entier trop long pour un `double` est
/// arrondi au plus proche.
std::optional<double> number_in(const toml::node& value) {
  if (const auto number = value.value_exact<std::int64_t>()) {
    return static_cast<double>(*number);
  }
  return value.value_exact<double>();
}

/// Noms que Windows donne à des périphériques, quelle que soit l'extension (fiche « Écrire des
/// fichiers avec la bibliothèque standard », section 2).
bool reserved_by_windows(std::string_view name) {
  if (name == "con" || name == "prn" || name == "aux" || name == "nul") {
    return true;
  }
  return name.size() == 4 && (name.starts_with("com") || name.starts_with("lpt")) &&
         name[3] >= '1' && name[3] <= '9';
}

bool is_well_formed_name(std::string_view name) {
  constexpr std::size_t max_length = 64;
  const auto is_letter = [](char c) { return c >= 'a' && c <= 'z'; };
  return !name.empty() && name.size() <= max_length && is_letter(name.front()) &&
         std::ranges::all_of(
             name, [&](char c) { return is_letter(c) || (c >= '0' && c <= '9') || c == '_'; });
}

}  // namespace

std::string format_real(double number) {
  return format_shortest(number);
}

std::string format_real(float number) {
  return format_shortest(number);
}

std::string format_seconds(std::int64_t microseconds) {
  std::string number = format_real(static_cast<double>(microseconds) / 1e6);
  if (number.ends_with(".0")) {
    number.resize(number.size() - 2);
  }
  return number + " s";
}

// --- Section ------------------------------------------------------------------------------------

Section::Section(const toml::table& root, ErrorList& error_list)
    : table_{&root}, error_list_{&error_list} {}

Section::Section(const toml::table& contents, std::string name, ErrorList& error_list)
    : table_{&contents},
      prefix_{std::move(name) + "."},
      line_{contents.source().begin.line},
      error_list_{&error_list} {}

void Section::mark_known(std::string_view key) {
  if (std::ranges::find(known_, key) == known_.end()) {
    known_.push_back(key);
  }
}

const toml::node* Section::find(std::string_view key) {
  mark_known(key);
  return table_->get(key);
}

const toml::node* Section::find(std::string_view key, bool is_optional) {
  const toml::node* const value = find(key);
  if (value == nullptr && !is_optional) {
    add_error(line_, key, "manque ; cette clé est obligatoire");
  }
  return value;
}

bool Section::contains(std::string_view key) {
  return find(key) != nullptr;
}

const toml::node* Section::require(std::string_view key) {
  return find(key, false);
}

void Section::add_error(std::size_t line, std::string_view key, std::string_view reason) {
  error_list_->add_error(line, prefix_ + format_key(key), reason);
}

void Section::add_value_error(const toml::node& value, std::string_view key,
                              std::string_view reason) {
  add_error(value.source().begin.line, key,
            std::string{reason} + " (lu : " + describe(value) + ")");
}

void Section::reject(std::string_view key, std::string_view reason) {
  if (const toml::node* const value = table_->get(key)) {
    add_value_error(*value, key, reason);
  }
}

void Section::reject_element(std::string_view key, std::size_t index, std::string_view reason) {
  const toml::array* const list = table_->get_as<toml::array>(key);
  if (list != nullptr && index < list->size()) {
    add_value_error((*list)[index], key, reason);
  }
}

void Section::reject_unknown_keys(std::string_view kind) {
  for (const auto& element : *table_) {
    const toml::key& key = element.first;
    if (std::ranges::find(known_, key.str()) == known_.end()) {
      add_error(key.source().begin.line, key.str(),
                "clé inconnue ; possibles" +
                    (kind.empty() ? std::string{} : " pour " + std::string{kind}) + " : " +
                    join_choices(known_));
    }
  }
}

// --- Valeurs ------------------------------------------------------------------------------------

std::optional<double> Section::real_in(const toml::node& value, std::string_view key,
                                       const Domain& domain) {
  const std::optional<double> number = number_in(value);
  if (!number) {
    add_value_error(value, key, "doit être un nombre");
    return std::nullopt;
  }
  // Un NaN n'est dans aucun domaine : toute comparaison avec lui est fausse.
  if (*number >= domain.minimum && *number <= domain.maximum) {
    return number;
  }
  add_value_error(value, key, domain.requirement);
  return std::nullopt;
}

std::optional<double> Section::real(std::string_view key, const Domain& domain,
                                    std::optional<double> default_value) {
  const toml::node* const value = find(key, default_value.has_value());
  return value == nullptr ? default_value : real_in(*value, key, domain);
}

std::optional<std::array<double, 2>> Section::pair(
    std::string_view key, const Domain& domain, const char* shape,
    std::optional<std::array<double, 2>> default_value) {
  const toml::node* const value = find(key, default_value.has_value());
  if (value == nullptr) {
    return default_value;
  }
  const toml::array* const list = value->as_array();
  if (list == nullptr || list->size() != 2) {
    add_value_error(*value, key, std::string{"doit être une liste de deux nombres, "} + shape);
    return std::nullopt;
  }
  const std::optional<double> first = real_in((*list)[0], key, domain);
  if (!first) {
    return std::nullopt;  // une seule faute par clé
  }
  const std::optional<double> second = real_in((*list)[1], key, domain);
  if (!second) {
    return std::nullopt;
  }
  return std::array{*first, *second};
}

std::optional<std::int64_t> Section::integer(std::string_view key, const IntegerDomain& domain) {
  const toml::node* const value = find(key, false);
  if (value == nullptr) {
    return std::nullopt;
  }
  const std::optional<std::int64_t> number = value->value_exact<std::int64_t>();
  if (!number) {
    add_value_error(*value, key, "doit être un nombre entier, écrit sans point");
    return std::nullopt;
  }
  if (*number < domain.minimum || *number > domain.maximum) {
    add_value_error(*value, key, domain.requirement);
    return std::nullopt;
  }
  return number;
}

std::optional<std::int64_t> Section::microseconds(std::string_view key, const Domain& domain,
                                                  std::optional<std::int64_t> default_value) {
  const toml::node* const value = find(key, default_value.has_value());
  if (value == nullptr) {
    return default_value;
  }
  const std::optional<double> seconds = real_in(*value, key, domain);
  if (!seconds) {
    return std::nullopt;
  }
  // Arrondir, puis vérifier. Tronquer serait faux : 0,000249 * 1e6 donne 248,99999999999997.
  // Jusqu'à 10^15 microsecondes, l'erreur du produit reste sous le quart de microseconde, et la
  // division redonne le double le plus proche du nombre écrit.
  const auto number = static_cast<std::int64_t>(std::llround(*seconds * 1e6));
  if (static_cast<double>(number) / 1e6 != *seconds) {
    add_value_error(*value, key,
                    "doit être un nombre entier de microsecondes, donc six décimales au plus");
    return std::nullopt;
  }
  return number;
}

std::optional<std::string> Section::file_name(std::string_view key) {
  const toml::node* const value = find(key, false);
  if (value == nullptr) {
    return std::nullopt;
  }
  std::optional<std::string> name = value->value_exact<std::string>();
  if (!name || !is_well_formed_name(*name)) {
    add_value_error(*value, key,
                    "doit être un nom entre guillemets : une lettre minuscule, puis des minuscules "
                    "sans accent, des chiffres ou « _ », 64 caractères au plus");
    return std::nullopt;
  }
  if (reserved_by_windows(*name)) {
    add_value_error(*value, key, "est un nom réservé par Windows ; en choisir un autre");
    return std::nullopt;
  }
  return name;
}

std::optional<std::size_t> Section::choice(std::string_view key,
                                           std::span<const std::string_view> choices,
                                           std::optional<std::size_t> default_value) {
  const toml::node* const value = find(key, default_value.has_value());
  if (value == nullptr) {
    return default_value;
  }
  if (const std::optional<std::string> word = value->value_exact<std::string>()) {
    const auto found = std::ranges::find(choices, *word);
    if (found != choices.end()) {
      return static_cast<std::size_t>(found - choices.begin());
    }
  }
  add_value_error(*value, key, "valeur inconnue ; possibles : " + join_choices(choices));
  return std::nullopt;
}

// --- Sections et blocs --------------------------------------------------------------------------

std::optional<Section> Section::section(std::string_view key, bool is_required) {
  const toml::node* const value = find(key);
  if (value == nullptr) {
    if (is_required) {
      add_error(line_, key, "la section [" + std::string{key} + "] manque ; elle est obligatoire");
    }
    return std::nullopt;
  }
  const toml::table* const contents = value->as_table();
  if (contents == nullptr) {
    add_value_error(*value, key,
                    "doit être une section, qui commence par une ligne [" + std::string{key} + "]");
    return std::nullopt;
  }
  return Section{*contents, prefix_ + std::string{key}, *error_list_};
}

std::vector<Section> Section::blocks(std::string_view key, bool at_least_one) {
  const std::string header = "[[" + std::string{key} + "]]";
  std::vector<Section> list;
  const toml::node* const value = find(key);
  const toml::array* const elements = value == nullptr ? nullptr : value->as_array();
  if (value != nullptr && elements == nullptr) {
    add_value_error(*value, key, "chaque bloc commence par une ligne " + header);
    return list;
  }
  if (elements == nullptr || elements->empty()) {
    if (at_least_one) {
      add_error(0, key, "il faut au moins un bloc " + header);
    }
    return list;
  }
  bool rejected = false;
  for (const toml::node& element : *elements) {
    if (const toml::table* const contents = element.as_table()) {
      list.push_back(Section{*contents, prefix_ + std::string{key}, *error_list_});
    } else if (!rejected) {
      rejected = true;  // une seule faute par clé
      add_value_error(element, key, "chaque bloc commence par une ligne " + header);
    }
  }
  return list;
}

}  // namespace alife::scenario
