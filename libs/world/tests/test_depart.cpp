// SPDX-License-Identifier: MIT
// Départ d'un monde (tranche T0.11, C1) : état à l'instant 0, départs refusés, et registre de
// mesures intact après un refus.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/evenements.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_world.hpp"
#include "reference_naive.hpp"

namespace {

using namespace alife::world::tests;
using alife::metrics::Registre;
using alife::metrics::Serie;
using alife::world::Depart;
using alife::world::MondeParticules;

/// Départ de `nombre` particules d'au plus 2 J, pour 100 J en tout.
Depart petit_depart(std::size_t nombre) {
  return {.graine = 11,
          .espace = Espace{{8.0F, 8.0F}, Topologie::Tore},
          .nombre_particules = nombre,
          .energie_totale = Energie{100.0},
          .energie_max_initiale = Energie{2.0}};
}

// --- Contenu d'un registre ----------------------------------------------------------------------

void ajouter_une_serie(Registre& registre, const std::string& nom) {
  registre.ajouter_serie(
      {.nom = nom, .unite = "K", .description = "serie etrangere", .periode = Pas{10}});
}

void ajouter_un_type(Registre& registre, const std::string& nom) {
  registre.ajouter_evenements({.nom = nom, .description = "type etranger"});
}

/// Tout ce que contient un registre : noms, unités, champs, nombre de mesures et d'événements.
std::vector<std::string> contenu_de(const Registre& registre) {
  std::vector<std::string> lignes;
  for (const Serie& serie : registre.series()) {
    lignes.push_back("serie " + serie.definition().nom + " en " + serie.definition().unite + ", " +
                     std::to_string(serie.fenetres().size()) + " mesures");
  }
  for (const alife::metrics::Evenements& type : registre.evenements()) {
    lignes.push_back("evenements " + type.definition().nom + ", " +
                     std::to_string(type.definition().champs.size()) + " champs, " +
                     std::to_string(type.nombre()) + " notes");
  }
  return lignes;
}

// --- Départs refusés ----------------------------------------------------------------------------

struct DepartRefuse {
  std::string raison{};
  std::function<void(Depart&)> fausser{};
};

std::vector<DepartRefuse> departs_refuses() {
  std::vector<DepartRefuse> refuses;
  const auto refuser = [&](const std::string& raison, const std::function<void(Depart&)>& fausser) {
    refuses.push_back({raison, fausser});
  };
  for (const double x : {-0.1, 1'000'000.1, pas_un_nombre, infini, -infini}) {
    refuser("vitesse_max " + ecrire(x), [x](Depart& d) { d.parametres.vitesse_max = x; });
    refuser("portee_echange " + ecrire(x), [x](Depart& d) { d.parametres.portee_echange = x; });
  }
  for (const double x : {-0.1, 1.0000001, pas_un_nombre, infini, -infini}) {
    refuser("agitation " + ecrire(x), [x](Depart& d) { d.parametres.agitation = x; });
    refuser("part_echangee " + ecrire(x), [x](Depart& d) { d.parametres.part_echangee = x; });
  }
  for (const double x : {-1.0, pas_un_nombre, infini, -infini}) {
    refuser("energie_totale " + ecrire(x), [x](Depart& d) { d.energie_totale = Energie{x}; });
    refuser("energie_max_initiale " + ecrire(x),
            [x](Depart& d) { d.energie_max_initiale = Energie{x}; });
  }
  return refuses;
}

}  // namespace

