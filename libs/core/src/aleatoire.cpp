// SPDX-License-Identifier: MIT
#include "alife/core/aleatoire.hpp"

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

constexpr std::uint64_t mots_par_bloc = 4;

/// Rang qui suit le dernier mot du bloc 2^32 - 1 : position d'un flux épuisé.
constexpr std::uint64_t fin_du_flux = mots_par_bloc << 32U;

void verifier_pas(NumeroPas pas) {
  if (pas > Aleatoire::pas_max) {
    throw std::out_of_range("Aleatoire : numéro de pas supérieur à 2^48 - 1");
  }
}

/// Table B. Champs déjà vérifiés : entite < 2^40 (0 pour le monde) et pas < 2^48.
BlocPhilox repartir(std::uint64_t entite, Usage usage, NumeroPas pas,
                    std::uint32_t premier_bloc) noexcept {
  const std::uint64_t usage_large = static_cast<std::uint8_t>(usage);
  return {premier_bloc, static_cast<std::uint32_t>(pas.valeur & 0xFFFFFFFFU),
          static_cast<std::uint32_t>((pas.valeur >> 32U) | ((entite & 0xFFFFU) << 16U)),
          static_cast<std::uint32_t>((entite >> 16U) | (usage_large << 24U))};
}

}  // namespace

// --- FluxAleatoire ------------------------------------------------------------------------------

FluxAleatoire::FluxAleatoire(ClePhilox cle, BlocPhilox compteur) noexcept
    : cle_{cle}, compteur_{compteur}, position_{mots_par_bloc * compteur[0]} {}

// La source devient épuisée : elle ne peut pas redonner les tirages de la destination.
FluxAleatoire::FluxAleatoire(FluxAleatoire&& source) noexcept
    : cle_{source.cle_},
      compteur_{source.compteur_},
      bloc_{source.bloc_},
      position_{std::exchange(source.position_, fin_du_flux)},
      bloc_calcule_{source.bloc_calcule_} {}

// std::exchange lit la position de la source avant de l'épuiser : en cas d'auto-affectation
// (f = std::move(f), non spécifiée), le flux est donc conservé, comme pour GenerateurIds.
FluxAleatoire& FluxAleatoire::operator=(FluxAleatoire&& source) noexcept {
  cle_ = source.cle_;
  compteur_ = source.compteur_;
  bloc_ = source.bloc_;
  bloc_calcule_ = source.bloc_calcule_;
  position_ = std::exchange(source.position_, fin_du_flux);
  return *this;
}

void FluxAleatoire::exiger(std::uint64_t rang, std::uint64_t nombre) {
  if (fin_du_flux - rang < nombre) {
    throw std::overflow_error("FluxAleatoire : plus assez de mots dans le flux (épuisé)");
  }
}

std::uint32_t FluxAleatoire::mot_de_rang(std::uint64_t rang) noexcept {
  const auto numero = static_cast<std::uint32_t>(rang / mots_par_bloc);
  if (!bloc_calcule_ || compteur_[0] != numero) {
    compteur_[0] = numero;
    bloc_ = philox4x32_10(compteur_, cle_);
    bloc_calcule_ = true;
  }
  return bloc_[static_cast<std::size_t>(rang % mots_par_bloc)];
}

std::uint32_t FluxAleatoire::mot() {
  exiger(position_, 1);
  const std::uint32_t m1 = mot_de_rang(position_);
  ++position_;
  return m1;
}

// Conversion par les 53 bits hauts (fiche, question 4) : exacte, donc jamais d'arrondi à 1.
double FluxAleatoire::uniforme() {
  exiger(position_, 2);
  const std::uint64_t m1 = mot();
  const std::uint64_t m2 = mot();
  return static_cast<double>(((m2 << 32U) | m1) >> 11U) * 0x1p-53;
}

// Conversion par les 24 bits hauts (fiche, question 4).
float FluxAleatoire::uniformef() {
  return static_cast<float>(mot() >> 8U) * 0x1p-24F;
}

