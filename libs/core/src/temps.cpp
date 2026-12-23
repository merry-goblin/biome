// SPDX-License-Identifier: MIT
#include "alife/core/temps.hpp"

#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

// Contrat : alife/core/temps.hpp, et fiche T0.7, section 1 (tables E, P et S).
// Source des conversions et des contrôles : fiche « conception/08 Références/SplitMix64 et hacheur
// 64 bits.md », questions 6 (secondes) et 7 (débordements).
//
// Le débordement d'un entier signé est indéfini : chaque contrôle précède l'opération, et aucun
// calcul intermédiaire ne déborde.

namespace alife::core {

namespace {

constexpr std::int64_t microsecondes_max = (std::numeric_limits<std::int64_t>::max)();

constexpr double microsecondes_par_seconde = 1'000'000.0;

// Une seule division : multiplier par 0,000001, qui n'est pas représentable, arrondirait deux fois
// et changerait 29 % des résultats (question 6).
DureeNeuronale en_secondes(std::int64_t microsecondes) noexcept {
  return DureeNeuronale{static_cast<double>(microsecondes) / microsecondes_par_seconde};
}

}  // namespace

Instant operator+(Instant instant, Pas pas) {
  if (instant.microsecondes() > microsecondes_max - pas.microsecondes()) {
    throw std::overflow_error("Instant + Pas : résultat supérieur à 2^63 - 1 microsecondes");
  }
  return Instant{instant.microsecondes() + pas.microsecondes()};
}

NumeroPas numero_pas(Instant instant, Pas periode) noexcept {
  return NumeroPas{static_cast<std::uint64_t>(instant.microsecondes() / periode.microsecondes())};
}

// Comparaison en non signé : un numéro peut dépasser 2^63 - 1. Une fois le contrôle passé, il tient
// dans un entier signé.
Instant debut_pas(NumeroPas numero, Pas periode) {
  if (numero.valeur > static_cast<std::uint64_t>(microsecondes_max / periode.microsecondes())) {
    throw std::overflow_error("debut_pas : début supérieur à 2^63 - 1 microsecondes");
  }
  return Instant{static_cast<std::int64_t>(numero.valeur) * periode.microsecondes()};
}

DureeNeuronale vers_duree(Pas pas) noexcept {
  return en_secondes(pas.microsecondes());
}

DureeNeuronale vers_duree(Instant instant) noexcept {
  return en_secondes(instant.microsecondes());
}

Pas vers_pas(DureeNeuronale duree) {
  const double nombre = duree.valeur() * microsecondes_par_seconde;
  // C'est la durée qui doit être finie, et non le produit : une durée finie dont le produit devient
  // infini est trop longue, pas dépourvue de sens.
  if (!std::isfinite(duree.valeur()) || nombre < 0.5) {
    throw std::invalid_argument(
        "vers_pas : la durée doit être finie et faire au moins une microseconde");
  }
  // « >= 2^63 » et non « > 2^63 - 1 » : converti en double, 2^63 - 1 vaut 2^63 (question 6).
  if (nombre >= 0x1p63) {
    throw std::overflow_error("vers_pas : durée supérieure à 2^63 - 1 microsecondes");
  }
  // llround et non lround, dont le résultat n'a que 32 bits sous Windows ; ni la partie entière de
  // x + 0,5, fausse pour 2^52 + 1 (question 6).
  return Pas{std::llround(nombre)};
}

}  // namespace alife::core
