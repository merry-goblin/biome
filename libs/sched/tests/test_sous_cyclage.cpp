// SPDX-License-Identifier: MIT
// Sous-cyclage (tranche T0.9, C11) : un système qui avance de plusieurs petits pas d'un coup donne
// le même résultat que le même système inscrit sur l'horloge fine, aux conditions écrites dans
// Inscription::periode_fine. Variantes : table S de la fiche de tranche, section 1. Une variante
// « non » doit donner un résultat différent : sans elle, l'égalité des autres ne prouverait rien.

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/aleatoire.hpp"
#include "alife/core/hachage.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"
#include "alife/sched/lots.hpp"
#include "alife/sched/ordonnanceur.hpp"
#include "alife/sched/systeme.hpp"
#include "outils_sched.hpp"

namespace {

using namespace alife::sched::tests;
using alife::core::Aleatoire;
using alife::core::HacheurEtat;
using alife::core::IdEntite;
using alife::sched::Contexte;
using alife::sched::Decoupage;
using alife::sched::Inscription;
using alife::sched::Lot;
using alife::sched::Ordonnanceur;
using alife::sched::Systeme;

constexpr std::size_t nombre_entites = 30;
constexpr Pas horloge_fine{250};
constexpr int priorite_corps = 10;

/// État commun : le corps écrit les entrées des cerveaux, les cerveaux écrivent leurs sorties.
struct Etat {
  std::array<double, nombre_entites> positions{};
  std::array<double, nombre_entites> entrees{};
  std::array<double, nombre_entites> sorties{};
  double commune{};  ///< variante « somme commune »
  double cumul{};    ///< variantes avec un lecteur
};

/// Fonction bornée sans exponentielle : mêmes valeurs sur toutes les plateformes.
double borner(double x) {
  return x / (1.0 + std::abs(x));
}

/// Chaque corps bouge selon la sortie de son cerveau, et perçoit celle d'une autre entité.
class Corps final : public Systeme {
 public:
  explicit Corps(Etat& etat) : etat_{&etat} {}

  void appliquer(const Contexte& contexte) override {
    contexte.pour_chaque_lot(Decoupage{nombre_entites, 4}, [&](const Lot& lot) {
      for (std::size_t rang = lot.debut; rang < lot.fin; ++rang) {
        const std::size_t autre = (rang + 7) % nombre_entites;
        etat_->positions[rang] += etat_->sorties[rang] / 3.0;
        etat_->entrees[rang] = borner(etat_->positions[rang]) - etat_->sorties[autre];
      }
    });
  }

 private:
  Etat* etat_;
};

/// Ce qu'un cerveau fait de travers dans sa boucle fine.
enum class Faute : std::uint8_t { Aucune, LitUnVoisin, SommeCommune, TiragesDuGrandPas };

/// Une seule classe pour les cerveaux sous-cyclés et pour les cerveaux inscrits sur l'horloge fine.
class Cerveaux final : public Systeme {
 public:
  Cerveaux(Etat& etat, std::uint64_t graine, Faute faute)
      : etat_{&etat}, aleatoire_{graine}, faute_{faute} {}

  void appliquer(const Contexte& contexte) override {
    // Un seul lot dans les variantes où une entité touche aux autres : pas de course entre lots.
    const bool isoles = faute_ == Faute::Aucune || faute_ == Faute::TiragesDuGrandPas;
    const double dt = alife::core::vers_duree(contexte.periode_fine()).valeur();
    contexte.pour_chaque_lot(
        Decoupage{nombre_entites, isoles ? 4 : nombre_entites}, [&](const Lot& lot) {
          for (std::size_t entite = lot.debut; entite < lot.fin; ++entite) {
            for (std::uint64_t rang = 0; rang < contexte.nombre_sous_pas(); ++rang) {
              avancer(entite, contexte.sous_pas(rang), contexte.numero(), dt);
            }
          }
        });
  }

