// SPDX-License-Identifier: MIT
// Erreurs (tranche T0.9) : dans les lots et dans les phases (C12), appels interdits depuis un
// système (C14). Types attendus : table E de la fiche de tranche, section 1.

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/temps.hpp"
#include "alife/sched/lots.hpp"
#include "alife/sched/ordonnanceur.hpp"
#include "alife/sched/systeme.hpp"
#include "outils_sched.hpp"

namespace {

using namespace alife::sched::tests;
using alife::sched::Contexte;
using alife::sched::Decoupage;
using alife::sched::Lot;
using alife::sched::Ordonnanceur;

constexpr std::size_t nombre_lots = 64;

/// Ce que lèvent les lots 10, 11 et 63 : trois types différents, dont un qui ne dérive pas de
/// std::exception.
void echouer_si_fautif(std::size_t numero) {
  if (numero == 10) {
    throw ErreurDEssai{"lot 10"};
  }
  if (numero == 11) {
    throw std::logic_error{"lot 11"};
  }
  if (numero == 63) {
    throw 63;
  }
}

/// Trois systèmes : l'un tourne sans erreur, plus souvent ; le deuxième échoue à son pas 2, à
/// l'instant 20 ; le troisième passe après lui.
class SimulationFautive {
 public:
  /// `phase` : 0 preparer, 1 resoudre, 2 appliquer. `erreur` : ce que cette phase fait au pas 2.
  SimulationFautive(std::size_t nb_threads, int phase, SystemeDEssai::Phase erreur)
      : phase_{phase}, erreur_{std::move(erreur)}, ordonnanceur_{nb_threads} {
    ordonnanceur_.ajouter({.nom = "avant", .periode = Pas{5}, .priorite = -1}, avant_);
    ordonnanceur_.ajouter({.nom = "apres", .periode = Pas{10}, .priorite = 1}, apres_);
    ordonnanceur_.ajouter({.nom = "fautif", .periode = Pas{10}}, fautif_);
  }

  void avancer(std::int64_t fin) { ordonnanceur_.avancer_jusqua(Instant{fin}); }

  /// Vérifie, dans le thread du test, l'arrêt définitif à l'instant 20.
  void verifier_arret() {
    CHECK(pas_avant_ == 5);                            // instants 0, 5, 10, 15 et 20
    CHECK(pas_apres_ == 2);                            // instants 0 et 10
    CHECK(phases_ == 2 * 3 + 1 + phase_);              // rien après la phase en erreur
    CHECK(ordonnanceur_.maintenant() == Instant{20});  // et non 1000
    for (const std::int64_t fin : {0, 20, 1000}) {     // quel que soit T
      CHECK(erreur_de([&] { avancer(fin); }) == Erreur::Logique);
    }
    CHECK(erreur_de([&] { ordonnanceur_.ajouter({.nom = "tard", .periode = Pas{1}}, tard_); }) ==
          Erreur::Logique);
    CHECK(ordonnanceur_.maintenant() == Instant{20});
    // Aucun de ces appels refusés n'a fait tourner une phase.
    CHECK(pas_avant_ + pas_apres_ == 7);
    CHECK(phases_ == 2 * 3 + 1 + phase_);
  }

 private:
  SystemeDEssai::Phase phase_du_fautif(int phase) {
    return [this, phase](const Contexte& contexte) {
      ++phases_;
      if (contexte.numero().valeur == 2 && phase == phase_) {
        erreur_(contexte);
      }
    };
  }

  int phase_;
  SystemeDEssai::Phase erreur_;
  int pas_avant_{};
  int pas_apres_{};
  int phases_{};
  SystemeDEssai avant_{{.dans_preparer = [this](const Contexte&) { ++pas_avant_; }}};
  SystemeDEssai apres_{{.dans_preparer = [this](const Contexte&) { ++pas_apres_; }}};
  SystemeDEssai tard_{SystemeDEssai::Phases{}};
  SystemeDEssai fautif_{{phase_du_fautif(0), phase_du_fautif(1), phase_du_fautif(2)}};
  Ordonnanceur ordonnanceur_;
};

}  // namespace

// --- C12 : erreurs ------------------------------------------------------------------------------

