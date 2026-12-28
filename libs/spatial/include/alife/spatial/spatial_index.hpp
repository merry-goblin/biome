// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "alife/core/entity_id.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"

// Index spatial horizontal (tranche T0.8). Contrat complet : fiche de tranche
// « conception/07 Tranches/T0.8 - Index spatial et topologie.md », section 1.
//
//   Index index{Espace{{100.0F, 100.0F}, Topologie::Tore},
//               {.portee_max = 15.0F, .rayon_max = 3.0F, .taille_cellule = 2.5F}};
//   index.reconstruire(elements);                       // à chaque pas de l'horloge du corps
//   std::vector<Resultat> voisins;                      // un tableau par thread, réemployé
//   index.disque(position, 5.0F, {.categories = plantes, .sauf = moi}, voisins);
//
// Chaque requête rend exactement ce que rendrait l'examen de tous les éléments, un par un, avec
// les formules écrites dans son contrat, évaluées en float dans l'ordre écrit : la grille ne fait
// que gagner du temps.
//
// Domaine : cette égalité vaut pour un monde dont les côtés mesurent de 10^-15 à 10^18 m. En
// dehors, les carrés des distances sortent de la plage des float : une réponse peut différer de
// l'examen un par un, et aucune erreur ne le signale.
//
// Emploi en parallèle : toutes les fonctions const peuvent être appelées par plusieurs threads à
// la fois sur le même index, chacun avec son tableau de sortie ; jamais pendant un reconstruire.

namespace alife::spatial {

/// Un disque à indexer. Une entité peut en avoir plusieurs, avec le même identifiant (la canopée
/// et les racines d'une plante) : chacun est un élément à part entière.
struct Element {
  core::EntityId id{};           ///< jamais IdEntite{0}, « aucune entité »
  core::Vec2<float> position{};  ///< centre du disque, dans l'espace (Espace::replier)
  float radius{};                 ///< de 0 à ReglagesIndex::rayon_max
  std::uint32_t categories{};    ///< un bit par catégorie ; 0 : jamais trouvé
};

/// Éléments qu'une requête retient : ceux qui ont au moins un bit en commun avec `categories`
/// ((element.categories & categories) != 0), sauf ceux de l'entité `sauf`. Par défaut : tout
/// élément d'au moins une catégorie, sans exclusion.
struct Filter {
  std::uint32_t categories{0xFFFFFFFFU};
  core::EntityId excluded{};  ///< pour qu'un animal ne se voie pas lui-même
};

/// Un élément trouvé.
struct Result {
  core::EntityId id{};
  float distance{};        ///< en mètres ; ce qu'elle mesure est dit par chaque requête
  std::uint32_t index{};  ///< rang de l'élément dans la suite donnée à reconstruire

  friend constexpr bool operator==(const Result&, const Result&) = default;
};

/// Limites annoncées d'avance, et réglage de vitesse. Longueurs en mètres. L'index borne le nombre
/// de cellules : une taille minuscule, ou plus grande que le monde, est permise.
struct SpatialIndexSettings {
  float max_range{};      ///< plus grande portée d'un cône ou d'un rayon ; finie, >= 0
  float max_radius{};       ///< plus grand rayon d'un élément ; fini, >= 0
  float cell_size{};  ///< finie, > 0 ; change la vitesse, jamais un résultat
};

/// Index des disques d'un monde, reconstruit en entier à chaque changement.
///
/// Ordre des résultats, partout : distance croissante, puis identifiant croissant, puis indice
/// croissant. Il ne dépend ni de la grille, ni du nombre de threads, ni (à l'indice près) de
/// l'ordre des éléments.
///
/// Points de départ des requêtes : tout point fini est accepté ; il est d'abord replié par
/// Espace::replier (avec des murs, il peut donc rester hors du monde). Ci-dessous, « départ »
/// désigne le point replié et ecart celui de l'espace de l'index.
///
/// Erreurs : std::invalid_argument, avant tout effet ; le tableau de sortie garde alors son
/// contenu. Sinon, son contenu est remplacé ; une requête n'alloue rien d'autre, et rien du tout si
/// la capacité du tableau suffit aux résultats.
class SpatialIndex {
 public:
  /// Lève std::invalid_argument si un réglage est hors de son domaine et, en tore, si le monde est
  /// trop petit : son plus petit côté doit dépasser strictement 2 * (portee_max + rayon_max)
  /// (ADR-0046). Sinon, un rayon pourrait viser la mauvaise image d'un disque. Le message donne le
  /// côté, le minimum, la portée et le rayon, en mètres.
  SpatialIndex(Space world, SpatialIndexSettings settings);

  /// L'espace donné à la construction : son ecart mène du départ d'une requête à un élément trouvé.
  [[nodiscard]] const Space& space() const noexcept;

