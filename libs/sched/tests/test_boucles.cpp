// SPDX-License-Identifier: MIT
// Boucles par lots (tranche T0.9) : chaque lot une fois (C6), parallélisme réel (C7), boucle lancée
// depuis un lot (C13). Chaque boucle tourne dans une phase d'un système ; les lots rangent leurs
// résultats, vérifiés ensuite par le test.

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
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

// --- C6 : chaque lot une fois -------------------------------------------------------------------

TEST_CASE("C6 T09 - chaque lot une fois et tout fini au retour", "[sched][boucles][C6]") {
  struct Compte {
    std::size_t boucles{};
    std::size_t lots_attendus{};
    std::size_t lots_faits{};      ///< au retour de la boucle
    std::size_t lots_conformes{};  ///< reçus une seule fois, avec les bornes de Decoupage
    std::size_t hors_appelant{};  ///< phases, et lots s'il n'y a qu'un thread, dans un autre thread
  };
  for (const std::size_t nb_threads : nombres_de_threads) {
    INFO(nb_threads << " threads");
    const std::thread::id appelant = std::this_thread::get_id();
    Compte compte;

    const auto une_boucle = [&](const Contexte& contexte, const Decoupage& decoupage) {
      const std::size_t nombre = decoupage.nombre_lots();
      std::vector<std::atomic<int>> recus(nombre);
      std::atomic<std::size_t> faits{0};
      std::atomic<std::size_t> ailleurs{0};
      contexte.pour_chaque_lot(decoupage, [&](const Lot& lot) {
        ailleurs += std::this_thread::get_id() == appelant ? 0U : 1U;
        if (lot.numero < nombre && lot == decoupage.lot(lot.numero)) {
          ++recus[lot.numero];
        }
        if (lot.numero + 16 >= nombre) {
          std::this_thread::yield();  // derniers lots retardés : un retour trop tôt se verrait
        }
        ++faits;
      });
      compte.lots_faits += faits;
      ++compte.boucles;
      compte.lots_attendus += nombre;
      compte.lots_conformes += static_cast<std::size_t>(
          std::count_if(recus.begin(), recus.end(), [](const auto& fois) { return fois == 1; }));
      compte.hors_appelant += nb_threads == 1 ? ailleurs.load() : 0U;
    };
    const auto toutes_les_boucles = [&](const Contexte& contexte) {
      compte.hors_appelant += std::this_thread::get_id() == appelant ? 0U : 1U;
      for (const std::size_t elements : {0U, 1U, 7U, 8U, 9U, 1000U}) {
        for (const std::size_t taille : {1U, 8U, 5000U}) {
          une_boucle(contexte, Decoupage{elements, taille});
        }
      }
    };
    SystemeDEssai systeme{{.dans_preparer = toutes_les_boucles,
                           .dans_resoudre =
                               [&](const Contexte&) {
                                 compte.hors_appelant +=
                                     std::this_thread::get_id() == appelant ? 0U : 1U;
                               },
                           .dans_appliquer = toutes_les_boucles}};
    Ordonnanceur ordonnanceur{nb_threads};
    ordonnanceur.ajouter({.nom = "essai", .periode = Pas{1}}, systeme);
    ordonnanceur.avancer_jusqua(Instant{1});

    CHECK(compte.boucles == 36);
    // Par phase : 1 025 lots d'un élément, 130 lots de huit, 5 lots de cinq mille.
    CHECK(compte.lots_attendus == 2U * (1025U + 130U + 5U));
    CHECK(compte.lots_faits == compte.lots_attendus);
    CHECK(compte.lots_conformes == compte.lots_attendus);
    CHECK(compte.hors_appelant == 0);
  }
}

// --- C7 : parallélisme réel ---------------------------------------------------------------------

namespace {

/// Boucle de n lots où chacun attend l'arrivée de tous les autres. Rend vrai s'ils se sont trouvés
/// tous ensemble. `erreur` : tous les lots lèvent ensuite une erreur, attrapée ici.
bool tous_ensemble(const Contexte& contexte, std::size_t n, bool erreur = false) {
  Echeance echeance;
  std::atomic<std::size_t> arrives{0};
  try {
    contexte.pour_chaque_lot(Decoupage{n, 1}, [&](const Lot&) {
      ++arrives;
      echeance.attendre([&] { return arrives == n; });
      if (erreur) {
        throw ErreurDEssai{"rendez-vous"};
      }
    });
  } catch (const ErreurDEssai&) {
    return erreur && !echeance.depassee();
  }
  return !erreur && !echeance.depassee();
}

}  // namespace

TEST_CASE("C7 T09 - autant de lots en cours que de threads", "[sched][boucles][C7]") {
  for (const std::size_t n : {2U, 8U, 16U}) {
    INFO(n << " threads");
    int reussies = 0;
    dans_une_phase(n, [&](const Contexte& contexte) {
      // Trois boucles, une boucle en erreur, une dernière. La première qui échoue arrête l'essai.
      for (const bool erreur : {false, false, false, true, false}) {
        if (!tous_ensemble(contexte, n, erreur)) {
          return;
        }
        ++reussies;
      }
    });
    REQUIRE(reussies == 5);
  }
}

TEST_CASE("C7 T09 - jamais plus de lots en cours que de threads", "[sched][boucles][C7]") {
  for (const std::size_t n : nombres_de_threads) {
    INFO(n << " threads");
    std::atomic<std::size_t> arrives{0};
    std::atomic<std::size_t> en_cours{0};
    std::atomic<std::size_t> maximum{0};
    dans_une_phase(n, [&](const Contexte& contexte) {
      contexte.pour_chaque_lot(Decoupage{4 * n, 1}, [&](const Lot&) {
        const std::size_t ici = ++en_cours;
        std::size_t vu = maximum;
        while (vu < ici && !maximum.compare_exchange_weak(vu, ici)) {
        }
        // Les lots durent, surtout les premiers : un thread de trop a le temps d'en commencer un.
        const int duree = ++arrives <= n ? 100 : 20;
        for (int tour = 0; tour < duree; ++tour) {
          std::this_thread::yield();
        }
        --en_cours;
      });
    });
    CHECK(arrives == 4 * n);
    CHECK(maximum <= n);
  }
}

