// SPDX-License-Identifier: MIT
// Rejeu d'une simulation d'après son départ et son journal (tranche T0.11, C15, critère du palier),
// et même simulation avec et sans mesures (C16).

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/simulation.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/evenements.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/world/particules.hpp"
#include "outils_command.hpp"

namespace {

using namespace alife::command::tests;
using alife::command::Entree;
using alife::command::Simulation;
using alife::metrics::Evenements;
using alife::metrics::Registre;
using alife::metrics::Serie;

/// Cinquante avancements de 5 ms : un après chaque pas du mouvement ou de l'échange.
constexpr std::int64_t petit_pas = 5'000;
constexpr std::int64_t nombre_d_avancements = 50;

}  // namespace

TEST_CASE("C15 T11 - rejeu d apres le depart et le journal", "[command][rejeu][C15]") {
  for (const Topologie topologie : deux_topologies) {
    for (std::uint64_t graine = 1501; graine <= 1505; ++graine) {
      CAPTURE(nom_de(topologie), graine);
      const Depart depart = depart_d_essai(graine, topologie);
      // Comme un utilisateur : une commande nouvelle ou deux à chaque avancement, pour tout de
      // suite ou pour plus tard. Une date déjà passée devient maintenant.
      const std::vector<CommandeDatee> commandes = commandes_au_hasard(graine, 60);
      Simulation originale{depart, 1};
      std::vector<std::uint64_t> hash_originaux;
      std::size_t suivante = 0;
      for (std::int64_t numero = 0; numero <= nombre_d_avancements; ++numero) {
        const Instant instant{numero * petit_pas};
        originale.avancer_jusqua(instant);
        for (int fois = 0; fois < 2 && suivante < commandes.size(); ++fois) {
          const CommandeDatee& datee = commandes[suivante];
          originale.soumettre(std::max(datee.instant, instant), datee.commande);
          ++suivante;
        }
        hash_originaux.push_back(originale.monde().hash());
      }
      const std::vector<Entree>& journal = originale.journal();
      REQUIRE(journal.size() == commandes.size());
      CHECK(nombre_de_refus(journal) > 5);
      CHECK(nombre_de_refus(journal) < 40);

      Simulation copie{originale.monde().depart(), 3};
      for (const Entree& entree : journal) {
        copie.soumettre(entree.instant, entree.commande);
      }
      for (std::size_t rang = 0; rang < hash_originaux.size(); ++rang) {
        const Instant instant{static_cast<std::int64_t>(rang) * petit_pas};
        copie.avancer_jusqua(instant);
        CAPTURE(instant.microsecondes());
        REQUIRE(copie.monde().hash() == hash_originaux[rang]);
      }
      CHECK(difference(copie.journal(), journal) == "");

      // Contre-épreuve : sans les commandes, ce n'est pas la même simulation.
      Simulation sans_commande{depart, 1};
      sans_commande.avancer_jusqua(originale.monde().maintenant());
      CHECK(sans_commande.monde().hash() != originale.monde().hash());
    }
  }
}

TEST_CASE("C16 T11 - meme hash avec et sans mesures", "[command][rejeu][C16]") {
  for (const Topologie topologie : deux_topologies) {
    constexpr std::uint64_t graine = 1601;
    const Depart depart = depart_d_essai(graine, topologie);
    const std::vector<CommandeDatee> commandes = commandes_au_hasard(graine, 60);
    std::array<Registre, 2> registres;
    Simulation sans{depart, 1};
    Simulation avec{depart, 1, &registres[0]};
    Simulation sans_a_huit{depart, 8};
    Simulation avec_a_huit{depart, 8, &registres[1]};
    const std::array<Simulation*, 4> toutes{&sans, &avec, &sans_a_huit, &avec_a_huit};
    for (Simulation* const une : toutes) {
      soumettre_tout(*une, commandes);
    }
    for (std::int64_t numero = 0; numero <= nombre_d_avancements; ++numero) {
      const Instant instant{numero * petit_pas};
      for (Simulation* const une : toutes) {
        une->avancer_jusqua(instant);
      }
      CAPTURE(nom_de(topologie), graine, instant.microsecondes());
      REQUIRE(avec.monde().hash() == sans.monde().hash());
      REQUIRE(sans_a_huit.monde().hash() == sans.monde().hash());
      REQUIRE(avec_a_huit.monde().hash() == sans.monde().hash());
    }
    CHECK(difference(avec.journal(), sans.journal()) == "");

    // Les deux registres ont bien tout reçu : une mesure par pas de mouvement, un événement par
    // ajout ou retrait accepté.
    std::size_t acceptes = 0;
    for (const Entree& entree : sans.journal()) {
      acceptes += entree.reponse.entite != IdEntite{} ? 1U : 0U;
    }
    for (const Registre& registre : registres) {
      std::size_t notes = 0;
      for (const Evenements& type : registre.evenements()) {
        notes += type.nombre();
      }
      CHECK(notes == acceptes);
      for (const Serie& serie : registre.series()) {
        CHECK(serie.fenetres().size() == 25);
      }
    }
  }
}
