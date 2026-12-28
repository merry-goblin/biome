// SPDX-License-Identifier: MIT
#include "formatting.hpp"

#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

#include "alife/core/time.hpp"
#include "alife/scenario/scenario.hpp"

namespace alife::headless {

namespace {

template <class Reel>
std::string au_plus_court(Reel nombre) {
  if (std::isnan(nombre)) {
    return "nan";  // le contrat (sorties.hpp) ; to_chars, elle, écrit aussi « -nan », « nan(ind) »
  }
  std::array<char, 32> chiffres{};  // 24 au plus pour un double
  // `general`, comme l'exige le contrat : pour 100000, la forme sans format écrirait « 1e+05 ».
  const auto ecrit = std::to_chars(chiffres.data(), chiffres.data() + chiffres.size(), nombre,
                                   std::chars_format::general);
  return {chiffres.data(), ecrit.ptr};
}

}  // namespace

std::string ecrire(double nombre) {
  return au_plus_court(nombre);
}

std::string ecrire(float nombre) {
  return au_plus_court(nombre);
}

std::string ecrire(core::Instant instant) {
  // En entiers : exact, quelle que soit la date.
  constexpr std::int64_t par_seconde = 1'000'000;
  std::string secondes = std::to_string(instant.microsecondes() / par_seconde);
  const std::int64_t reste = instant.microsecondes() % par_seconde;
  if (reste != 0) {
    std::string decimales = std::to_string(par_seconde + reste);  // « 1000025 »
    decimales.erase(decimales.find_last_not_of('0') + 1);
    decimales.front() = '.';
    secondes += decimales;
  }
  return secondes + " s";
}

std::string ecrire_hash(std::uint64_t hash) {
  constexpr std::size_t largeur = 16;
  std::array<char, largeur> chiffres{};
  const auto ecrit = std::to_chars(chiffres.data(), chiffres.data() + chiffres.size(), hash, 16);
  const std::string significatifs{chiffres.data(), ecrit.ptr};
  return "0x" + std::string(largeur - significatifs.size(), '0') + significatifs;
}

std::string exigence(const scenario::Critere& critere) {
  const std::string valeur = ecrire(critere.valeur);
  switch (critere.condition) {
    case scenario::Condition::AuMoins:
      return "au moins " + valeur;
    case scenario::Condition::AuPlus:
      return "au plus " + valeur;
    case scenario::Condition::ConstantA:
      break;
  }
  return "constant à " + valeur +
         (critere.tolerance_relative == 0.0
              ? ", exactement"
              : ", à " + ecrire(critere.tolerance_relative) + " près (écart relatif)");
}

std::string moment(const scenario::Critere& critere) {
  return critere.date ? "à " + ecrire(*critere.date) : "à tout instant";
}

std::string part_exigee(const scenario::Critere& critere) {
  return ecrire(critere.proportion_graines_min) +
         (critere.proportion_graines_min == 1.0 ? " (toutes)" : "");
}

}  // namespace alife::headless
