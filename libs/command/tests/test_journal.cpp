// SPDX-License-Identifier: MIT
// Une petite simulation complète, calculée à la main (tranche T0.11, C13) : table J de la fiche.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/command/commandes.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/evenements.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_command.hpp"

namespace {

using namespace alife::command::tests;
using alife::command::AjouterParticule;
using alife::command::Entree;
using alife::command::ModifierParametre;
using alife::command::RetirerParticule;
using alife::command::Simulation;
using alife::metrics::Champ;
using alife::metrics::Evenement;
using alife::metrics::Evenements;
using alife::metrics::Fenetre;
using alife::metrics::Registre;
using alife::metrics::Serie;
using alife::world::Particule;

using Lignes = std::vector<std::string>;

// --- Table J ------------------------------------------------------------------------------------

Depart depart_de_la_table_j() {
  return {.graine = 9,
          .espace = Espace{{8.0F, 8.0F}, Topologie::Tore},
          .parametres = {.vitesse_max = 0.0, .portee_echange = 1.0, .part_echangee = 0.5},
          .energie_totale = Energie{100.0},
          .periode_mouvement = Pas{10},
          .periode_echange = Pas{20}};
}

std::vector<CommandeDatee> commandes_de_la_table_j() {
  const auto ajouter = [](float x, float y, double joules) {
    return AjouterParticule{{x, y}, {}, Energie{joules}};
  };
  return {
      {Instant{0}, ajouter(1.0F, 1.0F, 8.0)},
      {Instant{0}, ajouter(1.5F, 1.0F, 4.0)},
      {Instant{0}, ajouter(9.0F, 1.0F, 1.0)},
      {Instant{5}, ModifierParametre{Parametre::PartEchangee, 1.0}},
      {Instant{20}, ajouter(4.0F, 4.0F, 80.0)},
      {Instant{25}, ajouter(4.0F, 4.0F, 9.0)},
      {Instant{30}, RetirerParticule{IdEntite{1}}},
      {Instant{30}, RetirerParticule{IdEntite{1}}},
      {Instant{40}, ModifierParametre{Parametre::PartEchangee, 2.0}},
  };
}

const Lignes journal_de_la_table_j{
    "0 : ajouter en (1 ; 1), 8 J -> acceptee, particule 1",
    "0 : ajouter en (1.5 ; 1), 4 J -> acceptee, particule 2",
    "0 : ajouter en (9 ; 1), 1 J -> PositionHorsDuMonde",
    "5 : PartEchangee = 1 -> acceptee",
    "20 : ajouter en (4 ; 4), 80 J -> acceptee, particule 3",
    "25 : ajouter en (4 ; 4), 9 J -> ReservoirInsuffisant",
    "30 : retirer 1 -> acceptee, particule 1",
    "30 : retirer 1 -> ParticuleInconnue",
    "40 : PartEchangee = 2 -> ValeurInvalide",
};

// --- Lecture en clair ---------------------------------------------------------------------------

Lignes journal_de(const Simulation& simulation) {
  Lignes lignes;
  for (const Entree& entree : simulation.journal()) {
    lignes.push_back(ecrire(entree));
  }
  return lignes;
}

/// « identifiant : énergie » de chaque particule, puis le réservoir.
Lignes energies_de(const Simulation& simulation) {
  Lignes lignes;
  for (const Particule& une : simulation.monde().particules()) {
    lignes.push_back(ecrire(une.id.valeur) + " : " + ecrire(une.energie.valeur()));
  }
  lignes.push_back("reservoir : " + ecrire(simulation.monde().reservoir().valeur()));
  return lignes;
}

/// Unité et période d'une série, puis chaque mesure : « instant : valeur ».
Lignes serie_de(const Registre& registre, const std::string& nom) {
  const Serie* const serie = registre.serie(nom);
  if (serie == nullptr) {
    return {"aucune serie " + nom};
  }
  Lignes lignes{"en " + serie->definition().unite + " toutes les " +
                ecrire(serie->definition().periode.microsecondes()) + " us"};
  for (const Fenetre& fenetre : serie->fenetres()) {
    lignes.push_back(ecrire(fenetre.debut.microsecondes()) + " : " + ecrire(fenetre.somme));
  }
  return lignes;
}

/// Champs d'un type d'événements, avec leurs unités, puis chaque événement : « instant ; entité ;
/// valeurs ».
Lignes evenements_de(const Registre& registre, const std::string& nom) {
  for (const Evenements& type : registre.evenements()) {
    if (type.definition().nom != nom) {
      continue;
    }
    std::string entete;
    for (const Champ& champ : type.definition().champs) {
      entete += champ.nom + " en " + champ.unite + " ; ";
    }
    Lignes lignes{entete};
    for (std::size_t rang = 0; rang < type.nombre(); ++rang) {
      const Evenement evenement = type.evenement(rang);
      std::string ligne =
          ecrire(evenement.instant.microsecondes()) + " ; " + ecrire(evenement.entite.valeur);
      for (const double valeur : evenement.valeurs) {
        ligne += " ; " + ecrire(valeur);
      }
      lignes.push_back(ligne);
    }
    return lignes;
  }
  return {"aucun type " + nom};
}

/// Les quatre séries et les deux types d'événements de la table J, et rien d'autre.
void verifier_les_mesures(const Registre& registre) {
  CHECK(registre.series().size() == 4);
  CHECK(registre.evenements().size() == 2);
  CHECK(serie_de(registre, "energie_totale") ==
        Lignes{"en J toutes les 10 us", "0 : 100", "10 : 100", "20 : 100", "30 : 100", "40 : 100"});
  CHECK(serie_de(registre, "energie_reservoir") ==
        Lignes{"en J toutes les 10 us", "0 : 88", "10 : 88", "20 : 8", "30 : 14", "40 : 14"});
  CHECK(serie_de(registre, "particules") ==
        Lignes{"en 1 toutes les 10 us", "0 : 2", "10 : 2", "20 : 3", "30 : 2", "40 : 2"});
  CHECK(serie_de(registre, "particules_hors_monde") ==
        Lignes{"en 1 toutes les 10 us", "0 : 0", "10 : 0", "20 : 0", "30 : 0", "40 : 0"});
  const std::string champs = "energie en J ; x en m ; y en m ; ";
  CHECK(evenements_de(registre, "ajout") ==
        Lignes{champs, "0 ; 1 ; 8 ; 1 ; 1", "0 ; 2 ; 4 ; 1.5 ; 1", "20 ; 3 ; 80 ; 4 ; 4"});
  CHECK(evenements_de(registre, "retrait") == Lignes{champs, "30 ; 1 ; 6 ; 1 ; 1"});
}

}  // namespace

