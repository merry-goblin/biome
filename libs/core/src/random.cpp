// SPDX-License-Identifier: MIT
#include "alife/core/random.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <stdexcept>
#include <utility>

// Contrat : alife/core/aleatoire.hpp, et fiche T0.6, section 1 (tables B et D). Les formules de la
// table D sont suivies à la lettre : ne pas les « simplifier » ni réordonner leurs opérations.
// Sources des méthodes : fiche « conception/08 Références/Philox et distributions aléatoires.md ».
//
// Position inchangée après une erreur : chaque tirage vérifie ses paramètres, puis qu'il reste
// assez de mots, avant de faire avancer le flux.

namespace alife::core {

namespace {

constexpr std::uint64_t words_per_block = 4;

/// Rang qui suit le dernier mot du bloc 2^32 - 1 : position d'un flux épuisé.
constexpr std::uint64_t stream_end = words_per_block << 32U;

void check_step(StepNumber step) {
  if (step > Random::max_step) {
    throw std::out_of_range("Aleatoire : numéro de pas supérieur à 2^48 - 1");
  }
}

/// Table B. Champs déjà vérifiés : entite < 2^40 (0 pour le monde) et pas < 2^48.
PhiloxBlock pack_counter(std::uint64_t entity, Usage usage, StepNumber step,
                         std::uint32_t first_block) noexcept {
  const std::uint64_t wide_usage = static_cast<std::uint8_t>(usage);
  return {first_block, static_cast<std::uint32_t>(step.value & 0xFFFFFFFFU),
          static_cast<std::uint32_t>((step.value >> 32U) | ((entity & 0xFFFFU) << 16U)),
          static_cast<std::uint32_t>((entity >> 16U) | (wide_usage << 24U))};
}

}  // namespace

// --- FluxAleatoire ------------------------------------------------------------------------------

RandomStream::RandomStream(PhiloxKey key, PhiloxBlock counter) noexcept
    : key_{key}, counter_{counter}, position_{words_per_block * counter[0]} {}

// La source devient épuisée : elle ne peut pas redonner les tirages de la destination.
RandomStream::RandomStream(RandomStream&& source) noexcept
    : key_{source.key_},
      counter_{source.counter_},
      block_{source.block_},
      position_{std::exchange(source.position_, stream_end)},
      block_ready_{source.block_ready_} {}

// std::exchange lit la position de la source avant de l'épuiser : en cas d'auto-affectation
// (f = std::move(f), non spécifiée), le flux est donc conservé, comme pour GenerateurIds.
RandomStream& RandomStream::operator=(RandomStream&& source) noexcept {
  key_ = source.key_;
  counter_ = source.counter_;
  block_ = source.block_;
  block_ready_ = source.block_ready_;
  position_ = std::exchange(source.position_, stream_end);
  return *this;
}

void RandomStream::require(std::uint64_t index, std::uint64_t count) {
  if (stream_end - index < count) {
    throw std::overflow_error("FluxAleatoire : plus assez de mots dans le flux (épuisé)");
  }
}

std::uint32_t RandomStream::word_at(std::uint64_t index) noexcept {
  const auto number = static_cast<std::uint32_t>(index / words_per_block);
  if (!block_ready_ || counter_[0] != number) {
    counter_[0] = number;
    block_ = philox4x32_10(counter_, key_);
    block_ready_ = true;
  }
  return block_[static_cast<std::size_t>(index % words_per_block)];
}

std::uint32_t RandomStream::word() {
  require(position_, 1);
  const std::uint32_t m1 = word_at(position_);
  ++position_;
  return m1;
}

// Conversion par les 53 bits hauts (fiche, question 4) : exacte, donc jamais d'arrondi à 1.
double RandomStream::uniform() {
  require(position_, 2);
  const std::uint64_t m1 = word();
  const std::uint64_t m2 = word();
  return static_cast<double>(((m2 << 32U) | m1) >> 11U) * 0x1p-53;
}

// Conversion par les 24 bits hauts (fiche, question 4).
float RandomStream::uniformf() {
  return static_cast<float>(word() >> 8U) * 0x1p-24F;
}

// Lemire 2019 (fiche, question 5). La position n'avance qu'une fois un mot accepté : si le flux
// s'épuise pendant les rejets, elle est restée celle d'avant l'appel.
std::uint32_t RandomStream::uniform_int(std::uint32_t bound) {
  if (bound == 0U) {
    throw std::invalid_argument("FluxAleatoire::entier : la borne doit être au moins 1");
  }
  // 2^32 mod borne. « 0U - borne » et non « -borne » : avertissement C4146 de MSVC.
  const std::uint32_t threshold = (0U - bound) % bound;
  std::uint64_t index = position_;
  std::uint64_t product = 0;
  do {
    require(index, 1);
    product = std::uint64_t{word_at(index)} * bound;
    ++index;
  } while ((product & 0xFFFFFFFFU) < threshold);
  position_ = index;
  return static_cast<std::uint32_t>(product >> 32U);
}

bool RandomStream::bernoulli(double probability) {
  if (!(probability >= 0.0 && probability <= 1.0)) {  // forme qui refuse aussi NaN
    throw std::invalid_argument("FluxAleatoire::bernoulli : probabilité hors de [0, 1]");
  }
  return uniform() < probability;
}

// Box-Muller, cosinus seul (fiche, question 6). 1 - u1 est exact et jamais nul : ln est fini.
double RandomStream::normal(double mean, double standard_deviation) {
  if (!std::isfinite(mean)) {
    throw std::invalid_argument("FluxAleatoire::normale : moyenne non finie");
  }
  if (!std::isfinite(standard_deviation) || standard_deviation < 0.0) {
    throw std::invalid_argument("FluxAleatoire::normale : écart-type négatif ou non fini");
  }
  require(position_, 4);
  const double u1 = uniform();
  const double u2 = uniform();
  return mean + standard_deviation * (std::sqrt(-2.0 * std::log(1.0 - u1)) *
                                      std::cos((2.0 * std::numbers::pi) * u2));
}

// Inversion (Devroye 1986 ; fiche, question 6). « 0 - ln » et non « -ln » : jamais -0.
double RandomStream::exponential(double rate) {
  if (!std::isfinite(rate) || rate <= 0.0) {
    throw std::invalid_argument("FluxAleatoire::exponentielle : taux négatif, nul ou non fini");
  }
  return (0.0 - std::log(1.0 - uniform())) / rate;
}

// Inversion séquentielle (Devroye 1986 ; fiche, question 7).
std::uint32_t RandomStream::poisson(double mean) {
  if (!(mean >= 0.0 && mean <= max_poisson_mean)) {  // forme qui refuse aussi NaN
    throw std::invalid_argument("FluxAleatoire::poisson : moyenne hors de [0, 10]");
  }
  const double u = uniform();
  double term = std::exp(-mean);
  double sum = term;
  std::uint32_t index = 0;
  while (u >= sum) {
    ++index;
    term = term * (mean / static_cast<double>(index));
    const double next = sum + term;
    if (next == sum) {
      break;  // la somme arrondie plafonne sous u : sans cet arrêt, boucle sans fin
    }
    sum = next;
  }
  return index;
}

// --- Aleatoire ----------------------------------------------------------------------------------

Random::Random(std::uint64_t seed) noexcept
    : key_{static_cast<std::uint32_t>(seed & 0xFFFFFFFFU),
           static_cast<std::uint32_t>(seed >> 32U)} {}

RandomStream Random::stream(EntityId entity, Usage usage, StepNumber step,
                            std::uint32_t first_block) const {
  if (entity == EntityId{}) {
    throw std::invalid_argument("Aleatoire::flux : entité 0 (tirage du monde : flux_monde)");
  }
  if (entity > max_entity) {
    throw std::out_of_range("Aleatoire::flux : entité supérieure à 2^40 - 1");
  }
  check_step(step);
  return RandomStream{key_, pack_counter(entity.value, usage, step, first_block)};
}

RandomStream Random::world_stream(Usage usage, StepNumber step, std::uint32_t first_block) const {
  check_step(step);
  return RandomStream{key_, pack_counter(0, usage, step, first_block)};
}

}  // namespace alife::core
