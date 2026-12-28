// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"

// Monde de particules : un monde factice, sans biologie, qui fait travailler ensemble core,
// spatial, sched et metrics (tranche T0.11). Contrat complet : fiche de tranche « conception/07
// Tranches/T0.11 - Monde de particules, commandes, rejeu.md », section 1.
//
// Réservé à la vérification : tests des briques et scénarios du palier 0. Aucun modèle ne s'appuie
// dessus. Une application ne le modifie jamais directement : elle passe par command::Simulation,
// qui tient le journal et ne donne ce monde qu'en lecture.
//
// Des particules errent dans le plan ; deux particules proches s'échangent de l'énergie ; un
// réservoir paie celle des particules ajoutées et reçoit celle des particules retirées. La somme
// du réservoir et des particules ne change jamais, aux arrondis près.
//
// À chaque instant, dans cet ordre :
//   1. la mesure, s'il y a un registre : période du mouvement, plus petite priorité ;
//   2. le mouvement : période Depart::periode_mouvement ;
//   3. l'échange : période Depart::periode_echange ; il lit les positions que le mouvement vient
//      d'écrire.
//
// Les formules des contrats sont fixées, ordre des opérations compris. Elles n'emploient ni sinus,
// ni exponentielle, seulement des opérations dont l'arrondi est fixé par la norme IEEE 754 : le
// hash ne dépend ni du nombre de threads, ni de Debug ou Release, et on l'attend égal sous Linux et
// sous Windows, ce que le projet n'exige pas (ADR-0025).
//
// Domaine : côtés du monde de 10^-3 à 10^6 m ; énergies nulles, ou de 10^-100 à 10^100 J. Au-delà,
// aucune valeur n'est refusée pour cette raison, mais rien n'est promis.

namespace alife::metrics {
class Registry;
}  // namespace alife::metrics

namespace alife::world {

/// Une particule. Position et vitesse ont leur z à 0 (ADR-0021).
struct Particle {
  core::EntityId id{};
  core::Vec3<float> position{};  ///< en mètres, dans l'espace du monde (spatial::Espace::contient)
  core::Vec3<float> velocity{};  ///< en mètres par seconde neuronale
  core::Energy energy{};         ///< jamais négative

  friend bool operator==(const Particle&, const Particle&) = default;
};

/// Paramètres du monde, modifiables en cours de simulation (MondeParticules::regler).
struct Parameters {
  /// Plus grande vitesse sur chaque axe, en m/s. De 0 à 1 000 000.
  double max_speed{1.0};

  /// Part de hasard dans la vitesse, à chaque pas de mouvement. De 0 (ligne droite) à 1 (vitesse
  /// entièrement tirée au sort à chaque pas).
  double agitation{0.1};

  /// Distance jusqu'à laquelle deux particules s'échangent de l'énergie, en m, bord compris. De 0
  /// (seulement des particules confondues) à 1 000 000.
  double exchange_range{1.0};

  /// Force de l'échange, de 0 (aucun) à 1 (deux particules seules ensemble égalisent leurs énergies
  /// en un pas).
  double exchange_fraction{0.5};

  friend bool operator==(const Parameters&, const Parameters&) = default;
};

/// Nom d'un paramètre, dans l'ordre des champs de Parametres.
enum class Parameter : std::uint8_t { MaxSpeed, Agitation, ExchangeRange, ExchangeFraction };

/// Point de départ d'une simulation : tout ce qu'il faut pour refaire l'état à l'instant 0. Avec le
/// journal des commandes, il suffit à rejouer la simulation.
///
///   const Depart depart{.graine = 7,
///                       .espace = spatial::Espace{{30.0F, 30.0F}, spatial::Topologie::Tore},
///                       .nombre_particules = 200,
///                       .energie_totale = core::Energie{1000.0},
///                       .energie_max_initiale = core::Energie{4.0}};
struct Setup {
  std::uint64_t seed{};
  spatial::Space space;
  Parameters parameters{};

  /// Particules présentes à l'instant 0, d'identifiants 1, 2, 3… Peut être 0 : une particule placée
  /// à la main s'ajoute par une commande datée de 0.
  ///
  /// Placement de la particule n, d'après le flux (n, PlacementInitial, pas 0) de la graine. En
  /// float, avec u un nouvel uniformef() à chaque fois et V = (float) vitesse_max, dans cet ordre :
  ///   x = u * côté x ; y = u * côté y ; vitesse x = V * (2 * u - 1) ; vitesse y, de même ;
  /// puis, en double, énergie = energie_max_initiale * uniforme().
  std::size_t particle_count{0};

