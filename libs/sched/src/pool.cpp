// SPDX-License-Identifier: MIT
#include "pool.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <exception>
#include <limits>
#include <mutex>
#include <utility>

#include "alife/sched/chunks.hpp"

namespace alife::sched {

namespace {

/// Une exception sortie d'un lot, avec le numéro de ce lot.
struct ErreurDeLot {
  /// Plus grand que tout numéro de lot : un découpage a au plus 2^64 - 1 lots, numérotés de 0.
  static constexpr std::size_t aucun_lot = (std::numeric_limits<std::size_t>::max)();

  std::size_t numero{aucun_lot};
  std::exception_ptr exception{};

  /// Garde, des deux, celle du plus petit numéro ; l'autre est détruite avant le retour.
  void garder_la_plus_petite(ErreurDeLot autre) {
    if (autre.numero < numero) {
      std::swap(*this, autre);
    }
  }
};

}  // namespace

// --- Une boucle ---------------------------------------------------------------------------------

/// Une boucle en cours. Elle vit sur la pile du thread qui la lance : celui-ci ne rend la main
/// qu'une fois tous les ouvriers sortis (fermer).
class Pool::Boucle {
 public:
  Boucle(const Decoupage& lots, const void* action, Appel appeler)
      : lots_{lots}, action_{action}, appeler_{appeler} {}

  /// Prend des lots et les exécute, tant qu'il en reste, malgré les erreurs : aucune ne sort d'ici.
  /// Appelée par chacun des threads qui se partagent la boucle ; rend l'erreur du plus petit numéro
  /// parmi les lots de cet appel. Au retour, tous les lots sont pris, pas forcément finis.
  ///
  /// Quel thread prend quel lot change d'une exécution à l'autre, mais ne se voit pas : un lot ne
  /// connaît que son numéro et ses bornes.
  ErreurDeLot faire_des_lots() noexcept {
    ErreurDeLot premiere;
    for (std::size_t numero = prochain_++; numero < lots_.nombre_lots(); numero = prochain_++) {
      try {
        appeler_(action_, lots_.lot(numero));
      } catch (...) {
        // Un thread prend des numéros croissants : sa première erreur est celle du plus petit.
        if (!premiere.exception) {
          premiere = {numero, std::current_exception()};
        }
      }
    }
    return premiere;
  }

  /// Erreur du plus petit numéro parmi les lots des ouvriers sortis. Écrite par eux sous le verrou
  /// du pool, lue par l'appelant quand tous sont sortis.
  ErreurDeLot& erreur_des_ouvriers() { return erreur_des_ouvriers_; }

