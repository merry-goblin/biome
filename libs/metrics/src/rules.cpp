// SPDX-License-Identifier: MIT
#include "rules.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>

// Contrat : alife/metrics/serie.hpp (DefinitionSerie), et fiche T0.10, section 1 (table E).
//
// Ces formes dispensent un champ de CSV de tout guillemet et, avec le préfixe que met l'export,
// évitent à un nom de fichier tous les pièges de Windows. Source : fiches de référence « CSV et
// nombres en texte », section 1, et « Écrire des fichiers avec la bibliothèque standard »,
// section 2 (dossier « conception/08 Références »).
//
// Les caractères sont comparés un à un, sans <cctype>, dont les réponses dépendent de la
// « locale ». Un octet au-delà de l'ASCII est refusé, que le type char soit signé ou non.

namespace alife::metrics {

namespace {

constexpr std::size_t max_name_length = 64;

[[noreturn]] void reject(std::string_view what, std::string_view contents, const char* expected) {
  throw std::invalid_argument("alife::metrics, déclaration : " + std::string{what} + " « " +
                              std::string{contents} + " » ; il faut " + expected);
}

bool is_letter(char character) {
  return character >= 'a' && character <= 'z';
}

bool allowed_in_name(char character) {
  return is_letter(character) || (character >= '0' && character <= '9') || character == '_';
}

bool allowed_in_text(char character) {
  return character >= ' ' && character <= '~' && character != ',' && character != '"';
}

}  // namespace

void check_name(std::string_view what, std::string_view name) {
  if (name.empty() || name.size() > max_name_length || !is_letter(name.front()) ||
      !std::all_of(name.begin(), name.end(), allowed_in_name)) {
    reject(what, name,
            "une lettre minuscule, puis des lettres minuscules, des chiffres ou « _ », sans "
            "accent, 64 caractères au plus");
  }
}

void check_text(std::string_view what, std::string_view contents) {
  if (contents.empty() || !std::all_of(contents.begin(), contents.end(), allowed_in_text)) {
    reject(what, contents,
            "au moins un caractère, sans accent, virgule, guillemet ni fin de ligne");
  }
}

double received_value(double value) noexcept {
  return value == 0.0 ? 0.0 : value;  // -0 == 0
}

}  // namespace alife::metrics