// Lemire 2019 (fiche, question 5). La position n'avance qu'une fois un mot accepté : si le flux
// s'épuise pendant les rejets, elle est restée celle d'avant l'appel.
std::uint32_t FluxAleatoire::entier(std::uint32_t borne) {
  if (borne == 0U) {
    throw std::invalid_argument("FluxAleatoire::entier : la borne doit être au moins 1");
  }
  // 2^32 mod borne. « 0U - borne » et non « -borne » : avertissement C4146 de MSVC.
  const std::uint32_t seuil = (0U - borne) % borne;
  std::uint64_t rang = position_;
  std::uint64_t produit = 0;
  do {
    exiger(rang, 1);
    produit = std::uint64_t{mot_de_rang(rang)} * borne;
    ++rang;
  } while ((produit & 0xFFFFFFFFU) < seuil);
  position_ = rang;
  return static_cast<std::uint32_t>(produit >> 32U);
}

bool FluxAleatoire::bernoulli(double probabilite) {
  if (!(probabilite >= 0.0 && probabilite <= 1.0)) {  // forme qui refuse aussi NaN
    throw std::invalid_argument("FluxAleatoire::bernoulli : probabilité hors de [0, 1]");
  }
  return uniforme() < probabilite;
}

// Box-Muller, cosinus seul (fiche, question 6). 1 - u1 est exact et jamais nul : ln est fini.
double FluxAleatoire::normale(double moyenne, double ecart_type) {
  if (!std::isfinite(moyenne)) {
    throw std::invalid_argument("FluxAleatoire::normale : moyenne non finie");
  }
  if (!std::isfinite(ecart_type) || ecart_type < 0.0) {
    throw std::invalid_argument("FluxAleatoire::normale : écart-type négatif ou non fini");
  }
  exiger(position_, 4);
  const double u1 = uniforme();
  const double u2 = uniforme();
  return moyenne + ecart_type * (std::sqrt(-2.0 * std::log(1.0 - u1)) *
                                 std::cos((2.0 * std::numbers::pi) * u2));
}

// Inversion (Devroye 1986 ; fiche, question 6). « 0 - ln » et non « -ln » : jamais -0.
double FluxAleatoire::exponentielle(double taux) {
  if (!std::isfinite(taux) || taux <= 0.0) {
    throw std::invalid_argument("FluxAleatoire::exponentielle : taux négatif, nul ou non fini");
  }
  return (0.0 - std::log(1.0 - uniforme())) / taux;
}

// Inversion séquentielle (Devroye 1986 ; fiche, question 7).
std::uint32_t FluxAleatoire::poisson(double moyenne) {
  if (!(moyenne >= 0.0 && moyenne <= moyenne_poisson_max)) {  // forme qui refuse aussi NaN
    throw std::invalid_argument("FluxAleatoire::poisson : moyenne hors de [0, 10]");
  }
  const double u = uniforme();
  double terme = std::exp(-moyenne);
  double somme = terme;
  std::uint32_t rang = 0;
  while (u >= somme) {
    ++rang;
    terme = terme * (moyenne / static_cast<double>(rang));
    const double suivante = somme + terme;
    if (suivante == somme) {
      break;  // la somme arrondie plafonne sous u : sans cet arrêt, boucle sans fin
    }
    somme = suivante;
  }
  return rang;
}

// --- Aleatoire ----------------------------------------------------------------------------------

Aleatoire::Aleatoire(std::uint64_t graine) noexcept
    : cle_{static_cast<std::uint32_t>(graine & 0xFFFFFFFFU),
           static_cast<std::uint32_t>(graine >> 32U)} {}

FluxAleatoire Aleatoire::flux(IdEntite entite, Usage usage, NumeroPas pas,
                              std::uint32_t premier_bloc) const {
  if (entite == IdEntite{}) {
    throw std::invalid_argument("Aleatoire::flux : entité 0 (tirage du monde : flux_monde)");
  }
  if (entite > entite_max) {
    throw std::out_of_range("Aleatoire::flux : entité supérieure à 2^40 - 1");
  }
  verifier_pas(pas);
  return FluxAleatoire{cle_, repartir(entite.valeur, usage, pas, premier_bloc)};
}

FluxAleatoire Aleatoire::flux_monde(Usage usage, NumeroPas pas, std::uint32_t premier_bloc) const {
  verifier_pas(pas);
  return FluxAleatoire{cle_, repartir(0, usage, pas, premier_bloc)};
}

}  // namespace alife::core