// --- C13 : boucle dans un lot -------------------------------------------------------------------

namespace {

constexpr std::size_t lots_externes = 32;
constexpr std::size_t lots_internes = 8;

/// Nombre sans structure particulière, d'ordre de grandeur variable, propre à un élément interne.
double nombre_interne(std::size_t externe, std::size_t element) {
  const auto a = static_cast<double>(externe + 1);
  const auto b = static_cast<double>(element + 1);
  return a / (b * b * b);
}

double partiel_interne(std::size_t externe, const Lot& lot) {
  double partiel = 0.0;
  for (std::size_t element = lot.debut; element < lot.fin; ++element) {
    partiel += nombre_interne(externe, element);
  }
  return partiel;
}

/// Formule du contrat de sommer, pour 100 éléments par lots de 7 et un départ de 0,1.
double somme_interne_attendue(std::size_t externe) {
  double somme = 0.1;
  for (std::size_t debut = 0; debut < 100; debut += 7) {
    somme =
        somme + partiel_interne(externe, Lot{0, debut, (std::min)(debut + 7, std::size_t{100})});
  }
  return somme;
}

}  // namespace

TEST_CASE("C13 T09 - boucles lancees depuis un lot", "[sched][boucles][C13]") {
  struct Releve {
    double premiere_somme{};
    double derniere_somme{};
    std::size_t cases_justes{};
    std::size_t ailleurs{};  ///< lots internes exécutés dans un autre thread que le lot externe
  };
  for (const std::size_t nb_threads : nombres_de_threads) {
    INFO(nb_threads << " threads");
    std::array<Releve, lots_externes> releves{};
    dans_une_phase(nb_threads, [&](const Contexte& contexte) {
      contexte.pour_chaque_lot(Decoupage{lots_externes, 1}, [&](const Lot& externe) {
        const std::thread::id ici = std::this_thread::get_id();
        Releve releve;
        const auto sommer = [&] {
          return contexte.sommer(Decoupage{100, 7}, 0.1, [&](const Lot& interne) {
            releve.ailleurs += std::this_thread::get_id() == ici ? 0U : 1U;
            return partiel_interne(externe.numero, interne);
          });
        };
        releve.premiere_somme = sommer();
        // Chaque lot interne lance lui-même une boucle : le troisième niveau suit la même règle.
        std::array<std::size_t, 9> cases{};
        contexte.pour_chaque_lot(Decoupage{cases.size(), 2}, [&](const Lot& interne) {
          releve.ailleurs += std::this_thread::get_id() == ici ? 0U : 1U;
          for (std::size_t rang = interne.debut; rang < interne.fin; ++rang) {
            cases[rang] = contexte.sommer(Decoupage{rang, 3}, externe.numero,
                                          [](const Lot& lot) { return lot.fin - lot.debut; });
          }
        });
        for (std::size_t rang = 0; rang < cases.size(); ++rang) {
          releve.cases_justes += cases[rang] == externe.numero + rang ? 1U : 0U;
        }
        releve.derniere_somme = sommer();
        releves[externe.numero] = releve;
      });
    });
    std::size_t sommes_justes = 0;
    std::size_t cases_justes = 0;
    std::size_t ailleurs = 0;
    for (std::size_t numero = 0; numero < lots_externes; ++numero) {
      const double attendue = somme_interne_attendue(numero);
      sommes_justes += releves[numero].premiere_somme == attendue ? 1U : 0U;
      sommes_justes += releves[numero].derniere_somme == attendue ? 1U : 0U;
      cases_justes += releves[numero].cases_justes;
      ailleurs += releves[numero].ailleurs;
    }
    CHECK(sommes_justes == 2 * lots_externes);
    CHECK(cases_justes == 9 * lots_externes);
    CHECK(ailleurs == 0);
  }
}

TEST_CASE("C13 T09 - erreurs dans des boucles lancees depuis un lot", "[sched][boucles][C13]") {
  for (const std::size_t nb_threads : nombres_de_threads) {
    INFO(nb_threads << " threads");
    std::array<std::atomic<int>, lots_externes> internes_faits{};
    std::array<std::atomic<int>, lots_externes> suites{};  // lots externes allés jusqu'au bout
    const std::string message = message_d_essai([&] {
      dans_une_phase(nb_threads, [&](const Contexte& contexte) {
        contexte.pour_chaque_lot(Decoupage{lots_externes, 1}, [&](const Lot& externe) {
          const std::size_t numero = externe.numero;
          const bool en_erreur = numero == 5 || numero == 6 || numero == 20;
          contexte.pour_chaque_lot(Decoupage{lots_internes, 1}, [&](const Lot& interne) {
            ++internes_faits[numero];
            if (en_erreur && interne.numero >= 3) {
              throw ErreurDEssai{"lot " + std::to_string(numero) + ", lot interne " +
                                 std::to_string(interne.numero)};
            }
          });
          ++suites[numero];
        });
      });
    });
    CHECK(message == "lot 5, lot interne 3");
    CHECK(std::all_of(internes_faits.begin(), internes_faits.end(),
                      [](const auto& faits) { return faits == static_cast<int>(lots_internes); }));
    CHECK(std::count_if(suites.begin(), suites.end(), [](const auto& fois) { return fois == 1; }) ==
          29);
  }
}