 private:
  void avancer(std::size_t entite, NumeroPas petit_pas, NumeroPas grand_pas, double dt) {
    const NumeroPas pas = faute_ == Faute::TiragesDuGrandPas ? grand_pas : petit_pas;
    const double bruit =
        aleatoire_.flux(IdEntite{entite + 1}, Usage::BruitNeuronal, pas).uniforme() - 0.5;
    double& sortie = etat_->sorties[entite];
    double entree = etat_->entrees[entite];
    if (faute_ == Faute::LitUnVoisin) {
      entree += etat_->sorties[(entite + 1) % nombre_entites];
    }
    if (faute_ == Faute::SommeCommune) {
      etat_->commune += sortie;
      entree += borner(etat_->commune);
    }
    sortie += (borner(entree) + 3.0 * bruit - sortie) * (100.0 * dt);
  }

  Etat* etat_;
  Aleatoire aleatoire_;
  Faute faute_;
};

/// Lit la sortie de tous les cerveaux.
class Lecteur final : public Systeme {
 public:
  explicit Lecteur(Etat& etat) : etat_{&etat} {}

  void appliquer(const Contexte& /*contexte*/) override {
    for (const double sortie : etat_->sorties) {
      etat_->cumul = 0.99 * etat_->cumul + sortie;
    }
  }

 private:
  Etat* etat_;
};

/// Lecteur d'une variante : sa période, en demi-périodes du corps, et sa priorité.
struct ReglageLecteur {
  int demi_periodes{2};
  int priorite{};
};

struct Variante {
  std::string nom{};
  int priorite_cerveaux{90};
  Faute faute{Faute::Aucune};
  std::optional<ReglageLecteur> lecteur{};
  int n{20};  ///< petits pas par pas du corps
};

/// Hash de l'état à chaque multiple de la période du corps, douze fois de suite.
std::vector<std::uint64_t> suivre(const Variante& variante, std::uint64_t graine, bool sous_cycle,
                                  std::size_t nb_threads) {
  constexpr int pas_du_corps = 12;  // multiple de toutes les périodes de lecteur
  const std::int64_t periode = variante.n * horloge_fine.microsecondes();
  Etat etat;
  for (std::size_t entite = 0; entite < nombre_entites; ++entite) {
    etat.positions[entite] = 1.0 / static_cast<double>(entite + 1);
  }
  Corps corps{etat};
  Cerveaux cerveaux{etat, graine, variante.faute};
  Lecteur lecteur{etat};

  Ordonnanceur ordonnanceur{nb_threads};
  ordonnanceur.ajouter({.nom = "corps", .periode = Pas{periode}, .priorite = priorite_corps},
                       corps);
  Inscription inscription{.nom = "cerveaux",
                          .periode = horloge_fine,
                          .priorite = variante.priorite_cerveaux,
                          .usages = {Usage::BruitNeuronal}};
  if (sous_cycle) {
    inscription.periode = Pas{periode};
    inscription.periode_fine = horloge_fine;
  }
  ordonnanceur.ajouter(inscription, cerveaux);
  if (variante.lecteur) {
    ordonnanceur.ajouter({.nom = "lecteur",
                          .periode = Pas{periode * variante.lecteur->demi_periodes / 2},
                          .priorite = variante.lecteur->priorite},
                         lecteur);
  }

  std::vector<std::uint64_t> hash;
  for (int pas = 1; pas <= pas_du_corps; ++pas) {
    ordonnanceur.avancer_jusqua(Instant{pas * periode});
    HacheurEtat hacheur;
    for (std::size_t entite = 0; entite < nombre_entites; ++entite) {
      hacheur.ajouter(etat.positions[entite]);
      hacheur.ajouter(etat.entrees[entite]);
      hacheur.ajouter(etat.sorties[entite]);
    }
    hacheur.ajouter(etat.commune);
    hacheur.ajouter(etat.cumul);
    hash.push_back(hacheur.valeur());
  }
  return hash;
}

constexpr std::array<std::uint64_t, 4> graines{1, 2, 3, 20261224};

}  // namespace

TEST_CASE("C11 T09 - sous cyclage egal au calcul direct", "[sched][sous_cyclage][C11]") {
  const std::vector<Variante> table{
      {.nom = "N = 1", .n = 1},
      {.nom = "N = 2", .n = 2},
      {.nom = "N = 80", .n = 80},
      {.nom = "priorites egales, corps inscrit le premier", .priorite_cerveaux = priorite_corps},
      {.nom = "lecteur de meme periode, avant les cerveaux", .lecteur = ReglageLecteur{2, 50}},
      {.nom = "lecteur trois fois plus lent, avant les cerveaux", .lecteur = ReglageLecteur{6, 50}},
  };
  for (const Variante& variante : table) {
    for (const std::uint64_t graine : graines) {
      INFO(variante.nom << ", graine " << graine);
      CHECK(suivre(variante, graine, true, 1) == suivre(variante, graine, false, 1));
    }
  }
}

