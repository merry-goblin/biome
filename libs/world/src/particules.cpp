// SPDX-License-Identifier: MIT
#include "alife/world/particules.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <stdexcept>

#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"

// Contrat : alife/world/particules.hpp, et fiche T0.11, section 1.
//
// Squelettes (T0.11), à remplacer par l'implémenteur : le constructeur garde le départ, sans rien
// vérifier, puis lève std::runtime_error, qu'aucun contrat de la brique n'emploie. Aucun monde
// n'existe donc jamais ; les autres fonctions ne sont là que pour l'édition de liens.

namespace alife::world {

namespace {

[[noreturn]] void non_implemente() {
  throw std::runtime_error("alife::world, monde de particules : non implémenté (T0.11)");
}

}  // namespace

class MondeParticules::Interne {
 public:
  explicit Interne(const Depart& depart_du_monde) : depart{depart_du_monde} {}

  Depart depart;
};

MondeParticules::MondeParticules(const Depart& depart_du_monde, std::size_t /*nb_threads*/,
                                 metrics::Registre* /*registre*/)
    : interne_{std::make_unique<Interne>(depart_du_monde)} {
  non_implemente();
}

MondeParticules::~MondeParticules() = default;

const Depart& MondeParticules::depart() const noexcept {
  return interne_->depart;
}

const Parametres& MondeParticules::parametres() const noexcept {
  return interne_->depart.parametres;
}

std::span<const Particule> MondeParticules::particules() const noexcept {
  return {};
}

core::Energie MondeParticules::reservoir() const noexcept {
  return {};
}

core::Instant MondeParticules::maintenant() const noexcept {
  return {};
}

std::uint64_t MondeParticules::hash() const noexcept {
  return 0;
}

void MondeParticules::avancer_jusqua(core::Instant /*fin*/) {
  non_implemente();
}

Reponse MondeParticules::ajouter(core::Vec2<float> /*position*/, core::Vec2<float> /*vitesse*/,
                                 core::Energie /*energie*/) {
  non_implemente();
}

Reponse MondeParticules::retirer(core::IdEntite /*id*/) {
  non_implemente();
}

Reponse MondeParticules::regler(Parametre /*parametre*/, double /*valeur*/) {
  non_implemente();
}

}  // namespace alife::world
