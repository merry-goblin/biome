// SPDX-License-Identifier: MIT
// Requêtes simultanées (tranche T0.8, C16) : quatre threads interrogent le même index. À lancer
// aussi avec le preset tsan : ThreadSanitizer signale toute écriture dans l'index, même sans effet
// sur les réponses.

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/spatial/space.hpp"
#include "alife/spatial/spatial_index.hpp"
#include "spatial_helpers.hpp"

namespace {

using namespace alife::spatial::tests;
using alife::spatial::Index;
using alife::spatial::Resultat;
using alife::spatial::Topologie;

constexpr std::uint64_t graine = 1608;
constexpr std::size_t nombre_de_threads = 4;

}  // namespace

TEST_CASE("C16 T08 - quatre threads interrogent le meme index", "[spatial][index][C16]") {
  MondeTire tire;
  tire.monde.cotes = {100.0F, 80.0F};
  tire.monde.forme = Topologie::Tore;
  tire.monde.reglages = {20.0F, 2.0F, 2.5F};
  for (std::uint32_t rang = 0; rang < 1000; ++rang) {
    tire.monde.elements.push_back(tirer_element(graine, rang, tire));
  }
  const Index index = construire(tire.monde);

  // Réponses attendues, vérifiées d'abord avec un seul thread.
  std::vector<Requete> requetes;
  std::vector<std::vector<Resultat>> attendus;
  for (std::uint64_t rang = 0; rang < 100; ++rang) {
    requetes.push_back(tirer_requete(graine, rang, tire));
    for (const Sorte sorte : toutes_les_sortes) {
      attendus.push_back(exhaustif(sorte, tire.monde, requetes.back()));
      REQUIRE(demander(sorte, index, requetes.back()) == attendus.back());
    }
  }

  // Aucune assertion Catch2 dans un thread : chacun compte ses différences.
  std::array<int, nombre_de_threads> differences{};
  std::atomic<std::size_t> prets{0};
  std::vector<std::thread> threads;
  for (std::size_t numero = 0; numero < nombre_de_threads; ++numero) {
    threads.emplace_back([&, numero] {
      ++prets;
      while (prets.load() < nombre_de_threads) {
        std::this_thread::yield();
      }
      int faux = 0;
      for (int tour = 0; tour < 3; ++tour) {
        std::size_t rang = 0;
        for (const Requete& requete : requetes) {
          for (const Sorte sorte : toutes_les_sortes) {
            faux += demander(sorte, index, requete) == attendus[rang] ? 0 : 1;
            ++rang;
          }
        }
      }
      differences[numero] = faux;
    });
  }
  for (std::thread& thread : threads) {
    thread.join();
  }
  CHECK(differences == std::array<int, nombre_de_threads>{});
}
