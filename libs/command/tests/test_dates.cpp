// SPDX-License-Identifier: MIT
// Dates des commandes (tranche T0.11) : table D, date exacte (C11, critère du palier) ; ordre des
// commandes (C12) ; dates refusées (C14).

#include <algorithm>
#include <array>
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
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_command.hpp"

namespace {

using namespace alife::command::tests;
using alife::command::AjouterParticule;
using alife::command::Commande;
using alife::command::Entree;
using alife::command::ModifierParametre;
using alife::command::RetirerParticule;
using alife::command::Simulation;
using alife::metrics::Registre;
using alife::world::MondeParticules;

/// Monde de la table D : un pas de 0,5 s, sans hasard.
Depart depart_de_la_table_d() {
  return {.graine = 4,
          .espace = Espace{{8.0F, 8.0F}, Topologie::Tore},
          .parametres = {.vitesse_max = 10.0, .agitation = 0.0},
          .energie_totale = Energie{10.0},
          .periode_mouvement = Pas{500'000}};
}

/// Un ajout en (1 ; 1), à 2 m/s vers la droite : 1 m par pas.
const Commande lancer = AjouterParticule{{1.0F, 1.0F}, {2.0F, 0.0F}, Energie{1.0}};

/// Une ligne de la table D : date de la commande, puis position x à 2 s et à 2,5 s.
struct LigneD {
  std::int64_t date;
  float x_a_2_s;  ///< 0 : absente
  float x_a_2_5_s;
};

/// Position x de la seule particule ; 0 s'il n'y en a pas.
float x_de(const Simulation& simulation) {
  const auto particules = simulation.monde().particules();
  return particules.size() == 1 ? particules.front().position.x : 0.0F;
}

/// Date, en microsecondes, du seul événement « ajout » du registre ; -1 s'il n'y en a pas un seul.
std::int64_t date_de_l_ajout(const Registre& registre) {
  for (const alife::metrics::Evenements& type : registre.evenements()) {
    if (type.definition().nom == "ajout" && type.nombre() == 1) {
      return type.evenement(0).instant.microsecondes();
    }
  }
  return -1;
}

/// Après la dernière date de commandes_au_hasard.
constexpr Instant fin_des_essais{250'000};
constexpr std::int64_t petit_pas = 5'000;

}  // namespace

TEST_CASE("C11 T11 - table D date exacte", "[command][dates][C11]") {
  constexpr std::array<LigneD, 9> table_d{{{0, 5.0F, 6.0F},
                                           {1, 4.0F, 5.0F},
                                           {500'000, 4.0F, 5.0F},
                                           {500'001, 3.0F, 4.0F},
                                           {750'000, 3.0F, 4.0F},
                                           {1'500'000, 2.0F, 3.0F},
                                           {1'500'001, 1.0F, 2.0F},
                                           {2'000'000, 1.0F, 2.0F},
                                           {2'000'001, 0.0F, 1.0F}}};
  for (const LigneD& ligne : table_d) {
    CAPTURE(ligne.date);
    const Instant date{ligne.date};
    Registre registre;
    Simulation simulation{depart_de_la_table_d(), 1, &registre};
    simulation.soumettre(date, lancer);
    simulation.avancer_jusqua(Instant{2'000'000});
    const bool absente = ligne.date > 2'000'000;
    CHECK(x_de(simulation) == ligne.x_a_2_s);
    CHECK(simulation.monde().particules().size() == (absente ? 0U : 1U));
    CHECK(simulation.journal().size() == (absente ? 0U : 1U));
    CHECK(simulation.monde().maintenant() == Instant{2'000'000});

    simulation.avancer_jusqua(Instant{2'500'000});
    CHECK(x_de(simulation) == ligne.x_a_2_5_s);
    CHECK(simulation.monde().maintenant() == Instant{2'500'000});
    const Entree attendue{date, lancer, {Refus::Aucun, IdEntite{1}}};
    CHECK(difference(simulation.journal(), {attendue}) == "");
    // Le monde lui-même était à cet instant exact, et non au début du pas suivant.
    CHECK(date_de_l_ajout(registre) == ligne.date);
  }
}

TEST_CASE("C12 T11 - ordre des appels a date egale", "[command][dates][C12]") {
  Simulation simulation{depart_de_la_table_d(), 1};  // 10 J au réservoir
  const auto soumettre = [&](std::int64_t date, const Commande& commande) {
    simulation.soumettre(Instant{date}, commande);
  };
  const auto ajouter = [](double joules) {
    return AjouterParticule{{4.0F, 4.0F}, {}, Energie{joules}};
  };
  soumettre(9, RetirerParticule{IdEntite{1}});
  soumettre(7, ajouter(6.0));
  soumettre(9, RetirerParticule{IdEntite{1}});
  soumettre(7, ajouter(5.0));
  soumettre(8, ajouter(2.0));
  soumettre(7, ajouter(3.0));
  soumettre(8, ajouter(1.0));
  soumettre(9, ModifierParametre{Parametre::Agitation, 0.25});
  CHECK(simulation.journal().empty());
  simulation.avancer_jusqua(Instant{8});
  // Même date que des commandes qui attendent déjà : après elles, donc après le retrait qui rend
  // 6 J au réservoir.
  soumettre(9, ajouter(5.5));
  soumettre(9, ModifierParametre{Parametre::Agitation, 0.75});
  simulation.avancer_jusqua(Instant{100});

  std::vector<std::string> lignes;
  for (const Entree& entree : simulation.journal()) {
    lignes.push_back(ecrire(entree));
  }
  CHECK(lignes == std::vector<std::string>{
                      "7 : ajouter en (4 ; 4), 6 J -> acceptee, particule 1",
                      "7 : ajouter en (4 ; 4), 5 J -> ReservoirInsuffisant",
                      "7 : ajouter en (4 ; 4), 3 J -> acceptee, particule 2",
                      "8 : ajouter en (4 ; 4), 2 J -> ReservoirInsuffisant",
                      "8 : ajouter en (4 ; 4), 1 J -> acceptee, particule 3",
                      "9 : retirer 1 -> acceptee, particule 1",
                      "9 : retirer 1 -> ParticuleInconnue",
                      "9 : Agitation = 0.25 -> acceptee",
                      "9 : ajouter en (4 ; 4), 5.5 J -> acceptee, particule 4",
                      "9 : Agitation = 0.75 -> acceptee",
                  });
  CHECK(simulation.monde().parametres().agitation == 0.75);
}

TEST_CASE("C12 T11 - commandes d avance ou une a une", "[command][dates][C12]") {
  for (const Topologie topologie : deux_topologies) {
    for (const std::uint64_t graine : {1201U, 1202U, 1203U}) {
      CAPTURE(nom_de(topologie), graine);
      const Depart depart = depart_d_essai(graine, topologie);
      const std::vector<CommandeDatee> desordre = commandes_au_hasard(graine, 60);
      std::vector<CommandeDatee> par_date = desordre;
      std::stable_sort(
          par_date.begin(), par_date.end(),
          [](const CommandeDatee& a, const CommandeDatee& b) { return a.instant < b.instant; });

      // Toutes soumises d'avance, en désordre, puis un seul avancement.
      Simulation d_un_coup{depart, 1};
      soumettre_tout(d_un_coup, desordre);
      d_un_coup.avancer_jusqua(fin_des_essais);

      // Les mêmes, mais de petits avancements ; et une à une, chacune à sa date.
      Simulation par_etapes{depart, 1};
      soumettre_tout(par_etapes, desordre);
      Simulation une_a_une{depart, 1};
      std::size_t suivante = 0;
      for (Instant instant{}; instant <= fin_des_essais; instant = instant + Pas{petit_pas}) {
        while (suivante < par_date.size() && par_date[suivante].instant <= instant) {
          une_a_une.avancer_jusqua(par_date[suivante].instant);
          une_a_une.soumettre(par_date[suivante].instant, par_date[suivante].commande);
          ++suivante;
        }
        une_a_une.avancer_jusqua(instant);
        par_etapes.avancer_jusqua(instant);
        CAPTURE(instant.microsecondes());
        REQUIRE(difference(par_etapes.journal(), une_a_une.journal()) == "");
        REQUIRE(par_etapes.monde().hash() == une_a_une.monde().hash());
      }
      REQUIRE(une_a_une.journal().size() == 60);
      CHECK(difference(d_un_coup.journal(), une_a_une.journal()) == "");
      CHECK(d_un_coup.monde().hash() == une_a_une.monde().hash());
      // Le hasard donne bien des refus et des commandes acceptées.
      CHECK(nombre_de_refus(une_a_une.journal()) > 5);
      CHECK(nombre_de_refus(une_a_une.journal()) < 40);
    }
  }
}

TEST_CASE("C14 T11 - dates refusees sans rien changer", "[command][dates][C14]") {
  Simulation simulation{depart_de_la_table_d(), 1};
  // Datée de maintenant : appliquée aussitôt, sans que l'instant change.
  simulation.soumettre(Instant{0}, lancer);
  CHECK(simulation.monde().particules().size() == 1);
  CHECK(simulation.journal().size() == 1);
  CHECK(simulation.monde().maintenant() == Instant{0});

  simulation.avancer_jusqua(Instant{600'000});
  simulation.soumettre(Instant{1'200'000}, lancer);  // attend
  const std::uint64_t hash = simulation.monde().hash();
  const std::vector<Entree> journal = simulation.journal();
  const auto rien_n_a_change = [&] {
    return simulation.monde().hash() == hash && simulation.journal() == journal;
  };
  CHECK(journal.size() == 1);
  for (const std::int64_t passe : {0, 500'000, 599'999}) {
    CAPTURE(passe);
    CHECK(erreur_de([&] { simulation.soumettre(Instant{passe}, lancer); }) ==
          Erreur::ArgumentInvalide);
    CHECK(rien_n_a_change());
    CHECK(erreur_de([&] { simulation.avancer_jusqua(Instant{passe}); }) ==
          Erreur::ArgumentInvalide);
    CHECK(rien_n_a_change());
  }
  // Avancer jusqu'à maintenant est permis, et ne fait rien.
  simulation.avancer_jusqua(Instant{600'000});
  CHECK(rien_n_a_change());

  // La commande qui attendait s'applique à sa date, et les dates refusées n'ont rien laissé.
  simulation.avancer_jusqua(Instant{1'199'999});
  CHECK(simulation.journal().size() == 1);
  simulation.avancer_jusqua(Instant{3'000'000});
  const std::vector<Entree> attendu{
      {Instant{0}, lancer, {Refus::Aucun, IdEntite{1}}},
      {Instant{1'200'000}, lancer, {Refus::Aucun, IdEntite{2}}},
  };
  CHECK(difference(simulation.journal(), attendu) == "");

  // De même pour le monde seul.
  MondeParticules monde{depart_de_la_table_d(), 1};
  monde.avancer_jusqua(Instant{600'000});
  const std::uint64_t hash_du_monde = monde.hash();
  CHECK(erreur_de([&] { monde.avancer_jusqua(Instant{599'999}); }) == Erreur::ArgumentInvalide);
  CHECK(monde.hash() == hash_du_monde);

  // Un départ refusé par le monde l'est aussi par la simulation, sans rien laisser au registre.
  Registre registre;
  Depart faux = depart_de_la_table_d();
  faux.parametres.agitation = 1.5;
  CHECK(erreur_de([&] { const Simulation refusee{faux, 1, &registre}; }) ==
        Erreur::ArgumentInvalide);
  CHECK(erreur_de([&] { const Simulation refusee{depart_de_la_table_d(), 0, &registre}; }) ==
        Erreur::ArgumentInvalide);
  CHECK(registre.series().empty());
  CHECK(registre.evenements().empty());
}
