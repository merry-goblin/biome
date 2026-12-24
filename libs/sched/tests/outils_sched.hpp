// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique sched (tranche T0.9) : type exact d'une erreur, système
// dont les phases sont écrites dans le test, attente limitée d'un autre lot, affichage.
//
// Règle suivie par tous les tests : aucune assertion Catch2 ni RapidCheck dans une phase ou dans un
// lot. Le lot range un résultat à son numéro, et le test le vérifie après, dans son propre thread :
// une assertion qui échouerait dans un ouvrier arrêterait tout le programme.

#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <typeinfo>
#include <utility>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

#include "alife/core/aleatoire.hpp"
#include "alife/core/temps.hpp"
#include "alife/sched/lots.hpp"
#include "alife/sched/ordonnanceur.hpp"
#include "alife/sched/systeme.hpp"

// MSVC : avertissement C4702 (code inatteignable) désactivé dans les tests. Avant l'implémentation,
// une boucle par lots lève toujours une erreur ; une fois dépliée en Release, tout ce qui la suit
// est inatteignable. C'est un avertissement de génération de code : il se juge fonction par
// fonction, d'où une désactivation pour le reste du fichier.
#if defined(_MSC_VER)
#pragma warning(disable : 4702)
#endif

namespace alife::sched::tests {

using core::Instant;
using core::NumeroPas;
using core::Pas;
using core::Usage;

/// Nombres de threads des critères de déterminisme.
inline constexpr std::array<std::size_t, 4> nombres_de_threads{1, 2, 8, 16};

// --- Erreurs ------------------------------------------------------------------------------------

/// Type exact d'une erreur. std::invalid_argument et std::out_of_range dérivent de
/// std::logic_error : CHECK_THROWS_AS ne les distinguerait pas.
enum class Erreur : std::uint8_t { Aucune, ArgumentInvalide, HorsBornes, Logique, Autre };

inline Erreur type_exact(const std::exception& erreur) {
  if (typeid(erreur) == typeid(std::invalid_argument)) {
    return Erreur::ArgumentInvalide;
  }
  if (typeid(erreur) == typeid(std::out_of_range)) {
    return Erreur::HorsBornes;
  }
  if (typeid(erreur) == typeid(std::logic_error)) {
    return Erreur::Logique;
  }
  return Erreur::Autre;
}

/// Ce que lève cet appel. `message`, s'il est donné, reçoit le texte de l'erreur.
template <class Appel>
Erreur erreur_de(const Appel& appel, std::string* message = nullptr) {
  try {
    appel();
  } catch (const std::exception& erreur) {
    if (message != nullptr) {
      *message = erreur.what();
    }
    return type_exact(erreur);
  }
  return Erreur::Aucune;
}

/// Erreur levée par un lot, ou par une phase : un type que sched ne connaît pas.
class ErreurDEssai final : public std::runtime_error {
 public:
  explicit ErreurDEssai(const std::string& lieu) : std::runtime_error{lieu} {}
};

/// Message de l'ErreurDEssai que lève cet appel ; une phrase s'il ne lève rien ou autre chose.
template <class Appel>
std::string message_d_essai(const Appel& appel) {
  try {
    appel();
  } catch (const ErreurDEssai& erreur) {
    return erreur.what();
  } catch (const std::exception& erreur) {
    return std::string{"une autre erreur : "} + erreur.what();
  } catch (...) {
    return "une erreur d'un autre type";
  }
  return "aucune erreur";
}

// --- Systèmes -----------------------------------------------------------------------------------

/// Système dont les phases sont des fonctions données par le test ; une phase absente ne fait rien.
class SystemeDEssai final : public Systeme {
 public:
  using Phase = std::function<void(const Contexte&)>;

  struct Phases {
    Phase dans_preparer{};
    Phase dans_resoudre{};
    Phase dans_appliquer{};
  };

  explicit SystemeDEssai(Phases phases) : phases_{std::move(phases)} {}

  void preparer(const Contexte& contexte) override { lancer(phases_.dans_preparer, contexte); }
  void resoudre(const Contexte& contexte) override { lancer(phases_.dans_resoudre, contexte); }
  void appliquer(const Contexte& contexte) override { lancer(phases_.dans_appliquer, contexte); }

 private:
  static void lancer(const Phase& phase, const Contexte& contexte) {
    if (phase) {
      phase(contexte);
    }
  }

