// SPDX-License-Identifier: MIT
// Reports de la revue de T0.9 (tranche T0.10, C12 à C15) : erreurs entre ouvriers (R4), petites
// boucles (R5 et R6), ordonnanceur en erreur au pas 0 et usages en conflit (R7), action donnée par
// le nom d'une fonction (R11). Ces tests passent dès la porte : ils protègent les retouches
// futures.

#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <string>
#include <thread>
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

}  // namespace

// --- C12 : erreurs entre ouvriers ---------------------------------------------------------------

TEST_CASE("C12 T10 - plus petit numero parmi les ouvriers", "[sched][reports][C12]") {
  // Un lot par thread, finis dans l'ordre inverse. Le lot de l'appelant ne lève rien : sa propre
  // erreur, presque toujours celle du lot 0, cacherait une erreur mal choisie entre les ouvriers.
  for (const std::size_t n : {8U, 16U}) {
    for (int passage = 0; passage < 20; ++passage) {
      INFO(n << " threads, passage " << passage);
      Echeance echeance;
      std::atomic<std::size_t> arrives{0};
      std::vector<std::atomic<bool>> finis(n + 1);
      finis[n] = true;
      std::size_t lot_de_l_appelant = n;
      const std::string message = message_d_essai([&] {
        dans_une_phase(n, [&](const Contexte& contexte) {
          const std::thread::id appelant = std::this_thread::get_id();
          contexte.pour_chaque_lot(Decoupage{n, 1}, [&](const Lot& lot) {
            ++arrives;
            echeance.attendre([&] { return arrives == n; });
            echeance.attendre([&] { return finis[lot.numero + 1].load(); });
            // Laisse au lot suivant le temps de sortir pour de bon, avec son erreur.
            std::this_thread::sleep_for(std::chrono::microseconds{200});
            finis[lot.numero] = true;
            if (std::this_thread::get_id() == appelant) {
              lot_de_l_appelant = lot.numero;
              return;
            }
            throw ErreurDEssai{"lot " + std::to_string(lot.numero)};
          });
        });
      });
      REQUIRE_FALSE(echeance.depassee());
      REQUIRE(lot_de_l_appelant < n);
      CHECK(message == (lot_de_l_appelant == 0 ? "lot 1" : "lot 0"));
    }
  }
}

// --- C13 : petites boucles ----------------------------------------------------------------------

TEST_CASE("C13 T10 - moins de lots que de threads", "[sched][reports][C13]") {
  struct Cas {
    std::size_t nb_threads;
    std::size_t lots;
  };
  constexpr std::array<Cas, 5> table{{{3, 2}, {8, 2}, {8, 3}, {8, 7}, {16, 9}}};
  for (const Cas& cas : table) {
    INFO(cas.lots << " lots, " << cas.nb_threads << " threads");
    int reussies = 0;
    dans_une_phase(cas.nb_threads, [&](const Contexte& contexte) {
      while (reussies < 3 && tous_ensemble(contexte, cas.lots)) {
        ++reussies;
      }
    });
    CHECK(reussies == 3);
  }
}

TEST_CASE("C13 T10 - boucle d un seul lot", "[sched][reports][C13]") {
  constexpr std::size_t lots_internes = 16;
  for (const std::size_t nb_threads : nombres_de_threads) {
    INFO(nb_threads << " threads");
    std::atomic<std::size_t> faits{0};
    std::atomic<std::size_t> ailleurs{0};  // dans un autre thread que l'unique lot externe
    bool erreur_attrapee = false;
    bool ensuite_ensemble = false;
    dans_une_phase(nb_threads, [&](const Contexte& contexte) {
      contexte.pour_chaque_lot(Decoupage{1, 1}, [&](const Lot&) {
        const std::thread::id ici = std::this_thread::get_id();
        contexte.pour_chaque_lot(Decoupage{lots_internes, 1}, [&](const Lot&) {
          ++faits;
          ailleurs += std::this_thread::get_id() == ici ? 0U : 1U;
          // Assez long pour qu'un ouvrier appelé à tort ait le temps de prendre un lot.
          std::this_thread::sleep_for(std::chrono::milliseconds{1});
        });
      });
      erreur_attrapee = tous_ensemble(contexte, 1, true);
      ensuite_ensemble = tous_ensemble(contexte, nb_threads);
    });
    CHECK(faits == lots_internes);
    CHECK(ailleurs == 0);
    CHECK(erreur_attrapee);
    CHECK(ensuite_ensemble);
  }
}

// --- C14 : ordonnanceur -------------------------------------------------------------------------

