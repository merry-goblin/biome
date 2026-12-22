// SPDX-License-Identifier: MIT
#include "alife/core/aleatoire.hpp"

#include <cstdint>
#include <stdexcept>

// Contrat : alife/core/aleatoire.hpp, et fiche T0.6, section 1.
//
// Squelettes (T0.6) : les tirages et l'ouverture d'un flux lèvent std::logic_error ; les
// constructeurs et les déplacements sont neutres. À remplacer par l'implémenteur.

namespace alife::core {

namespace {

[[noreturn]] void non_implemente() {
  throw std::logic_error("alife::core, aléatoire : non implémenté (T0.6)");
}

}  // namespace

FluxAleatoire::FluxAleatoire(ClePhilox cle, BlocPhilox compteur) noexcept
    : cle_{cle}, compteur_{compteur} {}

FluxAleatoire::FluxAleatoire(FluxAleatoire&& source) noexcept = default;

FluxAleatoire& FluxAleatoire::operator=(FluxAleatoire&& source) noexcept = default;

std::uint32_t FluxAleatoire::mot() {
  non_implemente();
}

double FluxAleatoire::uniforme() {
  non_implemente();
}

float FluxAleatoire::uniformef() {
  non_implemente();
}

std::uint32_t FluxAleatoire::entier(std::uint32_t /*borne*/) {
  non_implemente();
}

bool FluxAleatoire::bernoulli(double /*probabilite*/) {
  non_implemente();
}

double FluxAleatoire::normale(double /*moyenne*/, double /*ecart_type*/) {
  non_implemente();
}

double FluxAleatoire::exponentielle(double /*taux*/) {
  non_implemente();
}

std::uint32_t FluxAleatoire::poisson(double /*moyenne*/) {
  non_implemente();
}

Aleatoire::Aleatoire(std::uint64_t /*graine*/) noexcept {}

FluxAleatoire Aleatoire::flux(IdEntite /*entite*/, Usage /*usage*/, NumeroPas /*pas*/,
                              std::uint32_t /*premier_bloc*/) const {
  non_implemente();
}

FluxAleatoire Aleatoire::flux_monde(Usage /*usage*/, NumeroPas /*pas*/,
                                    std::uint32_t /*premier_bloc*/) const {
  non_implemente();
}

}  // namespace alife::core