  /// Énergie du monde entier : le réservoir avant que les particules du départ soient payées, par
  /// une soustraction pour chacune, dans l'ordre des identifiants. C'est la valeur dont l'énergie
  /// totale ne s'écarte jamais.
  core::Energy total_energy{};

  /// Plus grande énergie d'une particule du départ.
  core::Energy max_initial_energy{};

  core::Step movement_period{10'000};
  core::Step exchange_period{20'000};
};

/// Pourquoi une modification est refusée. S'il y a plusieurs raisons, la première dans cet ordre.
enum class Rejection : std::uint8_t {
  None,                   ///< modification faite
  PositionOutsideWorld,   ///< Espace::contient est faux ; NaN et infinis compris
  InvalidVelocity,        ///< NaN ou infinie
  InvalidEnergy,          ///< négative, NaN ou infinie
  InsufficientReservoir,  ///< le réservoir contient moins que l'énergie demandée
  UnknownParticle,        ///< identifiant jamais attribué, ou particule déjà retirée
  InvalidValue,           ///< hors du domaine écrit dans Parametres ; NaN compris
};

/// Ce que donne une modification.
struct Response {
  Rejection rejection{Rejection::None};
  core::EntityId entity{};  ///< particule ajoutée ou retirée ; 0 pour un réglage ou un refus

  friend bool operator==(const Response&, const Response&) = default;
};

/// Le monde de particules, avec son horloge et ses threads. Employé par un seul thread à la fois ;
/// des mondes différents sont indépendants.
///
/// Mesures, si un registre est donné (metrics) ; elles ne changent ni l'état, ni le hash.
///   - Séries : `energie_totale` (J), réservoir et particules ; `energie_reservoir` (J) ;
///     `particules` (1), leur nombre ; `particules_hors_monde` (1), toujours 0 si le mouvement est
///     juste. Une mesure à chaque pas de mouvement, avant tout système et après les commandes de
///     cet instant.
///     L'énergie totale se somme par lots de 256 particules, dans l'ordre des identifiants, à
///     partir du réservoir (sched::Contexte::sommer). La mesure de l'instant T se fait dans le pas
///     qui commence à T : elle manque encore après avancer_jusqua(T).
///   - Événements, à l'instant de la modification : `ajout` et `retrait`, de champs `energie` (J),
///     `x` et `y` (m). Ni les particules du départ, ni les refus n'en produisent.
///
/// Après une erreur autre que std::invalid_argument, à la construction comme ensuite (mémoire
/// épuisée, par exemple), abandonner le monde et son registre : un pas peut être resté à moitié
/// fait, et le registre à moitié rempli.
class ParticleWorld {
 public:
  /// Monde à l'instant 0. `nb_threads` : comme sched::Ordonnanceur ; ne change que la vitesse.
  /// `registre` : nullptr pour ne rien mesurer ; sinon, un registre par monde, qui vit plus
  /// longtemps que lui.
  ///
  /// Lève std::invalid_argument si un paramètre est hors de son domaine, si une énergie du départ
  /// est négative ou n'est pas finie, si nombre_particules * energie_max_initiale dépasse
  /// energie_totale, si nb_threads est hors de son domaine, ou si le registre contient déjà une
  /// série ou un type d'événements de même nom. Le registre n'a alors pas changé : on peut
  /// corriger ce qui est refusé et réessayer avec lui. Il peut contenir d'autres séries et d'autres
  /// types d'événements ; le monde n'y touche jamais.
  ParticleWorld(const Setup& world_setup, std::size_t thread_count,
                metrics::Registry* registry = nullptr);

  /// Ni copiable ni déplaçable.
  ParticleWorld(const ParticleWorld&) = delete;
  ParticleWorld& operator=(const ParticleWorld&) = delete;
  ParticleWorld(ParticleWorld&&) = delete;
  ParticleWorld& operator=(ParticleWorld&&) = delete;
  ~ParticleWorld();

  // --- Lecture ---

  /// Le départ donné à la construction, inchangé ; les paramètres courants sont dans parametres().
  [[nodiscard]] const Setup& setup() const noexcept;

  [[nodiscard]] const Parameters& parameters() const noexcept;

  /// Les particules, par identifiant croissant. Vue valable jusqu'au prochain appel qui n'est pas
  /// const.
  [[nodiscard]] std::span<const Particle> particles() const noexcept;

  /// Jamais négatif.
  [[nodiscard]] core::Energy reservoir() const noexcept;

  /// Comme sched::Ordonnanceur : tous les pas qui commencent avant cet instant sont faits, aucun de
  /// ceux qui commencent à lui ou après.
  [[nodiscard]] core::Instant now() const noexcept;

  /// Hash de tout ce qui change au cours du temps et décide de la suite. Avec le même départ, deux
  /// mondes de même hash ont le même avenir, à commandes égales. Valeurs ajoutées à un
  /// core::HacheurEtat, dans cet ordre :
  ///   1. maintenant() en microsecondes ; dernier identifiant attribué, 0 s'il n'y en a pas ;
  ///   2. réservoir ; vitesse_max ; agitation ; portee_echange ; part_echangee ;
  ///   3. nombre de particules, puis, pour chacune, par identifiant croissant : identifiant,
  ///      position x, y, z, vitesse x, y, z, énergie.
  /// N'y sont pas : le départ (graine, espace, périodes), qui ne change jamais, et ce qui se
  /// recalcule ou n'agit pas (index spatial, nombre de threads, mesures).
  [[nodiscard]] std::uint64_t hash() const noexcept;

  // --- Écriture : réservé à la brique command et aux tests de world ---

  /// Avance le temps, comme sched::Ordonnanceur::avancer_jusqua, mêmes erreurs comprises.
  ///
  /// Mouvement, pour chaque particule, d'après le flux (id, Mouvement, numéro du pas) de la graine.
  /// En float, sur l'axe x puis sur l'axe y, avec u un nouvel uniformef(), V = (float) vitesse_max,
  /// a = (float) agitation et dt = (float) core::vers_duree(periode_mouvement).valeur() :
  ///   c = V * (2 * u - 1) ; v = std::clamp((1 - a) * v + a * c, -V, V) ; p = p + v * dt.
  /// Quand V vaut 0, une autre écriture de la même borne que std::clamp peut donner un zéro de
  /// l'autre signe, donc un autre hash.
  ///
  /// Puis, en tore, spatial::Espace::replier. Avec des murs, la particule rebondit autant de fois
  /// qu'il faut ; sur chaque axe, de côté L :
  ///   r = std::fmod(p, 2 * L) ; si r < 0, r = r + 2 * L ; si r > L, r = 2 * L - r et v = -v ;
  ///   résultat r + 0.
  ///
  /// Échange, entre deux particules i et j dont la distance core::norme(espace.ecart(i, j)) est
  /// inférieure ou égale à (float) portee_echange. Chaque paire compte une fois, i étant le plus
  /// petit identifiant. En double, avec n le nombre de voisines d'une particule à cette portée :
  ///   q = part_echangee * (énergie i - énergie j) / (1 + max(n_i, n_j)),
  /// de gauche à droite, toutes les énergies étant celles d'avant l'échange. Ensuite seulement,
  /// paire par paire, i perd q et j gagne q. Ordre des paires : i croissant ; pour un même i,
  /// distance croissante, puis j croissant.
  ///
  /// Une particule entourée donne donc une part plus petite à chacune : elle ne peut pas donner
  /// plus qu'elle n'a. Son énergie reste, aux arrondis près, entre la plus petite et la plus grande
  /// de celles qu'elle et ses voisines avaient avant l'échange.
  void advance_to(core::Instant end);

  // Les trois fonctions suivantes agissent aussitôt, à l'instant maintenant() : après tous les pas
  // qui commencent avant lui, avant tous ceux qui commencent à lui. Un refus ne change rien, pas
  // même le prochain identifiant.

  /// Ajoute une particule, payée par le réservoir, sous le prochain identifiant. En tore, une
  /// position égale au côté est hors du monde. Une vitesse au-delà de vitesse_max est permise : le
  /// prochain mouvement l'y ramène.
  Response add(core::Vec2<float> position, core::Vec2<float> velocity, core::Energy energy);

  /// Retire une particule ; son énergie va au réservoir. Son identifiant ne sert plus jamais.
  Response remove(core::EntityId id);

  /// Change un paramètre.
  Response set_parameter(Parameter parameter, double value);

 private:
  class Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace alife::world
