// SPDX-License-Identifier: MIT
#include "alife/sched/ordonnanceur.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "alife/core/aleatoire.hpp"
#include "alife/core/temps.hpp"
#include "alife/sched/systeme.hpp"
#include "pool.hpp"

// Contrat : alife/sched/ordonnanceur.hpp, et fiche T0.9, section 1.
//
// Dans ce fichier, les instants sont des entiers non signés de 64 bits : le début du prochain pas
// d'un système peut dépasser 2^63 - 1, dernier instant possible, mais jamais 2^64.

namespace alife::sched {

namespace {

/// Après tous les instants : début du prochain pas quand aucun système n'est inscrit.
constexpr std::uint64_t jamais = (std::numeric_limits<std::uint64_t>::max)();

std::uint64_t en_microsecondes(core::Instant instant) {
  return static_cast<std::uint64_t>(instant.microsecondes());
}

[[noreturn]] void refuser_argument(const std::string& raison) {
  throw std::invalid_argument("alife::sched, ordonnanceur : " + raison);
}

[[noreturn]] void refuser_moment(const std::string& raison) {
  throw std::logic_error("alife::sched, ordonnanceur : " + raison);
}

}  // namespace

// --- Un système inscrit -------------------------------------------------------------------------

/// Un système, son inscription, et le prochain pas de son horloge.
class Inscrit {
 public:
  Inscrit(Inscription nouvelle, Systeme& nouveau)
      : inscription_{std::move(nouvelle)}, systeme_{&nouveau} {}

  [[nodiscard]] const Inscription& inscription() const { return inscription_; }
  [[nodiscard]] const Systeme* systeme() const { return systeme_; }

  /// Instant où commence son prochain pas.
  [[nodiscard]] std::uint64_t debut() const { return debut_; }

  /// Exécute les trois phases de ce pas, puis passe au suivant.
  void faire_un_pas(Pool& pool) {
    const core::Pas periode = inscription_.periode;
    Contexte contexte{pool, core::Instant{static_cast<std::int64_t>(debut_)},
                      core::NumeroPas{numero_}, periode,
                      inscription_.periode_fine.value_or(periode)};
    systeme_->preparer(contexte);
    contexte.boucles_permises_ = false;
    systeme_->resoudre(contexte);
    contexte.boucles_permises_ = true;
    systeme_->appliquer(contexte);
    ++numero_;
    debut_ += static_cast<std::uint64_t>(periode.microsecondes());
  }

 private:
  Inscription inscription_;
  Systeme* systeme_;
  std::uint64_t numero_{};
  std::uint64_t debut_{};
};

namespace {

/// Refuse une inscription fautive, sans rien changer.
void verifier(const Inscription& nouvelle, const Systeme& systeme,
              const std::vector<Inscrit>& inscrits) {
  if (nouvelle.nom.empty()) {
    refuser_argument("un système doit avoir un nom");
  }
  const std::string qui = "système « " + nouvelle.nom + " » : ";
  if (nouvelle.periode_fine &&
      nouvelle.periode.microsecondes() % nouvelle.periode_fine->microsecondes() != 0) {
    refuser_argument(qui + "la période fine (" +
                     std::to_string(nouvelle.periode_fine->microsecondes()) +
                     " µs) ne divise pas la période (" +
                     std::to_string(nouvelle.periode.microsecondes()) + " µs)");
  }
  for (const core::Usage usage : nouvelle.usages) {
    if (std::count(nouvelle.usages.begin(), nouvelle.usages.end(), usage) > 1) {
      refuser_argument(qui + "usage aléatoire " + std::to_string(static_cast<int>(usage)) +
                       " déclaré deux fois");
    }
  }
  for (const Inscrit& inscrit : inscrits) {
    const Inscription& autre = inscrit.inscription();
    if (nouvelle.nom == autre.nom) {
      refuser_argument(qui + "nom déjà pris");
    }
    if (&systeme == inscrit.systeme()) {
      refuser_argument(qui + "objet déjà inscrit sous le nom « " + autre.nom + " »");
    }
    for (const core::Usage usage : nouvelle.usages) {
      if (std::count(autre.usages.begin(), autre.usages.end(), usage) > 0) {
        refuser_argument(qui + "usage aléatoire " + std::to_string(static_cast<int>(usage)) +
                         " déjà déclaré par « " + autre.nom + " »");
      }
    }
  }
}

}  // namespace

// --- Ordonnanceur -------------------------------------------------------------------------------

/// État de l'ordonnanceur. Écrit par le seul thread qui l'emploie, quand aucun lot ne tourne : les
/// lots peuvent donc lire `maintenant` et `etat` sans verrou (raisonnement : pool.hpp).
class Ordonnanceur::Interne {
 public:
  enum class Etat : std::uint8_t { Repos, EnAvancement, ArreteParUneErreur };