TEST_CASE("C12 T09 - trois lots en erreur sur soixante quatre", "[sched][erreurs][C12]") {
  for (const std::size_t nb_threads : nombres_de_threads) {
    for (int passage = 0; passage < 50; ++passage) {
      INFO(nb_threads << " threads, passage " << passage);
      std::array<std::atomic<int>, nombre_lots> faits{};
      const auto lot_fautif = [&](const Lot& lot) {
        ++faits[lot.numero];
        echouer_si_fautif(lot.numero);
      };
      // Tour à tour dans preparer et dans appliquer, avec l'une et l'autre des deux boucles.
      const int phase = passage % 2 == 0 ? 0 : 2;
      const bool somme = passage % 4 >= 2;
      SimulationFautive simulation{
          nb_threads, phase, [&](const Contexte& contexte) {
            const Decoupage lots{nombre_lots, 1};
            if (somme) {
              static_cast<void>(contexte.sommer(lots, 0, [&](const Lot& lot) {
                lot_fautif(lot);
                return 1;
              }));
            } else {
              contexte.pour_chaque_lot(lots, lot_fautif);
            }
          }};
      REQUIRE(message_d_essai([&] { simulation.avancer(1000); }) == "lot 10");
      CHECK(std::all_of(faits.begin(), faits.end(), [](const auto& fois) { return fois == 1; }));
      simulation.verifier_arret();
    }
  }
}

TEST_CASE("C12 T09 - plus petit numero et non premiere erreur", "[sched][erreurs][C12]") {
  // Autant de lots que de threads, tous en erreur, dans l'ordre inverse : chacun attend que le
  // suivant soit sur le point d'échouer.
  for (const std::size_t n : {2U, 8U, 16U}) {
    INFO(n << " threads");
    Echeance echeance;
    std::vector<std::atomic<bool>> passes(n + 1);
    passes[n] = true;
    const std::string message = message_d_essai([&] {
      dans_une_phase(n, [&](const Contexte& contexte) {
        contexte.pour_chaque_lot(Decoupage{n, 1}, [&](const Lot& lot) {
          echeance.attendre([&] { return passes[lot.numero + 1].load(); });
          passes[lot.numero] = true;
          throw ErreurDEssai{"lot " + std::to_string(lot.numero)};
        });
      });
    });
    REQUIRE_FALSE(echeance.depassee());
    CHECK(message == "lot 0");
  }
}

TEST_CASE("C12 T09 - erreur hors d une boucle", "[sched][erreurs][C12]") {
  for (const std::size_t nb_threads : {1U, 8U}) {
    for (const int phase : {0, 1, 2}) {
      INFO(nb_threads << " threads, phase " << phase);
      SimulationFautive simulation{
          nb_threads, phase, [](const Contexte&) { throw ErreurDEssai{"hors d'une boucle"}; }};
      REQUIRE(message_d_essai([&] { simulation.avancer(1000); }) == "hors d'une boucle");
      simulation.verifier_arret();
    }
  }
}

TEST_CASE("C12 T09 - erreur attrapee par le systeme", "[sched][erreurs][C12]") {
  for (const std::size_t nb_threads : nombres_de_threads) {
    INFO(nb_threads << " threads");
    std::string messages;
    int sommes_justes = 0;
    int resoudre = 0;
    SystemeDEssai systeme{
        {.dans_preparer =
             [&](const Contexte& contexte) {
               messages += message_d_essai([&] {
                 contexte.pour_chaque_lot(Decoupage{nombre_lots, 1},
                                          [](const Lot& lot) { echouer_si_fautif(lot.numero); });
               });
               messages += ' ';
             },
         .dans_resoudre = [&](const Contexte&) { ++resoudre; },
         .dans_appliquer =
             [&](const Contexte& contexte) {
               const auto somme =
                   contexte.sommer(Decoupage{nombre_lots, 1}, std::uint64_t{0},
                                   [](const Lot& lot) { return std::uint64_t{lot.numero}; });
               sommes_justes += somme == 2016U ? 1 : 0;  // 0 + 1 + … + 63
             }}};
    Ordonnanceur ordonnanceur{nb_threads};
    ordonnanceur.ajouter({.nom = "prudent", .periode = Pas{10}}, systeme);
    ordonnanceur.avancer_jusqua(Instant{25});
    ordonnanceur.avancer_jusqua(Instant{35});
    CHECK(messages == "lot 10 lot 10 lot 10 lot 10 ");
    CHECK(resoudre == 4);
    CHECK(sommes_justes == 4);
    CHECK(ordonnanceur.maintenant() == Instant{35});
  }
}

// --- C14 : appels interdits ---------------------------------------------------------------------