TEST_CASE("C14 T10 - erreur au pas zero", "[sched][reports][C14]") {
  // À l'instant 0, seul l'arrêt peut faire refuser une inscription : le temps n'a pas avancé.
  const SystemeDEssai::Phase lever = [](const Contexte&) { throw ErreurDEssai{"pas 0"}; };
  const std::array<SystemeDEssai::Phases, 3> fautes{
      {{.dans_preparer = lever}, {.dans_resoudre = lever}, {.dans_appliquer = lever}}};
  for (std::size_t phase = 0; phase < fautes.size(); ++phase) {
    INFO("phase " << phase);
    SystemeDEssai fautif{fautes[phase]};
    SystemeDEssai tard{SystemeDEssai::Phases{}};
    Ordonnanceur ordonnanceur{2};
    ordonnanceur.ajouter({.nom = "fautif", .periode = Pas{10}}, fautif);
    CHECK(message_d_essai([&] { ordonnanceur.avancer_jusqua(Instant{100}); }) == "pas 0");
    CHECK(ordonnanceur.maintenant() == Instant{0});
    CHECK(erreur_de([&] { ordonnanceur.ajouter({.nom = "tard", .periode = Pas{10}}, tard); }) ==
          Erreur::Logique);
  }
}

TEST_CASE("C14 T10 - usage en conflit avec chacun des inscrits", "[sched][reports][C14]") {
  struct Inscrit {
    const char* nom;
    Usage usage;
    SystemeDEssai* systeme;
  };
  std::string journal;
  const auto ecrire = [&](char lettre) {
    return SystemeDEssai::Phases{
        .dans_preparer = [&, lettre](const Contexte&) { journal += lettre; }};
  };
  SystemeDEssai zebre{ecrire('z')};
  SystemeDEssai yack{ecrire('y')};
  SystemeDEssai wapiti{ecrire('w')};
  SystemeDEssai nouveau{ecrire('x')};
  const std::array<Inscrit, 3> inscrits{{{"zebre", Usage::PlacementInitial, &zebre},
                                         {"yack", Usage::Mouvement, &yack},
                                         {"wapiti", Usage::BruitNeuronal, &wapiti}}};
  Ordonnanceur ordonnanceur{1};
  for (const Inscrit& inscrit : inscrits) {
    ordonnanceur.ajouter({.nom = inscrit.nom, .periode = Pas{10}, .usages = {inscrit.usage}},
                         *inscrit.systeme);
  }
  for (const Inscrit& inscrit : inscrits) {
    INFO("usage de " << inscrit.nom);
    std::string message;
    CHECK(erreur_de(
              [&] {
                ordonnanceur.ajouter(
                    {.nom = "xerus", .periode = Pas{10}, .usages = {Usage::Climat, inscrit.usage}},
                    nouveau);
              },
              &message) == Erreur::ArgumentInvalide);
    CHECK(message.find(inscrit.nom) != std::string::npos);
  }
  ordonnanceur.ajouter({.nom = "xerus", .periode = Pas{10}, .usages = {Usage::Climat}}, nouveau);
  ordonnanceur.avancer_jusqua(Instant{1});
  CHECK(journal == "zywx");
}

// --- C15 : action donnée par le nom d'une fonction ----------------------------------------------

namespace {

/// Une fonction ordinaire n'a où ranger un résultat que dans une variable globale. Elle lève donc
/// une erreur, qui dit quel lot elle a reçu.
void refuser_a_partir_du_lot_cinq(const Lot& lot) {
  if (lot.numero >= 5) {
    throw ErreurDEssai{"lot " + std::to_string(lot.numero) + ", debut " +
                       std::to_string(lot.debut)};
  }
}

double carre_du_debut(const Lot& lot) {
  return static_cast<double>(lot.debut * lot.debut);
}

}  // namespace

TEST_CASE("C15 T10 - action donnee par le nom d une fonction", "[sched][reports][C15]") {
  const Decoupage lots{16, 2};  // débuts 0, 2, 4… 14
  std::array<std::string, 2> messages{};
  double somme = 0.0;
  dans_une_phase(2, [&](const Contexte& contexte) {
    messages[0] =
        message_d_essai([&] { contexte.pour_chaque_lot(lots, refuser_a_partir_du_lot_cinq); });
    messages[1] =
        message_d_essai([&] { contexte.pour_chaque_lot(lots, &refuser_a_partir_du_lot_cinq); });
    somme = contexte.sommer(lots, 0.0, carre_du_debut);
  });
  CHECK(messages[0] == "lot 5, debut 10");
  CHECK(messages[1] == "lot 5, debut 10");
  CHECK(somme == 560.0);  // 0 + 4 + 16 + 36 + 64 + 100 + 144 + 196
}
