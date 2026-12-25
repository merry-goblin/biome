// SPDX-License-Identifier: MIT
// Le monde entier, comparé pas à pas : à la référence naïve (tranche T0.11, C5), et à lui-même avec
// un autre nombre de threads (C9).

#include <cstddef>
#include <cstdint>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "outils_world.hpp"
#include "reference_naive.hpp"

namespace {

using namespace alife::world::tests;
using alife::world::Depart;
using alife::world::MondeParticules;
using alife::world::Parametre;
using alife::world::Particule;
using alife::world::Refus;
using alife::world::Reponse;

/// Deux périodes, et un avancement assez petit pour s'arrêter après chaque pas de l'une ou de
/// l'autre, et parfois entre deux. En microsecondes.
struct Rythme {
  std::int64_t mouvement{};
  std::int64_t echange{};
  std::int64_t avancement{};
};

constexpr Rythme habituel{10'000, 15'000, 5'000};
/// 7 ms : une durée dont la valeur en float dépend de la façon de la calculer.
constexpr Rythme inhabituel{7'000, 11'000, 1'000};

/// La référence, et deux mondes qui reçoivent les mêmes modifications.
class Epreuve {
 public:
  explicit Epreuve(const Depart& depart)
      : espace_{depart.espace},
        reference_{depart},
        un_thread_{depart, 1},
        huit_threads_{depart, 8} {}

  /// Applique la même modification aux trois, et compare les réponses et les hash.
  template <class Modification>
  Reponse modifier(const Modification& modification) {
    const Reponse attendue = modification(reference_);
    CHECK(modification(un_thread_) == attendue);
    CHECK(modification(huit_threads_) == attendue);
    comparer();
    return attendue;
  }

  void ajouter(Vec2<float> position, Vec2<float> vitesse, Energie energie) {
    modifier([&](auto& monde) { return monde.ajouter(position, vitesse, energie); });
  }

  void ajouter_au_hasard(Tirages& tirages) {
    const Vec2<float> position = tirages.point(espace_);
    const Vec2<float> vitesse = tirages.vitesse(8.0F);
    ajouter(position, vitesse, tirages.energie(4.0));
  }

  void regler(Parametre parametre, double valeur) {
    const Reponse reponse = modifier([&](auto& monde) { return monde.regler(parametre, valeur); });
    CHECK(reponse.refus == Refus::Aucun);
  }

  /// Ne garde qu'une particule sur six, sans suite dans les identifiants.
  void clairsemer() {
    const std::vector<Particule> avant = reference_.etat().presentes;
    for (std::size_t rang = 0; rang < avant.size(); ++rang) {
      if (rang % 6 != 4) {
        modifier([&](auto& monde) { return monde.retirer(avant[rang].id); });
      }
    }
  }

  void avancer_jusqua(Instant fin) {
    reference_.avancer_jusqua(fin);
    un_thread_.avancer_jusqua(fin);
    huit_threads_.avancer_jusqua(fin);
    comparer();
  }

  [[nodiscard]] std::size_t nombre() const { return reference_.etat().presentes.size(); }

 private:
  void comparer() const {
    {
      INFO("1 thread, a l instant " << reference_.etat().instant.microsecondes() << " us");
      REQUIRE(ecart_des_hash(un_thread_, reference_) == "");
    }
    INFO("8 threads, a l instant " << reference_.etat().instant.microsecondes() << " us");
    REQUIRE(ecart_des_hash(huit_threads_, reference_) == "");
  }

  Espace espace_;
  MondeNaif reference_;
  MondeParticules un_thread_;
  MondeParticules huit_threads_;
};

/// Deux cents avancements : ajouts, changements de chaque réglage, puis des retraits qui ne
/// laissent qu'une particule sur six, et de nouveaux ajouts.
void suivre_la_reference(Epreuve& epreuve, Tirages& tirages, std::int64_t avancement) {
  for (std::int64_t numero = 0; numero < 200; ++numero) {
    if (numero % (numero < 130 ? 3 : 10) == 0) {
      epreuve.ajouter_au_hasard(tirages);
    }
    switch (numero) {
      case 20:
        // Six particules confondues, qui le restent tant qu'il n'y a pas de hasard : à distance
        // égale, l'ordre des échanges décide du dernier chiffre. L'une n'a presque rien.
        epreuve.regler(Parametre::Agitation, 0.0);
        epreuve.ajouter({9.3F, 5.1F}, {1.3F, -0.7F}, Energie{1e-12});
        for (int fois = 0; fois < 5; ++fois) {
          epreuve.ajouter({9.3F, 5.1F}, {1.3F, -0.7F}, tirages.energie(4.0));
        }
        break;
      case 50:
        epreuve.regler(Parametre::Agitation, 0.6);
        break;
      case 55:
        // Tout s'arrête quelques pas : la vitesse vaut 0 ou -0, comme le veut std::clamp.
        epreuve.regler(Parametre::VitesseMax, 0.0);
        break;
      case 68:
        epreuve.regler(Parametre::VitesseMax, 5.3);
        break;
      case 70:
        epreuve.regler(Parametre::PorteeEchange, 2.3);
        break;
      case 90:
        epreuve.regler(Parametre::PartEchangee, 1.0);
        break;
      case 110:
        // Vingt-trois mètres par pas : plusieurs tours, plusieurs rebonds.
        epreuve.regler(Parametre::VitesseMax, 2300.0);
        break;
      case 120:
        epreuve.regler(Parametre::VitesseMax, 7.7);
        break;
      case 130:
        epreuve.clairsemer();
        CHECK(epreuve.nombre() < 64);  // un seul lot d'échange, là où il y en avait cinq ou six
        break;
      case 160:
        epreuve.regler(Parametre::PorteeEchange, 30.0);
        break;
      case 180:
        epreuve.regler(Parametre::Agitation, 1.0);
        epreuve.regler(Parametre::PorteeEchange, 0.0);
        break;
      default:
        break;
    }
    epreuve.avancer_jusqua(Instant{(numero + 1) * avancement});
  }
}

}  // namespace

TEST_CASE("C5 T11 - meme hash que la reference naive a chaque pas", "[world][reference][C5]") {
  std::uint64_t graine = 500;
  const auto suivre = [&](Topologie topologie, std::size_t nombre, const Rythme& rythme) {
    ++graine;
    CAPTURE(nom_de(topologie), nombre, graine, rythme.mouvement, rythme.echange);
    Epreuve epreuve{{.graine = graine,
                     .espace = Espace{{20.0F, 11.3F}, topologie},
                     .parametres = {.vitesse_max = 5.3, .agitation = 0.3, .part_echangee = 0.7},
                     .nombre_particules = nombre,
                     .energie_totale = Energie{4.0 * static_cast<double>(nombre + 50)},
                     .energie_max_initiale = Energie{4.0},
                     .periode_mouvement = Pas{rythme.mouvement},
                     .periode_echange = Pas{rythme.echange}}};
    Tirages tirages{graine};
    suivre_la_reference(epreuve, tirages, rythme.avancement);
  };
  for (const Topologie topologie : deux_topologies) {
    for (const std::size_t nombre :
         {std::size_t{0}, std::size_t{1}, std::size_t{40}, std::size_t{300}}) {
      suivre(topologie, nombre, habituel);
    }
    suivre(topologie, 40, inhabituel);
  }
}

TEST_CASE("C9 T11 - meme hash avec 1 2 8 et 16 threads", "[world][reference][C9]") {
  for (const Topologie topologie : deux_topologies) {
    const Depart depart{.graine = 900,
                        .espace = Espace{{30.0F, 25.0F}, topologie},
                        .nombre_particules = 1000,
                        .energie_totale = Energie{4000.0},
                        .energie_max_initiale = Energie{4.0},
                        .periode_mouvement = Pas{habituel.mouvement},
                        .periode_echange = Pas{habituel.echange}};
    MondeParticules un_seul{depart, 1};
    MondeParticules deux{depart, 2};
    MondeParticules huit{depart, 8};
    MondeParticules seize{depart, 16};
    for (std::int64_t numero = 0; numero <= 60; ++numero) {
      const Instant instant{numero * habituel.avancement};
      un_seul.avancer_jusqua(instant);
      for (MondeParticules* const autre : {&deux, &huit, &seize}) {
        autre->avancer_jusqua(instant);
      }
      CAPTURE(nom_de(topologie), depart.graine, instant.microsecondes());
      REQUIRE(ecart_des_hash(deux, un_seul) == "");
      REQUIRE(ecart_des_hash(huit, un_seul) == "");
      REQUIRE(ecart_des_hash(seize, un_seul) == "");
    }
  }
}
