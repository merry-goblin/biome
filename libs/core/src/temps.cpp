// SPDX-License-Identifier: MIT
#include "alife/core/temps.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>

// Contrat : alife/core/temps.hpp, et fiche T0.7, section 1.
//
// Squelettes (T0.7), à remplacer par l'implémenteur : les fonctions qui peuvent échouer lèvent
// std::logic_error ; celles qui n'échouent jamais (noexcept) rendent une valeur toujours fausse
// (numéro de pas 2^64 - 1, durée NaN).

namespace alife::core {

namespace {

[[noreturn]] void non_implemente() {
  throw std::logic_error("alife::core, temps : non implémenté (T0.7)");
}

constexpr DureeNeuronale duree_fausse{std::numeric_limits<double>::quiet_NaN()};

}  // namespace

Instant operator+(Instant /*instant*/, Pas /*pas*/) {
  non_implemente();
}

NumeroPas numero_pas(Instant /*instant*/, Pas /*periode*/) noexcept {
  return NumeroPas{~std::uint64_t{0}};
}

Instant debut_pas(NumeroPas /*numero*/, Pas /*periode*/) {
  non_implemente();
}

DureeNeuronale vers_duree(Pas /*pas*/) noexcept {
  return duree_fausse;
}

DureeNeuronale vers_duree(Instant /*instant*/) noexcept {
  return duree_fausse;
}

Pas vers_pas(DureeNeuronale /*duree*/) {
  non_implemente();
}

}  // namespace alife::core
