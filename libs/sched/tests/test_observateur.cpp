// SPDX-License-Identifier: MIT
// Observer ne change rien (tranche T0.10, C11, seconde moitié) : un système qui mesure comme le
// fera celui de world (fiche T0.10, « Branchement ») ne change pas l'état simulé, avec 1, 2, 8 et
// 16 threads. La première moitié est dans libs/metrics/tests/test_observation.cpp.

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/aleatoire.hpp"
#include "alife/core/hachage.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"
#include "alife/sched/lots.hpp"
#include "alife/sched/ordonnanceur.hpp"
#include "alife/sched/systeme.hpp"
#include "outils_sched.hpp"

namespace {

using namespace alife::sched::tests;
using alife::core::Aleatoire;
using alife::core::FluxAleatoire;
using alife::core::GenerateurIds;
using alife::core::HacheurEtat;
using alife::core::IdEntite;
using alife::sched::Contexte;
using alife::sched::Decoupage;
using alife::sched::Lot;
using alife::sched::Ordonnanceur;
using alife::sched::Systeme;

// --- Simulation ---------------------------------------------------------------------------------

struct Etre {
  IdEntite id{};
  double energie{};
};

struct Monde {
  GenerateurIds identifiants{};
  std::vector<Etre> etres{};
};

constexpr std::int64_t periode = 10;
constexpr std::int64_t nombre_de_pas = 20;
constexpr std::size_t population_initiale = 200;
constexpr std::size_t taille_lot = 16;

double somme_des_energies(const Contexte& contexte, const std::vector<Etre>& etres) {
  return contexte.sommer(Decoupage{etres.size(), taille_lot}, 0.0, [&](const Lot& lot) {
    double partiel = 0.0;
    for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
      partiel += etres[rang].energie;
    }
    return partiel;
  });
}

/// Chacun se rapproche de la moyenne de tous et gagne au hasard ; quelques-uns partagent leur
/// énergie avec un nouveau-né.
class Vie final : public Systeme {
 public:
  explicit Vie(Monde& monde) : monde_{&monde} {}

  void preparer(const Contexte& contexte) override {
    const std::vector<Etre>& etres = monde_->etres;
    moyenne_ = somme_des_energies(contexte, etres) / static_cast<double>(etres.size());
  }

  void resoudre(const Contexte& contexte) override {
    const std::size_t nombre = monde_->etres.size();
    for (std::size_t rang = 0; rang < nombre; ++rang) {
      Etre& parent = monde_->etres[rang];
      if (aleatoire_.flux(parent.id, Usage{241}, contexte.numero()).bernoulli(0.02)) {
        parent.energie /= 2.0;
        monde_->etres.push_back({monde_->identifiants.suivant(), parent.energie});
      }
    }
  }

  void appliquer(const Contexte& contexte) override {
    std::vector<Etre>& etres = monde_->etres;
    contexte.pour_chaque_lot(Decoupage{etres.size(), taille_lot}, [&](const Lot& lot) {
      for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
        FluxAleatoire flux = aleatoire_.flux(etres[rang].id, Usage{240}, contexte.numero());
        etres[rang].energie = 0.9 * etres[rang].energie + 0.1 * moyenne_ + flux.uniforme() / 3.0;
      }
    });
  }

 private:
  Monde* monde_;
  Aleatoire aleatoire_{1110};
  double moyenne_{};
};

/// Mesure l'énergie totale, comme le fera world : la somme dans preparer, le relevé dans resoudre.
/// Ne voit le monde que par référence constante.
class Observateur final : public Systeme {
 public:
  explicit Observateur(const Monde& monde) : monde_{&monde} {}

  void preparer(const Contexte& contexte) override {
    total_ = somme_des_energies(contexte, monde_->etres);
  }
  void resoudre(const Contexte& contexte) override {
    releves_.emplace_back(contexte.maintenant().microsecondes(), total_);
  }

  using Releves = std::vector<std::pair<std::int64_t, double>>;
  [[nodiscard]] const Releves& releves() const { return releves_; }

 private:
  const Monde* monde_;
  double total_{};
  Releves releves_{};
};

/// Où se place un système ajouté à la simulation.
struct Place {
  const char* quoi;
  bool inscrit_avant;
  int priorite;
};