TEST_CASE("C11 T09 - sous cyclage de reference avec 1 2 8 et 16 threads",
          "[sched][sous_cyclage][C11]") {
  const Variante reference{.nom = "N = 20"};
  for (const std::uint64_t graine : graines) {
    const std::vector<std::uint64_t> attendu = suivre(reference, graine, false, 1);
    for (const std::size_t nb_threads : nombres_de_threads) {
      INFO("graine " << graine << ", " << nb_threads << " threads");
      CHECK(suivre(reference, graine, true, nb_threads) == attendu);
      CHECK(suivre(reference, graine, false, nb_threads) == attendu);
    }
  }
}

TEST_CASE("C11 T09 - sous cyclage different quand une condition manque",
          "[sched][sous_cyclage][C11]") {
  const std::vector<Variante> table{
      {.nom = "cerveaux avant le corps", .priorite_cerveaux = 0},
      {.nom = "lecteur de meme periode, apres les cerveaux", .lecteur = ReglageLecteur{2, 95}},
      {.nom = "lecteur deux fois plus rapide", .lecteur = ReglageLecteur{1, 50}},
      {.nom = "lecteur de periode une fois et demie", .lecteur = ReglageLecteur{3, 50}},
      {.nom = "une entite lit la sortie d une autre", .faute = Faute::LitUnVoisin},
      {.nom = "somme commune a toutes les entites", .faute = Faute::SommeCommune},
      {.nom = "tirages indexes par le grand pas", .faute = Faute::TiragesDuGrandPas},
  };
  for (const Variante& variante : table) {
    for (const std::uint64_t graine : graines) {
      INFO(variante.nom << ", graine " << graine);
      CHECK(suivre(variante, graine, true, 1).back() != suivre(variante, graine, false, 1).back());
    }
  }
}

TEST_CASE("C11 T09 - petits pas du contexte", "[sched][sous_cyclage][C11]") {
  std::vector<std::uint64_t> petits_pas;
  std::vector<Erreur> hors_bornes;
  int contextes_justes = 0;
  SystemeDEssai fin{{.dans_preparer = [&](const Contexte& contexte) {
    contextes_justes += contexte.nombre_sous_pas() == 4 && contexte.periode() == Pas{1000} &&
                                contexte.periode_fine() == Pas{250}
                            ? 1
                            : 0;
    for (std::uint64_t rang = 0; rang < 4; ++rang) {
      petits_pas.push_back(contexte.sous_pas(rang).valeur);
    }
    for (const std::uint64_t rang : {std::uint64_t{4}, ~std::uint64_t{0}}) {
      hors_bornes.push_back(erreur_de([&] { static_cast<void>(contexte.sous_pas(rang)); }));
    }
  }}};
  SystemeDEssai ordinaire{{.dans_preparer = [&](const Contexte& contexte) {
    contextes_justes += contexte.nombre_sous_pas() == 1 && contexte.periode() == Pas{1000} &&
                                contexte.periode_fine() == Pas{1000} &&
                                contexte.sous_pas(0) == contexte.numero()
                            ? 1
                            : 0;
    hors_bornes.push_back(erreur_de([&] { static_cast<void>(contexte.sous_pas(1)); }));
  }}};
  Ordonnanceur ordonnanceur{1};
  ordonnanceur.ajouter({.nom = "fin", .periode = Pas{1000}, .periode_fine = Pas{250}}, fin);
  ordonnanceur.ajouter({.nom = "ordinaire", .periode = Pas{1000}}, ordinaire);
  ordonnanceur.avancer_jusqua(Instant{3000});
  CHECK(petits_pas == std::vector<std::uint64_t>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
  CHECK(hors_bornes == std::vector<Erreur>(9, Erreur::HorsBornes));
  CHECK(contextes_justes == 6);
}