  /// Remplace le contenu de l'index. Les éléments sont copiés. Une suite vide est permise.
  ///
  /// Lève std::invalid_argument, en gardant le contenu précédent, si un élément a l'identifiant 0,
  /// une position hors de l'espace ou non finie, ou un rayon hors de [0, rayon_max] ; le message
  /// donne son indice. Lève std::length_error au-delà de 2^32 - 1 éléments.
  void rebuild(std::span<const Element> elements);

  /// Éléments dont le CENTRE est à `rayon` ou moins du départ. `rayon` : fini, >= 0, sans autre
  /// limite. Avec e = ecart(départ, position) : retenu si core::norme(e) <= rayon ; la distance
  /// rendue est core::norme(e).
  void disk(core::Vec2<float> center, float radius, Filter filter,
              std::vector<Result>& output) const;

  /// Les k premiers éléments dans l'ordre des résultats, distance au CENTRE comme pour disque, sans
  /// limite de portée ; tous ceux que le filtre retient s'il y en a moins de k. k quelconque, 0
  /// compris (sortie vide). Un filtre qui ne retient presque rien fait parcourir tout le monde.
  void k_nearest(core::Vec2<float> center, std::size_t k, Filter filter,
                      std::vector<Result>& output) const;

  /// Éléments dont le CENTRE est dans le cône. `direction` : axe du cône, de longueur quelconque ;
  /// `demi_angle` : en radians, de 0 à std::numbers::pi_v<float> ; `portee` : de 0 à portee_max.
  /// Avec e = ecart(départ, position), u = core::normalise(direction) et d = core::norme(e) :
  /// retenu si d <= portee et si core::produit_scalaire(e, u) >= std::cos(demi_angle) * d ; la
  /// distance rendue est d. Pour le plus grand demi-angle, seul d <= portee compte. Un élément
  /// confondu avec le départ est donc toujours retenu.
  /// Lève aussi std::invalid_argument si la direction n'est pas finie, ou si u est nul.
  void cone(core::Vec2<float> origin, core::Vec2<float> direction, float half_angle, float range,
            Filter filter, std::vector<Result>& output) const;

  /// Premier disque rencontré par un rayon : le premier, dans l'ordre des résultats, de ceux dont
  /// le BORD est touché. `direction` et `portee` : comme pour cone. Avec e = ecart(départ,
  /// position), R le rayon de l'élément, u = core::normalise(direction),
  /// b = core::produit_scalaire(e, u) et h = core::produit_vectoriel(u, e), le disque est touché si
  ///   core::norme(e) > R,  b > 0,  std::abs(h) <= R  et  t <= portee,
  /// où t = std::max(0.0F, b - std::sqrt(R * R - h * h)) est la distance rendue, du départ au point
  /// d'entrée. Un disque qui contient le départ, bord compris, n'est donc jamais touché : on voit
  /// au-delà. Rend std::nullopt si aucun disque n'est touché. Mêmes erreurs que cone.
  [[nodiscard]] std::optional<Result> first_hit(core::Vec2<float> origin,
                                                       core::Vec2<float> direction, float range,
                                                       Filter filter) const;

 private:
  // Grille régulière, refaite à chaque reconstruction. Une requête ne visite que les cellules qui
  // peuvent contenir une réponse, élargies d'une marge d'arrondi ; le verdict, lui, suit les
  // formules ci-dessus, sans marge. Raisonnement : src/index.cpp.

  /// Cellules qui se suivent sur un axe ; après la dernière du monde vient la première.
  struct CellSpan {
    int first{};
    int count{};
  };

  /// Un axe du monde, coupé en cellules égales.
  struct Axis {
    double meters_per_cell{};
    double cells_per_meter{};
    int count{};
    bool torus{};

    [[nodiscard]] int cell(double x) const;
    [[nodiscard]] CellSpan cell_span(int start, int end) const;
  };

  [[nodiscard]] Axis split(float side, double min_cell) const;
  [[nodiscard]] double margin(double length) const;
  void check_range(float range) const;

  template <class Action>
  void visit(CellSpan x_span, CellSpan y_span, Filter filter, const Action& action) const;
  template <class Action>
  void visit_around(core::Vec2<float> from, float radius, Filter filter,
                      const Action& action) const;
  template <class Action, class Finished>
  void visit_rings(core::Vec2<float> from, Filter filter, const Action& action,
                           const Finished& finished) const;
  template <class Action, class Finished>
  void visit_path(core::Vec2<float> from, core::Vec2<float> u, float range, Filter filter,
                      const Action& action, const Finished& finished) const;

  Space space_;
  SpatialIndexSettings settings_{};
  float present_radius_{};  ///< plus grand rayon des éléments présents
  Axis columns_{};
  Axis rows_{};
  /// Les éléments de la cellule c ont les rangs debuts_[c] à debuts_[c + 1] - 1.
  std::vector<std::uint32_t> starts_{};
  std::vector<Element> elements_{};       ///< rangés par cellule, ligne par ligne
  std::vector<std::uint32_t> indices_{};  ///< indice de chacun dans la suite donnée
};

}  // namespace alife::spatial