TEST_CASE("C1 T11 - depart refait d apres le contrat", "[world][depart][C1]") {
  // Des côtés différents, et des nombres que float et double n'arrondissent pas pareil. La
  // deuxième graine emploie ses 64 bits.
  for (const Topologie topologie : deux_topologies) {
    for (const std::uint64_t graine : {std::uint64_t{7}, std::uint64_t{0x0123'4567'89AB'CDEF}}) {
      CAPTURE(nom_de(topologie), graine);
      const Depart depart{.graine = graine,
                          .espace = Espace{{30.0F, 12.7F}, topologie},
                          .parametres = {.vitesse_max = 1.7},
                          .nombre_particules = 200,
                          .energie_totale = Energie{1000.0},
                          .energie_max_initiale = Energie{4.1}};
      const MondeParticules monde{depart, 2};
      const Etat etat = etat_de(monde);
      CHECK(difference(etat, MondeNaif{depart}.etat()) == "");
      CHECK(monde.maintenant() == Instant{0});
      REQUIRE(etat.presentes.size() == 200);
      CHECK(etat.presentes.front().id == IdEntite{1});
      CHECK(etat.presentes.back().id == IdEntite{200});
    }
  }

  // Un monde vide, sans énergie, avance.
  MondeParticules vide{{.graine = 1, .espace = Espace{{8.0F, 8.0F}, Topologie::Murs}}, 1};
  vide.avancer_jusqua(Instant{50'000});
  CHECK(vide.maintenant() == Instant{50'000});
  CHECK(vide.particules().empty());
  CHECK(vide.reservoir() == Energie{0.0});
}

TEST_CASE("C1 T11 - departs refuses sans toucher au registre", "[world][depart][C1]") {
  Registre registre;
  Serie& temperature = registre.ajouter_serie(
      {.nom = "temperature", .unite = "K", .description = "etrangere", .periode = Pas{10}});
  temperature.mesurer(Instant{0}, 280.0);
  temperature.mesurer(Instant{10}, 281.0);
  ajouter_un_type(registre, "averse");
  const std::vector<std::string> avant = contenu_de(registre);

  const auto refuser = [&](const Depart& depart, std::size_t nb_threads) {
    CHECK(erreur_de([&] { const MondeParticules monde{depart, nb_threads}; }) ==
          Erreur::ArgumentInvalide);
    CHECK(erreur_de([&] { const MondeParticules monde{depart, nb_threads, &registre}; }) ==
          Erreur::ArgumentInvalide);
    CHECK(contenu_de(registre) == avant);
  };
  for (const DepartRefuse& refuse : departs_refuses()) {
    for (const std::size_t nombre : {std::size_t{0}, std::size_t{5}}) {
      CAPTURE(refuse.raison, nombre);
      Depart depart = petit_depart(nombre);
      refuse.fausser(depart);
      refuser(depart, 1);
    }
  }
  // Nombre de particules fois énergie maximale : un cheveu au-dessus de l'énergie totale.
  Depart juste = petit_depart(50);
  Depart trop = juste;
  trop.energie_totale = Energie{std::nextafter(100.0, 0.0)};
  refuser(trop, 1);
  // Nombres de threads que sched refuse aussi.
  refuser(juste, 0);
  refuser(juste, 257);

  // Exactement à la limite : accepté, avec ce même registre, et ce qui était étranger le reste.
  MondeParticules monde{juste, 1, &registre};
  monde.avancer_jusqua(Instant{20'000});
  CHECK(registre.series().size() == 5);
  CHECK(registre.evenements().size() == 3);
  CHECK(temperature.fenetres().size() == 2);
  const Serie* const total = registre.serie("energie_totale");
  REQUIRE(total != nullptr);
  CHECK(total->fenetres().size() == 2);
  CHECK(monde.reservoir() >= Energie{0.0});

  // Sans particule, l'énergie maximale peut dépasser l'énergie totale.
  Depart sans_energie = petit_depart(0);
  sans_energie.energie_totale = Energie{0.0};
  CHECK(MondeParticules{sans_energie, 1}.particules().empty());
}

TEST_CASE("C1 T11 - noms deja pris dans le registre", "[world][depart][C1]") {
  const std::vector<std::string> noms_des_series{"energie_totale", "energie_reservoir",
                                                 "particules", "particules_hors_monde"};
  const std::vector<std::string> noms_des_types{"ajout", "retrait"};
  const auto refuser = [](const Registre& registre, Registre* donne) {
    const std::vector<std::string> avant = contenu_de(registre);
    CHECK(erreur_de([&] { const MondeParticules monde{petit_depart(5), 1, donne}; }) ==
          Erreur::ArgumentInvalide);
    CHECK(contenu_de(registre) == avant);
  };
  for (const std::string& nom : noms_des_series) {
    CAPTURE(nom);
    Registre registre;
    ajouter_une_serie(registre, nom);
    refuser(registre, &registre);
  }
  for (const std::string& nom : noms_des_types) {
    CAPTURE(nom);
    Registre registre;
    ajouter_un_type(registre, nom);
    refuser(registre, &registre);
  }

  // Une série et un type d'événements peuvent porter le même nom : rien n'est pris ici.
  Registre croise;
  ajouter_une_serie(croise, "ajout");
  ajouter_un_type(croise, "energie_totale");
  const MondeParticules monde{petit_depart(5), 1, &croise};
  CHECK(croise.series().size() == 5);
  CHECK(croise.evenements().size() == 3);
}