  explicit Interne(std::size_t nb_threads) : pool{nb_threads} {}

  /// Refuse les appels faits depuis un système, ou après une erreur.
  void exiger_repos() const {
    if (etat == Etat::EnAvancement) {
      refuser_moment("ajouter et avancer_jusqua sont refusés depuis un système");
    }
    if (etat == Etat::ArreteParUneErreur) {
      refuser_moment("arrêté par l'erreur d'un système, à l'instant " +
                     std::to_string(maintenant.microsecondes()) + " µs");
    }
  }

  /// Instant où commence le prochain pas, tous systèmes confondus.
  [[nodiscard]] std::uint64_t prochain_debut() const {
    std::uint64_t premier = jamais;
    for (const Inscrit& inscrit : inscrits) {
      premier = (std::min)(premier, inscrit.debut());
    }
    return premier;
  }

  Pool pool;
  std::vector<Inscrit> inscrits{};  ///< par priorité, puis dans l'ordre des inscriptions
  core::Instant maintenant{};
  Etat etat{Etat::Repos};
};

Ordonnanceur::Ordonnanceur(std::size_t nb_threads) {
  if (nb_threads < 1 || nb_threads > nb_threads_max) {
    refuser_argument(std::to_string(nb_threads) + " threads demandés ; il en faut de 1 à " +
                     std::to_string(nb_threads_max));
  }
  interne_ = std::make_unique<Interne>(nb_threads);
}

Ordonnanceur::~Ordonnanceur() = default;

void Ordonnanceur::ajouter(const Inscription& inscription, Systeme& systeme) {
  interne_->exiger_repos();
  if (interne_->maintenant > core::Instant{}) {
    refuser_moment("les systèmes s'inscrivent avant que le temps n'avance");
  }
  std::vector<Inscrit>& inscrits = interne_->inscrits;
  verifier(inscription, systeme, inscrits);
  // Après tous ceux de même priorité : à égalité, l'ordre des inscriptions est gardé.
  const auto place = std::upper_bound(inscrits.begin(), inscrits.end(), inscription.priorite,
                                      [](int priorite, const Inscrit& inscrit) {
                                        return priorite < inscrit.inscription().priorite;
                                      });
  inscrits.insert(place, Inscrit{inscription, systeme});
}

void Ordonnanceur::avancer_jusqua(core::Instant fin) {
  Interne& interne = *interne_;
  interne.exiger_repos();
  if (fin < interne.maintenant) {
    refuser_argument("le temps ne recule pas : instant " + std::to_string(fin.microsecondes()) +
                     " µs demandé, instant " + std::to_string(interne.maintenant.microsecondes()) +
                     " µs déjà atteint");
  }
  interne.etat = Interne::Etat::EnAvancement;
  try {
    for (std::uint64_t instant = interne.prochain_debut(); instant < en_microsecondes(fin);
         instant = interne.prochain_debut()) {
      interne.maintenant = core::Instant{static_cast<std::int64_t>(instant)};
      for (Inscrit& inscrit : interne.inscrits) {
        if (inscrit.debut() == instant) {
          inscrit.faire_un_pas(interne.pool);
        }
      }
    }
  } catch (...) {
    interne.etat = Interne::Etat::ArreteParUneErreur;
    throw;
  }
  interne.maintenant = fin;
  interne.etat = Interne::Etat::Repos;
}

core::Instant Ordonnanceur::maintenant() const noexcept {
  return interne_->maintenant;
}

}  // namespace alife::sched
