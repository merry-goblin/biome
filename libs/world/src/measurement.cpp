// SPDX-License-Identifier: MIT
#include "measurement.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "alife/sched/chunks.hpp"
#include "alife/sched/system.hpp"
#include "alife/world/particles.hpp"
#include "state.hpp"

// Contrat : alife/world/particules.hpp (MondeParticules), et fiche T0.11, section 1 (table J).

namespace alife::world {

namespace {

/// Fixé par le contrat : une autre taille changerait les derniers bits de l'énergie totale.
constexpr std::size_t particules_par_lot = 256;

[[noreturn]] void refuser_nom(const std::string& nom) {
  throw std::invalid_argument("alife::world, monde de particules : le registre contient déjà « " +
                              nom + " »");
}

std::vector<metrics::Champ> champs_d_un_evenement(const std::string& sens_de_l_energie) {
  return {{.nom = "energie", .unite = "J", .description = sens_de_l_energie},
          {.nom = "x", .unite = "m", .description = "position"},
          {.nom = "y", .unite = "m", .description = "position"}};
}

void noter(metrics::Evenements& evenements, core::Instant instant, const Particule& particule) {
  evenements.noter(instant, particule.id,
                   {particule.energie.valeur(), static_cast<double>(particule.position.x),
                    static_cast<double>(particule.position.y)});
}

}  // namespace

SystemeMesure::Definitions SystemeMesure::definitions_libres(const metrics::Registre& registre,
                                                             core::Pas periode_des_mesures) {
  Definitions definitions{
      .series = {{{.nom = "energie_totale",
                   .unite = "J",
                   .description = "reservoir et particules",
                   .periode = periode_des_mesures},
                  {.nom = "energie_reservoir",
                   .unite = "J",
                   .description = "energie disponible pour les ajouts",
                   .periode = periode_des_mesures},
                  {.nom = "particules",
                   .unite = "1",
                   .description = "nombre de particules",
                   .periode = periode_des_mesures},
                  {.nom = "particules_hors_monde",
                   .unite = "1",
                   .description = "particules hors de l espace ; toujours 0",
                   .periode = periode_des_mesures}}},
      .evenements = {{{.nom = "ajout",
                       .description = "particule ajoutee par une commande",
                       .champs = champs_d_un_evenement("payee par le reservoir")},
                      {.nom = "retrait",
                       .description = "particule retiree par une commande",
                       .champs = champs_d_un_evenement("rendue au reservoir")}}}};
  for (const metrics::DefinitionSerie& definition : definitions.series) {
    if (registre.serie(definition.nom) != nullptr) {
      refuser_nom(definition.nom);
    }
  }
  for (const metrics::DefinitionEvenements& definition : definitions.evenements) {
    const auto porte_ce_nom = [&](const metrics::Evenements& type) {
      return type.definition().nom == definition.nom;
    };
    if (std::ranges::any_of(registre.evenements(), porte_ce_nom)) {
      refuser_nom(definition.nom);
    }
  }
  return definitions;
}

SystemeMesure::SystemeMesure(const Etat& etat, metrics::Registre& registre)
    : SystemeMesure{etat, registre, definitions_libres(registre, etat.depart.periode_mouvement)} {}

SystemeMesure::SystemeMesure(const Etat& etat, metrics::Registre& registre,
                             const Definitions& definitions)
    : etat_{etat},
      energie_totale_{registre.ajouter_serie(definitions.series[0])},
      energie_reservoir_{registre.ajouter_serie(definitions.series[1])},
      nombre_particules_{registre.ajouter_serie(definitions.series[2])},
      particules_hors_monde_{registre.ajouter_serie(definitions.series[3])},
      ajouts_{registre.ajouter_evenements(definitions.evenements[0])},
      retraits_{registre.ajouter_evenements(definitions.evenements[1])} {}

void SystemeMesure::preparer(const sched::Contexte& contexte) {
  const std::vector<Particule>& particules = etat_.particules;
  const sched::Decoupage lots{particules.size(), particules_par_lot};
  total_ = contexte.sommer(lots, etat_.reservoir, [&](const sched::Lot& lot) {
    core::Energie du_lot{};
    for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
      du_lot += particules[rang].energie;
    }
    return du_lot;
  });
  hors_monde_ = contexte.sommer(lots, std::size_t{0}, [&](const sched::Lot& lot) {
    std::size_t du_lot = 0;
    for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
      if (!etat_.depart.espace.contient(core::horizontal(particules[rang].position))) {
        ++du_lot;
      }
    }
    return du_lot;
  });
}

void SystemeMesure::resoudre(const sched::Contexte& contexte) {
  const core::Instant instant = contexte.maintenant();
  energie_totale_.mesurer(instant, total_.valeur());
  energie_reservoir_.mesurer(instant, etat_.reservoir.valeur());
  nombre_particules_.mesurer(instant, static_cast<double>(etat_.particules.size()));
  particules_hors_monde_.mesurer(instant, static_cast<double>(hors_monde_));
}

void SystemeMesure::noter_ajout(core::Instant instant, const Particule& particule) {
  noter(ajouts_, instant, particule);
}

void SystemeMesure::noter_retrait(core::Instant instant, const Particule& particule) {
  noter(retraits_, instant, particule);
}

}  // namespace alife::world
