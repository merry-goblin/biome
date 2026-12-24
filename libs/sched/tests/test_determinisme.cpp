// SPDX-License-Identifier: MIT
// Même résultat avec 1, 2, 8 et 16 threads (tranche T0.9) : hash d'une petite simulation (C9),
// identifiants des nouveau-nés (C10), vie des threads et ordonnanceurs simultanés (C15).

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <thread>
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

// --- Petite simulation de C9 --------------------------------------------------------------------
// Un millier d'êtres rangés par identifiant. Tout ce qui peut dépendre des threads s'y trouve : une
// somme en flottant qui agit sur chacun, des tirages, des transferts entre voisins, des naissances.

struct Etre {
  IdEntite id{};
  double energie{};
};

struct Population {
  GenerateurIds identifiants{};
  std::vector<Etre> etres{};
  double bilan{};
};

/// Horloge de 10 ms : chacun gagne au hasard, et se rapproche de la moyenne de tous.
class Croissance final : public Systeme {
 public:
  Croissance(Population& population, std::uint64_t graine, std::size_t taille_lot)
      : population_{&population}, aleatoire_{graine}, taille_lot_{taille_lot} {}

  void preparer(const Contexte& contexte) override {
    const std::vector<Etre>& etres = population_->etres;
    const Decoupage lots{etres.size(), taille_lot_};
    const double total = contexte.sommer(lots, 0.0, [&](const Lot& lot) {
      double partiel = 0.0;
      for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
        partiel += etres[rang].energie;
      }
      return partiel;
    });
    moyenne_ = total / static_cast<double>(etres.size());
    population_->bilan += total;
  }

  void appliquer(const Contexte& contexte) override {
    std::vector<Etre>& etres = population_->etres;
    contexte.pour_chaque_lot(Decoupage{etres.size(), taille_lot_}, [&](const Lot& lot) {
      for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
        Etre& etre = etres[rang];
        FluxAleatoire flux = aleatoire_.flux(etre.id, Usage{240}, contexte.numero());
        etre.energie = 0.9 * etre.energie + 0.1 * moyenne_ + flux.uniforme() / 3.0;
      }
    });
  }

 private:
  Population* population_;
  Aleatoire aleatoire_;
  std::size_t taille_lot_;
  double moyenne_{};
};

/// Horloge de 15 ms : chacun donne une part de son énergie à un voisin ; quelques naissances.
class Echange final : public Systeme {
 public:
  Echange(Population& population, std::uint64_t graine, std::size_t taille_lot)
      : population_{&population}, aleatoire_{graine}, taille_lot_{taille_lot} {}

  void preparer(const Contexte& contexte) override {
    const std::vector<Etre>& etres = population_->etres;
    const Decoupage lots{etres.size(), taille_lot_};
    cases_.assign(lots.nombre_lots(), {});
    contexte.pour_chaque_lot(lots, [&](const Lot& lot) {
      Intentions& intentions = cases_[lot.numero];
      for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
        const Etre& etre = etres[rang];
        FluxAleatoire flux = aleatoire_.flux(etre.id, Usage{241}, contexte.numero());
        const std::size_t voisin = (rang + 1 + flux.entier(5)) % etres.size();
        intentions.transferts.push_back({rang, voisin, etre.energie * flux.uniforme() / 7.0});
        if (flux.bernoulli(0.01)) {
          intentions.parents.push_back(rang);
        }
      }
    });
  }

  void resoudre(const Contexte& /*contexte*/) override {
    std::vector<Etre>& etres = population_->etres;
    for (const Intentions& intentions : cases_) {
      for (const Transfert& transfert : intentions.transferts) {
        etres[transfert.donneur].energie -= transfert.quantite;
        etres[transfert.receveur].energie += transfert.quantite;
      }
    }
    for (const Intentions& intentions : cases_) {
      for (const std::size_t parent : intentions.parents) {
        const double moitie = etres[parent].energie / 2.0;
        etres[parent].energie = moitie;
        etres.push_back({population_->identifiants.suivant(), moitie});
      }
    }
  }

 private:
  struct Transfert {
    std::size_t donneur{};
    std::size_t receveur{};
    double quantite{};
  };
  struct Intentions {
    std::vector<Transfert> transferts{};
    std::vector<std::size_t> parents{};
  };

  Population* population_;
  Aleatoire aleatoire_;
  std::size_t taille_lot_;
  std::vector<Intentions> cases_{};
};

constexpr std::size_t population_initiale = 1000;
constexpr std::size_t lots_de_reference = 64;