TEST_CASE("C13 T11 - table J du debut a la fin", "[command][journal][C13]") {
  Registre registre;
  Simulation simulation{depart_de_la_table_j(), 1, &registre};
  soumettre_tout(simulation, commandes_de_la_table_j());
  // Les trois commandes datées de 0 sont déjà faites.
  CHECK(journal_de(simulation) ==
        Lignes(journal_de_la_table_j.begin(), journal_de_la_table_j.begin() + 3));
  CHECK(energies_de(simulation) == Lignes{"1 : 8", "2 : 4", "reservoir : 88"});

  const auto energies_a = [&](std::int64_t instant) {
    simulation.avancer_jusqua(Instant{instant});
    return energies_de(simulation);
  };
  CHECK(energies_a(1) == Lignes{"1 : 7", "2 : 5", "reservoir : 88"});
  CHECK(energies_a(20) == Lignes{"1 : 7", "2 : 5", "3 : 80", "reservoir : 8"});
  CHECK(energies_a(21) == Lignes{"1 : 6", "2 : 6", "3 : 80", "reservoir : 8"});
  CHECK(energies_a(29) == Lignes{"1 : 6", "2 : 6", "3 : 80", "reservoir : 8"});
  CHECK(energies_a(30) == Lignes{"2 : 6", "3 : 80", "reservoir : 14"});
  CHECK(energies_a(50) == Lignes{"2 : 6", "3 : 80", "reservoir : 14"});
  CHECK(journal_de(simulation) == journal_de_la_table_j);
  CHECK(simulation.monde().parametres().part_echangee == 1.0);
  verifier_les_mesures(registre);

  // En un seul avancement : exactement la même chose.
  Registre autre_registre;
  Simulation d_un_coup{depart_de_la_table_j(), 1, &autre_registre};
  soumettre_tout(d_un_coup, commandes_de_la_table_j());
  d_un_coup.avancer_jusqua(Instant{50});
  CHECK(journal_de(d_un_coup) == journal_de_la_table_j);
  CHECK(energies_de(d_un_coup) == Lignes{"2 : 6", "3 : 80", "reservoir : 14"});
  CHECK(d_un_coup.monde().hash() == simulation.monde().hash());
  verifier_les_mesures(autre_registre);
}
