// SPDX-License-Identifier: MIT
// Observer ne change rien (tranche T0.10, C11, première moitié) : une petite simulation, écrite ici
// avec core seul, donne le même hash à chaque pas avec et sans registre. L'autre moitié, avec des
// threads, est dans libs/sched/tests/test_observateur.cpp ; l'ensemble viendra en T0.11.

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/aleatoire.hpp"
#include "alife/core/hachage.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/evenements.hpp"
#include "alife/metrics/export.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "outils_metrics.hpp"

namespace {

using namespace alife::metrics::tests;
using alife::core::Aleatoire;
using alife::core::FluxAleatoire;
using alife::core::GenerateurIds;
using alife::core::HacheurEtat;
using alife::core::NumeroPas;
using alife::core::Usage;
using alife::metrics::Evenements;
using alife::metrics::exporter;
using alife::metrics::Registre;
using alife::metrics::Serie;

// --- Simulation jouet ---------------------------------------------------------------------------

struct Etre {
  IdEntite id{};
  IdEntite parent{};
  double energie{};
};

struct Monde {
  GenerateurIds identifiants{};
  std::vector<Etre> etres{};
  double reservoir{1000.0};
};

constexpr std::uint64_t nombre_de_pas = 60;
constexpr std::size_t population_initiale = 50;

double energie_totale(const Monde& monde) {
  double total = monde.reservoir;
  for (const Etre& etre : monde.etres) {
    total += etre.energie;
  }
  return total;
}

/// Un pas : chacun prend au réservoir une part tirée au hasard et se rapproche de la moyenne ;
/// quelques-uns partagent leur énergie avec un nouveau-né.
void avancer(Monde& monde, std::uint64_t pas) {
  const double moyenne = energie_totale(monde) / static_cast<double>(monde.etres.size());
  const std::size_t nombre = monde.etres.size();
  for (std::size_t rang = 0; rang < nombre; ++rang) {
    FluxAleatoire flux = Aleatoire{1010}.flux(monde.etres[rang].id, Usage::Essai, NumeroPas{pas});
    const double prise = flux.uniforme() / 3.0;
    monde.reservoir -= prise;
    monde.etres[rang].energie = 0.9 * monde.etres[rang].energie + 0.1 * moyenne + prise;
    if (flux.bernoulli(0.02)) {
      const double moitie = monde.etres[rang].energie / 2.0;
      monde.etres[rang].energie = moitie;
      monde.etres.push_back({monde.identifiants.suivant(), monde.etres[rang].id, moitie});
    }
  }
}

std::uint64_t hash_de(const Monde& monde) {
  HacheurEtat hacheur;
  hacheur.ajouter(monde.identifiants.etat().dernier);
  hacheur.ajouter(monde.reservoir);
  hacheur.ajouter(monde.etres.size());
  for (const Etre& etre : monde.etres) {
    hacheur.ajouter(etre.id.valeur);
    hacheur.ajouter(etre.parent.valeur);
    hacheur.ajouter(etre.energie);
  }
  return hacheur.valeur();
}

/// Hash après chaque pas. `avant_le_pas` est appelée au début de chaque pas.
template <class Fonction>
std::vector<std::uint64_t> simuler(const Fonction& avant_le_pas) {
  Monde monde;
  for (std::size_t rang = 0; rang < population_initiale; ++rang) {
    monde.etres.push_back(
        {monde.identifiants.suivant(), IdEntite{}, 1.0 / static_cast<double>(rang + 1)});
  }
  std::vector<std::uint64_t> hash;
  for (std::uint64_t pas = 0; pas < nombre_de_pas; ++pas) {
    avant_le_pas(monde, pas);
    avancer(monde, pas);
    hash.push_back(hash_de(monde));
  }
  return hash;
}

// --- Observateur --------------------------------------------------------------------------------

/// Mesure, note et exporte. Ne reçoit l'état que par référence constante.
class Observateur {
 public:
  explicit Observateur(const std::filesystem::path& racine) : racine_{racine} {}

  void observer(const Monde& monde, std::uint64_t pas) {
    const Instant instant{static_cast<std::int64_t>(pas) * 10};
    constexpr std::array<double, 5> etranges{nan_positif, infini, -infini, -0.0, 1e308};
    energie_.mesurer(instant, energie_totale(monde));
    etrange_.mesurer(instant, etranges[pas % etranges.size()]);
    for (; vus_ < monde.etres.size(); ++vus_) {
      const Etre& etre = monde.etres[vus_];
      naissances_.noter(instant, etre.id, {static_cast<double>(etre.parent.valeur), etre.energie});
    }
    if (pas % 20 == 10) {
      exporter(registre_, racine_ / std::to_string(pas));
      ++exports_;
    }
    if (pas % 20 == 15) {  // dans le dossier du premier export, déjà occupé
      const Erreur erreur = erreur_de([&] { exporter(registre_, racine_ / "10"); });
      refus_ += erreur == Erreur::Fichier ? 1 : 0;
    }
  }

  /// L'observateur a bien fait tout cela.
  void verifier() const {
    CHECK(derniere_de(etrange_) == "1e+308 a 590");
    CHECK(energie_.fenetres().size() <= 3);
    CHECK(naissances_.nombre() > population_initiale);
    CHECK(exports_ == 3);
    CHECK(refus_ == 3);
  }

 private:
  std::filesystem::path racine_;
  Registre registre_{3};
  Serie& energie_{registre_.ajouter_serie(
      {.nom = "energie", .unite = "J", .description = "energie totale", .periode = Pas{10}})};
  Serie& etrange_{registre_.ajouter_serie(
      {.nom = "etrange", .unite = "1", .description = "valeurs etranges", .periode = Pas{10}})};
  Evenements& naissances_{registre_.ajouter_evenements(
      {.nom = "naissance",
       .description = "nouvel etre",
       .champs = {{.nom = "parent", .unite = "1", .description = "identifiant du parent"},
                  {.nom = "energie", .unite = "J", .description = "recue du parent"}}})};
  std::size_t vus_{};
  int exports_{};
  int refus_{};
};

}  // namespace

TEST_CASE("C11 T10 - meme hash avec et sans registre", "[metrics][observation][C11]") {
  const std::vector<std::uint64_t> sans =
      simuler([](const Monde& /*monde*/, std::uint64_t /*pas*/) {});

  const DossierTemporaire temporaire;
  Observateur observateur{temporaire.chemin()};
  const std::vector<std::uint64_t> avec =
      simuler([&](const Monde& monde, std::uint64_t pas) { observateur.observer(monde, pas); });
  CHECK(avec == sans);
  observateur.verifier();

  // Contre-épreuve : un observateur qui prend un identifiant au pas 30, ce que metrics ne peut pas
  // faire, change le hash à partir de ce pas, et pas avant.
  const std::vector<std::uint64_t> fautif = simuler([](Monde& monde, std::uint64_t pas) {
    if (pas == 30) {
      static_cast<void>(monde.identifiants.suivant());
    }
  });
  REQUIRE(sans.size() == nombre_de_pas);
  REQUIRE(fautif.size() == nombre_de_pas);
  std::size_t premier_ecart = 0;
  std::size_t egaux_ensuite = 0;
  while (premier_ecart < nombre_de_pas && fautif[premier_ecart] == sans[premier_ecart]) {
    ++premier_ecart;
  }
  for (std::size_t pas = premier_ecart; pas < nombre_de_pas; ++pas) {
    egaux_ensuite += fautif[pas] == sans[pas] ? 1U : 0U;
  }
  CHECK(premier_ecart == 30);
  CHECK(egaux_ensuite == 0);
}