  Phases phases_;
};

/// Exécute ce travail une fois, dans la phase appliquer d'un système, avec ce nombre de threads.
inline void dans_une_phase(std::size_t nb_threads, const SystemeDEssai::Phase& travail) {
  SystemeDEssai systeme{{.dans_appliquer = travail}};
  Ordonnanceur ordonnanceur{nb_threads};
  ordonnanceur.ajouter({.nom = "essai", .periode = Pas{1}}, systeme);
  ordonnanceur.avancer_jusqua(Instant{1});
}

// --- Attentes entre lots ------------------------------------------------------------------------

/// Signal donné une fois, attendu par un seul thread, qui se réveille aussitôt. Pour une longue
/// chaîne de lots qui s'attendent l'un l'autre : Echeance::attendre fait de petites pauses, et sous
/// Windows la plus courte dure environ 16 ms.
class Signal {
 public:
  void donner() {
    {
      const std::lock_guard verrou{mutex_};
      donne_ = true;
    }
    condition_.notify_one();
  }

  /// Rend faux si le signal n'est pas donné avant cet instant.
  bool attendre_jusqua(std::chrono::steady_clock::time_point fin) {
    std::unique_lock verrou{mutex_};
    return condition_.wait_until(verrou, fin, [this] { return donne_; });
  }

 private:
  std::mutex mutex_{};
  std::condition_variable condition_{};
  bool donne_{false};
};

/// Échéance commune à tous les lots d'une boucle. Un ordonnanceur correct ne l'atteint jamais, même
/// sur une machine très chargée : elle ne sert qu'à faire échouer vite un ordonnanceur fautif, au
/// lieu de le laisser bloqué.
class Echeance {
 public:
  /// Attend que la condition soit vraie. Rend faux, et le retient, si l'échéance passe avant.
  template <class Condition>
  bool attendre(const Condition& condition) {
    for (int tour = 0; !condition(); ++tour) {
      if (std::chrono::steady_clock::now() >= fin_) {
        depassee_ = true;
        return false;
      }
      // Laisser la main ; et, si l'attente dure, laisser aussi le processeur : le lot attendu peut
      // être dans un thread que la machine n'a pas encore servi.
      if (tour < 200) {
        std::this_thread::yield();
      } else {
        std::this_thread::sleep_for(std::chrono::milliseconds{1});
      }
    }
    return true;
  }

  /// De même pour un signal.
  bool attendre_signal(Signal& attendu) {
    if (attendu.attendre_jusqua(fin_)) {
      return true;
    }
    depassee_ = true;
    return false;
  }

  [[nodiscard]] bool depassee() const { return depassee_; }

 private:
  std::chrono::steady_clock::time_point fin_{std::chrono::steady_clock::now() +
                                             std::chrono::seconds{10}};
  std::atomic<bool> depassee_{false};
};

/// Boucle de n lots où chacun attend l'arrivée de tous les autres. Rend vrai s'ils se sont trouvés
/// tous ensemble. `erreur` : tous les lots lèvent ensuite une erreur, attrapée ici.
inline bool tous_ensemble(const Contexte& contexte, std::size_t n, bool erreur = false) {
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

}  // namespace alife::sched::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::sched::tests::Erreur> {
  static std::string convert(alife::sched::tests::Erreur erreur) {
    switch (erreur) {
      case alife::sched::tests::Erreur::Aucune:
        return "aucune erreur";
      case alife::sched::tests::Erreur::ArgumentInvalide:
        return "std::invalid_argument";
      case alife::sched::tests::Erreur::HorsBornes:
        return "std::out_of_range";
      case alife::sched::tests::Erreur::Logique:
        return "std::logic_error";
      case alife::sched::tests::Erreur::Autre:
        break;
    }
    return "une erreur d'un autre type";
  }
};

template <>
struct StringMaker<alife::sched::Lot> {
  static std::string convert(const alife::sched::Lot& lot) {
    return "lot " + std::to_string(lot.numero) + " [" + std::to_string(lot.debut) + ", " +
           std::to_string(lot.fin) + ")";
  }
};

template <>
struct StringMaker<alife::core::Instant> {
  static std::string convert(const alife::core::Instant& instant) {
    return "Instant{" + std::to_string(instant.microsecondes()) + "}";
  }
};

}  // namespace Catch