TEST_CASE("C14 T09 - appels interdits depuis un systeme", "[sched][erreurs][C14]") {
  constexpr std::size_t lots_essayes = 8;
  for (const std::size_t nb_threads : {1U, 8U}) {
    INFO(nb_threads << " threads");
    std::vector<Erreur> depuis_les_phases;
    std::vector<Erreur> boucles_dans_resoudre;
    std::array<Erreur, lots_essayes> ajouter_dans_un_lot{};
    std::array<Erreur, lots_essayes> avancer_dans_un_lot{};
    std::atomic<int> lots_de_resoudre{0};
    int phases = 0;
    std::vector<std::uint64_t> pas;

    SystemeDEssai jamais_inscrit{{.dans_preparer = [&](const Contexte&) { phases += 1000; }}};
    Ordonnanceur* courant = nullptr;
    const auto ajouter = [&] {
      return erreur_de(
          [&] { courant->ajouter({.nom = "jamais", .periode = Pas{1}}, jamais_inscrit); });
    };
    const auto avancer = [&] { return erreur_de([&] { courant->avancer_jusqua(Instant{1000}); }); };
    // Au pas 0, maintenant() vaut 0 : le refus d'ajouter vient donc bien de l'avancement. Le nombre
    // de phases arrête la récursion d'un ordonnanceur qui accepterait d'avancer. Au pas 1,
    // l'instant visé est passé.
    const auto essayer = [&](const Contexte& contexte) {
      if (contexte.numero().valeur == 0 && ++phases <= 3) {
        depuis_les_phases.push_back(ajouter());
        depuis_les_phases.push_back(avancer());
        // Inscription fautive en plus : le moment l'emporte sur les arguments.
        depuis_les_phases.push_back(
            erreur_de([&] { courant->ajouter({.nom = "", .periode = Pas{1}}, jamais_inscrit); }));
      }
      if (contexte.numero().valeur == 1) {
        depuis_les_phases.push_back(erreur_de([&] { courant->avancer_jusqua(Instant{5}); }));
      }
    };
    SystemeDEssai systeme{
        {.dans_preparer = essayer,
         .dans_resoudre =
             [&](const Contexte& contexte) {
               essayer(contexte);
               for (const std::size_t elements : {0U, 8U}) {
                 const Decoupage lots{elements, 1};
                 boucles_dans_resoudre.push_back(erreur_de([&] {
                   contexte.pour_chaque_lot(lots, [&](const Lot&) { ++lots_de_resoudre; });
                 }));
                 boucles_dans_resoudre.push_back(erreur_de([&] {
                   static_cast<void>(contexte.sommer(lots, 0, [&](const Lot&) {
                     ++lots_de_resoudre;
                     return 1;
                   }));
                 }));
               }
             },
         .dans_appliquer =
             [&](const Contexte& contexte) {
               essayer(contexte);
               pas.push_back(contexte.numero().valeur);
               if (contexte.numero().valeur == 0 && pas.size() == 1) {
                 contexte.pour_chaque_lot(Decoupage{lots_essayes, 1}, [&](const Lot& lot) {
                   ajouter_dans_un_lot[lot.numero] = ajouter();
                   avancer_dans_un_lot[lot.numero] = avancer();
                 });
               }
             }}};
    Ordonnanceur ordonnanceur{nb_threads};
    courant = &ordonnanceur;
    ordonnanceur.ajouter({.nom = "curieux", .periode = Pas{10}}, systeme);
    ordonnanceur.avancer_jusqua(Instant{11});

    // Le système a attrapé tous ces refus : la simulation continue, sans pas refait ni perdu.
    CHECK(depuis_les_phases == std::vector<Erreur>(12, Erreur::Logique));
    CHECK(boucles_dans_resoudre == std::vector<Erreur>(8, Erreur::Logique));
    CHECK(lots_de_resoudre == 0);
    const auto refuse = [](Erreur erreur) { return erreur == Erreur::Logique; };
    CHECK(std::all_of(ajouter_dans_un_lot.begin(), ajouter_dans_un_lot.end(), refuse));
    CHECK(std::all_of(avancer_dans_un_lot.begin(), avancer_dans_un_lot.end(), refuse));
    CHECK(pas == std::vector<std::uint64_t>{0, 1});
    CHECK(phases == 3);
    CHECK(ordonnanceur.maintenant() == Instant{11});
    ordonnanceur.avancer_jusqua(Instant{21});
    CHECK(pas == std::vector<std::uint64_t>{0, 1, 2});
  }
}