 private:
  Decoupage lots_;
  const void* action_;
  Appel appeler_;
  std::atomic<std::size_t> prochain_{0};  ///< numéro du prochain lot à prendre
  ErreurDeLot erreur_des_ouvriers_{};
};

// --- Côté appelant ------------------------------------------------------------------------------

Pool::Pool(std::size_t nb_threads) : reveils_(nb_threads - 1) {
  threads_.reserve(reveils_.size());
  try {
    for (std::size_t rang = 0; rang < reveils_.size(); ++rang) {
      threads_.emplace_back([this, rang] { servir(rang); });
    }
  } catch (...) {
    // Le destructeur du pool ne sera pas appelé, mais celui de threads_ attendra les threads déjà
    // créés : sans cette demande, il les attendrait toujours.
    demander_arret();
    throw;
  }
}

Pool::~Pool() {
  demander_arret();
}

void Pool::executer(const Decoupage& lots, const void* action, Appel appeler) {
  Boucle boucle{lots, action, appeler};
  ErreurDeLot erreur;
  if (boucle_en_cours_) {
    // Appel depuis un lot : la boucle interne se fait ici, sans les autres threads. Les attendre
    // bloquerait tout s'ils attendaient eux aussi (fiche de référence « Lots déterministes et
    // tâches de Jolt », section 6). Plusieurs lots peuvent passer ici à la fois : rien du pool
    // n'est écrit.
    erreur = boucle.faire_des_lots();
  } else {
    // Mêmes lots, par le même chemin, quel que soit le nombre de threads ; seuls changent les
    // renforts. Sans renfort (0 ou 1 lot, ou un seul thread), le verrou ne sert pas.
    const std::size_t nombre = lots.nombre_lots();
    const std::size_t renforts = nombre > 1 ? (std::min)(reveils_.size(), nombre - 1) : 0;
    boucle_en_cours_ = true;
    if (renforts > 0) {
      ouvrir(boucle, renforts);
    }
    erreur = boucle.faire_des_lots();
    if (renforts > 0) {
      fermer();
      erreur.garder_la_plus_petite(std::move(boucle.erreur_des_ouvriers()));
    }
    boucle_en_cours_ = false;
  }
  if (erreur.exception) {
    std::rethrow_exception(std::move(erreur.exception));
  }
}

/// Propose la boucle aux ouvriers, avec `renforts` places, et en réveille autant.
///
/// Aucun réveil ne se perd. Un ouvrier appelé dort sur sa condition, et la notification le
/// réveille, ou ne dort pas encore, et lira places_ sous le verrou avant de dormir. Un ouvrier non
/// appelé, encore éveillé après la boucle d'avant, peut prendre une place ; l'appelé qui n'en
/// trouve plus se rendort. Toutes les places finissent donc par être prises, sauf si l'appelant
/// ferme avant.
///
/// Avec au moins autant de threads que de lots, tous les lots peuvent tourner en même temps, parce
/// qu'un ouvrier ne quitte une boucle que lorsque tous ses lots sont pris. Tant qu'il reste un lot
/// à prendre, aucun ouvrier entré n'est ressorti : les places vont à des ouvriers différents.
///
/// Ensuite, un ouvrier qui sort peut reprendre aussitôt une place restante, et entrer ainsi
/// plusieurs fois dans la même boucle. C'est courant quand les lots sont courts, et sans danger :
/// s'il reste une place, l'appelant n'a pas encore fermé, et la boucle est valable ; il n'y a plus
/// de lot à prendre, donc pas d'erreur à rendre ; et chaque entrée consomme une place.
///
/// noexcept, comme fermer : une erreur du verrou laisserait des ouvriers sur une boucle détruite ;
/// mieux vaut alors arrêter le programme.
void Pool::ouvrir(Boucle& boucle, std::size_t renforts) noexcept {
  {
    const std::lock_guard garde{verrou_};
    boucle_ = &boucle;
    places_ = renforts;
  }
  for (std::size_t rang = 0; rang < renforts; ++rang) {
    reveils_[rang].notify_one();
  }
}

/// Attend la sortie de tous les ouvriers entrés dans la boucle, et n'en laisse plus entrer : celui
/// qui se réveille en retard ne trouve aucune place, et ne touche donc jamais à une boucle finie.
void Pool::fermer() noexcept {
  std::unique_lock garde{verrou_};
  places_ = 0;
  plus_personne_.wait(garde, [this] { return presents_ == 0; });
  boucle_ = nullptr;
}

/// Demande aux ouvriers de finir ; c'est la destruction de threads_ qui les attend. Un jthread ne
/// réveille pas de lui-même un thread qui dort sur une condition ordinaire (fiche T, section 8).
void Pool::demander_arret() noexcept {
  {
    const std::lock_guard garde{verrou_};
    arret_ = true;
  }
  for (std::condition_variable& reveil : reveils_) {
    reveil.notify_one();
  }
}

// --- Côté ouvrier -------------------------------------------------------------------------------

/// Vie d'un ouvrier : dormir, entrer dans la boucle proposée, y faire des lots, en sortir.
void Pool::servir(std::size_t rang) {
  std::unique_lock garde{verrou_};
  while (true) {
    reveils_[rang].wait(garde, [this] { return arret_ || places_ > 0; });
    if (arret_) {
      return;
    }
    --places_;
    ++presents_;  // à partir d'ici, l'appelant attend cet ouvrier : la boucle reste valable
    Boucle& boucle = *boucle_;
    garde.unlock();

    // Les exceptions sont rangées, et leurs catch quittés, avant de reprendre le verrou : sinon
    // ThreadSanitizer signale une fausse course sur leur compteur de références (fiche T,
    // section 4).
    ErreurDeLot erreur = boucle.faire_des_lots();

    garde.lock();
    boucle.erreur_des_ouvriers().garder_la_plus_petite(std::move(erreur));
    --presents_;  // dernier contact avec cette boucle, sauf s'il y entre de nouveau (ouvrir)
    if (presents_ == 0) {
      plus_personne_.notify_one();
    }
  }
}

}  // namespace alife::sched