/// Hash après chaque pas. `ajoute` rend le système à ajouter, qui reçoit le monde, ou nullptr.
std::vector<std::uint64_t> simuler(std::size_t nb_threads, Monde& monde, Systeme* ajoute,
                                   const Place& place) {
  for (std::size_t rang = 0; rang < population_initiale; ++rang) {
    monde.etres.push_back({monde.identifiants.suivant(), 1.0});
  }
  Vie vie{monde};
  Ordonnanceur ordonnanceur{nb_threads};
  const auto ajouter = [&] {
    ordonnanceur.ajouter(
        {.nom = "observateur", .periode = Pas{2 * periode}, .priorite = place.priorite}, *ajoute);
  };
  if (ajoute != nullptr && place.inscrit_avant) {
    ajouter();
  }
  ordonnanceur.ajouter({.nom = "vie", .periode = Pas{periode}, .usages = {Usage{240}, Usage{241}}},
                       vie);
  if (ajoute != nullptr && !place.inscrit_avant) {
    ajouter();
  }
  std::vector<std::uint64_t> hash;
  for (std::int64_t pas = 1; pas <= nombre_de_pas; ++pas) {
    ordonnanceur.avancer_jusqua(Instant{pas * periode});
    HacheurEtat hacheur;
    hacheur.ajouter(monde.identifiants.etat().dernier);
    hacheur.ajouter(monde.etres.size());
    for (const Etre& etre : monde.etres) {
      hacheur.ajouter(etre.id.valeur);
      hacheur.ajouter(etre.energie);
    }
    hash.push_back(hacheur.valeur());
  }
  return hash;
}

}  // namespace

TEST_CASE("C11 T10 - meme hash avec et sans systeme qui observe", "[sched][observateur][C11]") {
  constexpr std::array<Place, 3> places{{
      {"passe le premier, inscrit le premier", true, -100},
      {"passe le premier, inscrit le dernier", false, -100},
      {"passe le dernier", false, 100},
  }};
  Monde seul;
  const std::vector<std::uint64_t> sans = simuler(1, seul, nullptr, places[0]);
  CHECK(seul.etres.size() > population_initiale);  // il y a eu des naissances

  std::array<Observateur::Releves, places.size()> attendus{};  // relevés avec un seul thread
  for (const std::size_t nb_threads : nombres_de_threads) {
    INFO(nb_threads << " threads");
    Monde sans_observateur;
    CHECK(simuler(nb_threads, sans_observateur, nullptr, places[0]) == sans);
    for (std::size_t numero = 0; numero < places.size(); ++numero) {
      INFO(places[numero].quoi);
      Monde monde;
      Observateur observateur{monde};
      CHECK(simuler(nb_threads, monde, &observateur, places[numero]) == sans);
      if (nb_threads == 1) {
        attendus[numero] = observateur.releves();
      }
      CHECK((observateur.releves() == attendus[numero]));
    }
  }
  for (const Observateur::Releves& releves : attendus) {
    REQUIRE(releves.size() == 10);  // un pas sur deux
    CHECK(releves.front().first == 0);
    CHECK(releves.back().first == 180);
  }
  // Le premier voit l'état de départ, 200 énergies de 1, où qu'il soit inscrit ; le dernier, non.
  CHECK(attendus[0].front().second == 200.0);
  CHECK((attendus[1] == attendus[0]));
  CHECK(attendus[2].front().second != 200.0);
}

TEST_CASE("C11 T10 - hash change par le dernier chiffre d une valeur",
          "[sched][observateur][C11]") {
  // Il passe le dernier : le hash du pas porte sur l'état qu'il vient de changer. Plus tard, les
  // arrondis des pas suivants peuvent effacer un si petit écart.
  constexpr Place place{"passe le dernier", false, 100};
  Monde seul;
  const std::vector<std::uint64_t> sans = simuler(1, seul, nullptr, place);
  Monde monde;
  SystemeDEssai fautif{{.dans_resoudre = [&](const Contexte& contexte) {
    if (contexte.maintenant() == Instant{60}) {
      double& energie = monde.etres.front().energie;
      energie = std::nextafter(energie, std::numeric_limits<double>::infinity());
    }
  }}};
  const std::vector<std::uint64_t> avec = simuler(1, monde, &fautif, place);
  REQUIRE(avec.size() == sans.size());
  for (std::size_t pas = 0; pas < 6; ++pas) {
    INFO("pas " << pas);
    CHECK(avec[pas] == sans[pas]);
  }
  CHECK(avec[6] != sans[6]);  // le pas qui commence à 60
}