struct Bilan {
  std::uint64_t hash{};
  std::size_t nombre{};
};

/// Simulation de 0,2 s : 20 pas de croissance, 14 pas d'échange.
Bilan simuler(std::uint64_t graine, std::size_t nb_threads, std::size_t taille_lot) {
  Population population;
  for (std::size_t rang = 0; rang < population_initiale; ++rang) {
    population.etres.push_back(
        {population.identifiants.suivant(), 1.0 / static_cast<double>(rang + 1)});
  }
  Croissance croissance{population, graine, taille_lot};
  Echange echange{population, graine, taille_lot};
  Ordonnanceur ordonnanceur{nb_threads};
  ordonnanceur.ajouter({.nom = "echange", .periode = Pas{15'000}, .usages = {Usage{241}}}, echange);
  ordonnanceur.ajouter(
      {.nom = "croissance", .periode = Pas{10'000}, .priorite = -1, .usages = {Usage{240}}},
      croissance);
  ordonnanceur.avancer_jusqua(Instant{200'000});

  HacheurEtat hacheur;
  hacheur.ajouter(population.bilan);
  hacheur.ajouter(population.etres.size());
  for (const Etre& etre : population.etres) {
    hacheur.ajouter(etre.id.valeur);
    hacheur.ajouter(etre.energie);
  }
  return {hacheur.valeur(), population.etres.size()};
}

}  // namespace

// --- C9 : hash identique ------------------------------------------------------------------------

TEST_CASE("C9 T09 - meme hash avec 1 2 8 et 16 threads", "[sched][determinisme][C9]") {
  constexpr std::uint64_t graine = 909;
  const Bilan reference = simuler(graine, 1, lots_de_reference);
  CHECK(reference.nombre > population_initiale);  // il y a eu des naissances
  for (const std::size_t nb_threads : nombres_de_threads) {
    for (int passage = 0; passage < 3; ++passage) {
      INFO(nb_threads << " threads, passage " << passage);
      CHECK(simuler(graine, nb_threads, lots_de_reference).hash == reference.hash);
    }
  }
  // Contre-épreuve : le hash voit une différence aussi petite que les derniers chiffres d'une
  // somme, et les naissances sont les mêmes.
  const Bilan autres_lots = simuler(graine, 1, 50);
  CHECK(autres_lots.hash != reference.hash);
  CHECK(autres_lots.nombre == reference.nombre);
}

// --- C10 : naissances ---------------------------------------------------------------------------

namespace {

/// Un nouveau-né et son parent.
using Naissance = std::pair<std::uint64_t, std::uint64_t>;

constexpr std::uint64_t graine_naissances = 1009;
constexpr std::uint64_t generations = 4;

/// Nombre d'enfants de cet être à ce pas : aucun quatre fois sur cinq, sinon un ou deux.
std::uint32_t enfants(IdEntite parent, NumeroPas pas) {
  FluxAleatoire flux = Aleatoire{graine_naissances}.flux(parent, Usage::Essai, pas);
  return flux.bernoulli(0.2) ? 1U + flux.entier(2) : 0U;
}

/// Naissances attendues, sans ordonnanceur ni lots : les parents un par un, par identifiant.
std::vector<Naissance> naissances_naives() {
  std::vector<Naissance> naissances;
  std::uint64_t dernier = population_initiale;
  for (std::uint64_t pas = 0; pas < generations; ++pas) {
    const std::uint64_t dernier_parent = dernier;
    for (std::uint64_t parent = 1; parent <= dernier_parent; ++parent) {
      for (std::uint32_t reste = enfants(IdEntite{parent}, NumeroPas{pas}); reste > 0; --reste) {
        naissances.emplace_back(++dernier, parent);
      }
    }
  }
  return naissances;
}

std::vector<Naissance> naissances_par_lots(std::size_t nb_threads, std::size_t taille_lot) {
  GenerateurIds identifiants;
  std::vector<IdEntite> etres;
  for (std::size_t rang = 0; rang < population_initiale; ++rang) {
    etres.push_back(identifiants.suivant());
  }
  std::vector<std::vector<IdEntite>> cases;  // parents des nouveau-nés, une case par lot
  std::vector<Naissance> naissances;
  SystemeDEssai reproduction{
      {.dans_preparer =
           [&](const Contexte& contexte) {
             const Decoupage lots{etres.size(), taille_lot};
             cases.assign(lots.nombre_lots(), {});
             contexte.pour_chaque_lot(lots, [&](const Lot& lot) {
               for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
                 const std::uint32_t nombre = enfants(etres[rang], contexte.numero());
                 cases[lot.numero].insert(cases[lot.numero].end(), nombre, etres[rang]);
               }
             });
           },
       .dans_resoudre =
           [&](const Contexte&) {
             for (const std::vector<IdEntite>& parents : cases) {
               for (const IdEntite parent : parents) {
                 etres.push_back(identifiants.suivant());
                 naissances.emplace_back(etres.back().valeur, parent.valeur);
               }
             }
           }}};
  Ordonnanceur ordonnanceur{nb_threads};
  ordonnanceur.ajouter({.nom = "reproduction", .periode = Pas{1000}, .usages = {Usage::Essai}},
                       reproduction);
  ordonnanceur.avancer_jusqua(Instant{4000});
  return naissances;
}

}  // namespace

TEST_CASE("C10 T09 - memes nouveau nes pour tous les threads et tous les lots",
          "[sched][determinisme][C10]") {
  const std::vector<Naissance> attendues = naissances_naives();
  CHECK(attendues.size() > 1000);
  for (const std::size_t nb_threads : nombres_de_threads) {
    for (const std::size_t taille_lot : {1U, 7U, 64U, 1000U, 5000U}) {
      INFO(nb_threads << " threads, lots de " << taille_lot);
      const std::vector<Naissance> obtenues = naissances_par_lots(nb_threads, taille_lot);
      CHECK(obtenues.size() == attendues.size());
      CHECK((obtenues == attendues));  // sans afficher les deux listes
    }
  }
}

// --- C15 : vie et endurance ---------------------------------------------------------------------

// Passe dès la porte.
TEST_CASE("C15 T09 - cinquante ordonnanceurs crees sans servir", "[sched][determinisme][C15]") {
  int crees = 0;
  for (int tour = 0; tour < 50; ++tour) {
    const Ordonnanceur ordonnanceur{16};
    ++crees;
  }
  CHECK(crees == 50);
}

TEST_CASE("C15 T09 - trois mille boucles tres courtes", "[sched][determinisme][C15]") {
  constexpr std::size_t boucles = 3000;
  constexpr std::size_t lots_max = 9;
  std::size_t justes = 0;
  dans_une_phase(8, [&](const Contexte& contexte) {
    for (std::size_t boucle = 0; boucle < boucles; ++boucle) {
      // Données locales à ce tour, à la même adresse qu'au tour précédent : un ouvrier en retard
      // d'une boucle y écrirait.
      std::array<std::size_t, lots_max> cases{};
      const std::size_t nombre = boucle % (lots_max + 1);
      contexte.pour_chaque_lot(Decoupage{nombre, 1},
                               [&](const Lot& lot) { cases[lot.numero] += boucle + lot.numero; });
      bool juste = true;
      for (std::size_t numero = 0; numero < lots_max; ++numero) {
        juste = juste && cases[numero] == (numero < nombre ? boucle + numero : 0U);
      }
      justes += juste ? 1U : 0U;
    }
  });
  CHECK(justes == boucles);
}

TEST_CASE("C15 T09 - quatre ordonnanceurs dans quatre threads", "[sched][determinisme][C15]") {
  constexpr std::array<std::uint64_t, 4> graines{909, 910, 911, 912};
  std::array<std::uint64_t, graines.size()> attendus{};
  for (std::size_t numero = 0; numero < graines.size(); ++numero) {
    attendus[numero] = simuler(graines[numero], 1, lots_de_reference).hash;
  }
  std::array<std::array<std::uint64_t, 3>, graines.size()> obtenus{};
  std::array<std::string, graines.size()> erreurs{};
  {
    std::vector<std::jthread> threads;
    for (std::size_t numero = 0; numero < graines.size(); ++numero) {
      threads.emplace_back([&, numero] {
        // Une erreur qui sortirait d'ici arrêterait tout le programme.
        erreurs[numero] = message_d_essai([&] {
          for (std::uint64_t& hash : obtenus[numero]) {
            hash = simuler(graines[numero], 4, lots_de_reference).hash;
          }
        });
      });
    }
  }
  for (std::size_t numero = 0; numero < graines.size(); ++numero) {
    INFO("ordonnanceur " << numero);
    CHECK(erreurs[numero] == "aucune erreur");
    for (const std::uint64_t hash : obtenus[numero]) {
      CHECK(hash == attendus[numero]);
    }
  }
}
