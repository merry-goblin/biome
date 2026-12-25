// SPDX-License-Identifier: MIT
// Mesures d'un monde (tranche T0.11, C10) : elles décrivent l'état à leur date, commandes de cet
// instant comprises, avant les pas qui y commencent. Les noms, les unités et les champs sont
// vérifiés sur une simulation complète dans libs/command/tests (C13).

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/metrics/evenements.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_world.hpp"

namespace {

using namespace alife::world::tests;
using alife::metrics::Evenement;
using alife::metrics::Evenements;
using alife::metrics::Registre;
using alife::metrics::Serie;
using alife::world::MondeParticules;
using alife::world::Particule;
using alife::world::Refus;

/// Énergie totale d'après le contrat : le réservoir, plus la somme de chaque lot de 256 particules,
/// dans l'ordre. Avec un lot plus grand que le monde, c'est la somme ordinaire des particules.
double total_par_lots(const Etat& etat, std::size_t taille_du_lot) {
  double total = etat.reserve.valeur();
  for (std::size_t debut = 0; debut < etat.presentes.size(); debut += taille_du_lot) {
    const std::size_t fin = std::min(debut + taille_du_lot, etat.presentes.size());
    double partiel = 0.0;
    for (std::size_t rang = debut; rang < fin; ++rang) {
      partiel += etat.presentes[rang].energie.valeur();
    }
    total += partiel;
  }
  return total;
}

/// Dernière mesure d'une série : « valeur a instant ».
std::string derniere_de(const Registre& registre, const std::string& nom) {
  const Serie* const serie = registre.serie(nom);
  if (serie == nullptr || !serie->derniere().has_value()) {
    return "aucune mesure de " + nom;
  }
  const auto mesure = *serie->derniere();
  return ecrire(mesure.valeur) + " a " + ecrire(mesure.instant.microsecondes());
}

/// Événements d'un type : leur nombre, puis le dernier, « instant ; entite ; valeurs ».
std::string evenements_de(const Registre& registre, const std::string& nom) {
  for (const Evenements& type : registre.evenements()) {
    if (type.definition().nom == nom && type.nombre() > 0) {
      const Evenement dernier = type.evenement(type.nombre() - 1);
      std::string ligne = ecrire(type.nombre()) + " : " + ecrire(dernier.instant.microsecondes()) +
                          " ; " + ecrire(dernier.entite.valeur);
      for (const double valeur : dernier.valeurs) {
        ligne += " ; " + ecrire(valeur);
      }
      return ligne;
    }
  }
  return "aucun evenement " + nom;
}

std::string evenements_attendus(std::size_t nombre, Instant instant, const Particule& une) {
  return ecrire(nombre) + " : " + ecrire(instant.microsecondes()) + " ; " + ecrire(une.id.valeur) +
         " ; " + ecrire(une.energie.valeur()) + " ; " +
         ecrire(static_cast<double>(une.position.x)) + " ; " +
         ecrire(static_cast<double>(une.position.y));
}

}  // namespace

TEST_CASE("C10 T11 - energie totale mesuree avant les pas", "[world][mesures][C10]") {
  constexpr std::int64_t nombre_de_pas = 60;
  constexpr std::int64_t pas = 10'000;
  for (const std::size_t nombre : {std::size_t{200}, std::size_t{700}}) {
    CAPTURE(nombre);
    const Espace espace{{15.0F, 15.0F}, Topologie::Tore};
    Registre registre;
    MondeParticules monde{{.graine = 1010 + nombre,
                           .espace = espace,
                           .nombre_particules = nombre,
                           .energie_totale = Energie{4.1 * static_cast<double>(nombre)},
                           .energie_max_initiale = Energie{4.0}},
                          nombre == 700 ? std::size_t{8} : std::size_t{1},
                          &registre};
    Tirages tirages{nombre};
    int ecarts_des_pas = 0;   // dates où les pas changent le dernier chiffre de la somme
    int ecarts_des_lots = 0;  // dates où une somme sans lots ne donne pas le même dernier chiffre
    std::size_t fois = 0;
    // Un ajout, un retrait et un refus. Les particules du départ ne sont pas des ajouts.
    const auto modifier = [&](std::int64_t numero) {
      ++fois;
      const Vec2<float> position = tirages.point(espace);
      const Vec2<float> vitesse = tirages.vitesse(1.0F);
      REQUIRE(monde.ajouter(position, vitesse, tirages.energie(2.0)).refus == Refus::Aucun);
      const Particule ajoutee = monde.particules().back();
      const Particule choisie = monde.particules()[static_cast<std::size_t>(numero)];
      REQUIRE(monde.retirer(choisie.id).refus == Refus::Aucun);
      REQUIRE(monde.retirer(choisie.id).refus == Refus::ParticuleInconnue);
      CHECK(evenements_de(registre, "ajout") ==
            evenements_attendus(fois, monde.maintenant(), ajoutee));
      CHECK(evenements_de(registre, "retrait") ==
            evenements_attendus(fois, monde.maintenant(), choisie));
    };
    for (std::int64_t numero = 0; numero < nombre_de_pas; ++numero) {
      if (numero % 3 == 0) {
        modifier(numero);
      }
      const Etat etat = etat_de(monde);
      const double total = total_par_lots(etat, 256);
      ecarts_des_lots += total != total_par_lots(etat, etat.presentes.size()) ? 1 : 0;

      // Un peu après l'instant, une modification de plus : la mesure ne la voit pas.
      monde.avancer_jusqua(Instant{numero * pas + 1});
      ecarts_des_pas += total != total_par_lots(etat_de(monde), 256) ? 1 : 0;
      if (numero % 7 == 5) {
        modifier(numero);
      }
      CAPTURE(numero);
      const std::string date = " a " + ecrire(numero * pas);
      REQUIRE(derniere_de(registre, "energie_totale") == ecrire(total) + date);
      REQUIRE(derniere_de(registre, "energie_reservoir") == ecrire(etat.reserve.valeur()) + date);
      REQUIRE(derniere_de(registre, "particules") == ecrire(etat.presentes.size()) + date);
      REQUIRE(derniere_de(registre, "particules_hors_monde") == "0" + date);
      monde.avancer_jusqua(Instant{(numero + 1) * pas});
      REQUIRE(derniere_de(registre, "energie_totale") == ecrire(total) + date);
    }
    // Le test verrait une mesure faite après les pas, ou une somme faite autrement.
    CHECK(ecarts_des_pas > 10);
    if (nombre > 256) {
      CHECK(ecarts_des_lots > 10);
    }
  }
}
