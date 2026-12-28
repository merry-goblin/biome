// SPDX-License-Identifier: MIT
#pragma once

// Outils communs aux tests de la brique spatial (tranche T0.8) :
//   - recherche exhaustive, écrite d'après les contrats des en-têtes, sans appeler Espace ni
//     Index : mêmes formules, même ordre d'opérations, en float. Les comparaisons sont donc
//     exactes, sans tolérance ;
//   - mondes et requêtes tirés au hasard, dans le domaine de la fiche (section 1, « Invariants »).
//
// RapidCheck ne tire, avec la graine fixe du projet, que la graine d'un monde et le nombre de ses
// éléments ; le reste en découle par l'aléatoire à compteur de core. Un élément ne dépend que de
// son rang : en cas d'échec, RapidCheck réduit le nombre d'éléments sans changer les autres.

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/random.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/spatial/spatial_index.hpp"

namespace alife::spatial::tests {

using core::EntityId;
using core::Vec2;

inline constexpr float infinity = std::numeric_limits<float>::infinity();
inline constexpr float quiet_nan = std::numeric_limits<float>::quiet_NaN();
inline constexpr float pi = std::numbers::pi_v<float>;

/// Le float juste au-dessus, le float juste au-dessous.
inline float just_above(float x) {
  return std::nextafter(x, infinity);
}
inline float just_below(float x) {
  return std::nextafter(x, -infinity);
}

/// Copie lue dans une variable volatile : le compilateur ne peut pas calculer son cosinus d'avance,
/// avec un arrondi qui serait différent.
inline float hide_from_compiler(float value) {
  volatile float copy = value;
  return copy;
}

/// Mêmes bits : distingue 0 de -0, ce que == ne fait pas.
inline bool same_bits(float a, float b) {
  return std::bit_cast<std::uint32_t>(a) == std::bit_cast<std::uint32_t>(b);
}
inline bool same_bits(Vec2<float> a, Vec2<float> b) {
  return same_bits(a.x, b.x) && same_bits(a.y, b.y);
}

// --- Affichage ----------------------------------------------------------------------------------

inline std::string to_text(float count) {
  std::ostringstream stream;
  stream.precision(std::numeric_limits<float>::max_digits10);
  stream << count;
  return stream.str();
}

inline std::string to_text(Vec2<float> v) {
  return "(" + to_text(v.x) + " ; " + to_text(v.y) + ")";
}

inline std::string to_text(const Result& r) {
  return std::to_string(r.id.value) + " a " + to_text(r.distance) + " m (indice " +
         std::to_string(r.index) + ")";
}

inline std::string to_text(const std::vector<Result>& results) {
  std::string list = std::to_string(results.size()) + " :";
  for (std::size_t i = 0; i < results.size() && i < 12; ++i) {
    list += " [" + to_text(results[i]) + "]";
  }
  return list;
}

// --- Monde et requête ---------------------------------------------------------------------------

/// Tout ce qu'il faut pour construire un index, et pour s'en passer.
struct World {
  Vec2<float> sides{};
  Topology shape{};
  SpatialIndexSettings settings{};
  std::vector<Element> elements{};
};

inline SpatialIndex build(const World& world) {
  SpatialIndex spatial_index{Space{world.sides, world.shape}, world.settings};
  spatial_index.rebuild(world.elements);
  return spatial_index;
}

enum class Kind { Disk, KNearest, Cone, FirstHit };

inline constexpr Kind all_kinds[] = {Kind::Disk, Kind::KNearest, Kind::Cone,
                                              Kind::FirstHit};

/// Paramètres des quatre requêtes à la fois : chacune prend les siens.
struct Query {
  Vec2<float> from{};
  float radius{};                      ///< disque
  std::size_t k{};                    ///< k_plus_proches
  Vec2<float> direction{1.0F, 0.0F};  ///< cone, premier_impact
  float half_angle{};                 ///< cone
  float range{};                     ///< cone, premier_impact
  Filter filter{};
};

/// Interroge l'index ; un regard rend une liste de zéro ou un résultat.
inline std::vector<Result> run_query(Kind kind, const SpatialIndex& spatial_index, const Query& r) {
  std::vector<Result> output;
  switch (kind) {
    case Kind::Disk:
      spatial_index.disk(r.from, r.radius, r.filter, output);
      break;
    case Kind::KNearest:
      spatial_index.k_nearest(r.from, r.k, r.filter, output);
      break;
    case Kind::Cone:
      spatial_index.cone(r.from, r.direction, r.half_angle, r.range, r.filter, output);
      break;
    case Kind::FirstHit:
      if (const auto hit = spatial_index.first_hit(r.from, r.direction, r.range, r.filter)) {
        output.push_back(*hit);
      }
      break;
  }
  return output;
}

// --- Recherche exhaustive, d'après les contrats -------------------------------------------------

/// Contrat de Espace::replier, sur un axe d'un tore.
inline float wrap_formula(float x, float side) {
  float r = std::fmod(x, side);
  if (r < 0.0F) {
    r = r + side;
  }
  if (r >= side) {
    r = 0.0F;
  }
  return r + 0.0F;
}

inline Vec2<float> wrap_formula(Vec2<float> point, Vec2<float> sides, Topology shape) {
  if (shape == Topology::Walls) {
    return point;
  }
  return {wrap_formula(point.x, sides.x), wrap_formula(point.y, sides.y)};
}

/// Contrat de Espace::ecart, sur un axe d'un tore.
inline float displacement_formula(float from, float to, float side) {
  float d = to - from;
  if (d >= side / 2.0F) {
    d = d - side;
  } else if (d < -side / 2.0F) {
    d = d + side;
  }
  return d;
}

inline Vec2<float> displacement_formula(Vec2<float> from, Vec2<float> to, Vec2<float> sides,
                                 Topology shape) {
  if (shape == Topology::Walls) {
    return {to.x - from.x, to.y - from.y};
  }
  return {displacement_formula(from.x, to.x, sides.x), displacement_formula(from.y, to.y, sides.y)};
}

/// Verdict d'une requête sur un élément : la distance à rendre, ou rien. `e` : écart du départ
/// replié à l'élément ; `u` : direction normalisée.
inline std::optional<float> verdict(Kind kind, const Query& r, Vec2<float> e, Vec2<float> u,
                                    float element_radius) {
  const float d = core::norm(e);
  switch (kind) {
    case Kind::Disk:
      return d <= r.radius ? std::optional<float>{d} : std::nullopt;
    case Kind::KNearest:
      return d;
    case Kind::Cone: {
      const bool within_angle =
          r.half_angle >= pi || core::dot(e, u) >= std::cos(r.half_angle) * d;
      return d <= r.range && within_angle ? std::optional<float>{d} : std::nullopt;
    }
    case Kind::FirstHit: {
      const float b = core::dot(e, u);
      const float h = core::cross(u, e);
      if (!(d > element_radius) || !(b > 0.0F) || !(std::abs(h) <= element_radius)) {
        return std::nullopt;
      }
      const float t = std::max(0.0F, b - std::sqrt(element_radius * element_radius - h * h));
      return t <= r.range ? std::optional<float>{t} : std::nullopt;
    }
  }
  return std::nullopt;
}

/// Réponse attendue : examine tous les éléments un par un, puis trie par distance, identifiant,
/// indice.
inline std::vector<Result> exhaustive(Kind kind, const World& world, const Query& r) {
  const Vec2<float> from = wrap_formula(r.from, world.sides, world.shape);
  const Vec2<float> u = core::normalized(r.direction);
  std::vector<Result> found_count;
  std::uint32_t index = 0;
  for (const Element& element : world.elements) {
    if ((element.categories & r.filter.categories) != 0U && element.id != r.filter.excluded) {
      const Vec2<float> e = displacement_formula(from, element.position, world.sides, world.shape);
      if (const auto distance = verdict(kind, r, e, u, element.radius)) {
        found_count.push_back({element.id, *distance, index});
      }
    }
    ++index;
  }
  std::sort(found_count.begin(), found_count.end(), [](const Result& a, const Result& b) {
    return std::tie(a.distance, a.id, a.index) < std::tie(b.distance, b.id, b.index);
  });
  const std::size_t kept = kind == Kind::FirstHit  ? 1
                             : kind == Kind::KNearest ? r.k
                                                            : found_count.size();
  if (found_count.size() > kept) {
    found_count.resize(kept);
  }
  return found_count;
}

// --- Tirages ------------------------------------------------------------------------------------

/// Suite de nombres d'un monde, tirée d'un flux de core.
class Dice {
 public:
  explicit Dice(core::RandomStream stream) : stream_{std::move(stream)} {}

  /// Vrai une fois sur n.
  bool one_in(std::uint32_t n) { return stream_.uniform_int(n) == 0U; }

  /// Entier de 0 à n - 1.
  std::uint32_t uniform_int(std::uint32_t n) { return stream_.uniform_int(n); }

  /// Nombre de [bas, haut], chaque borne une fois sur seize.
  float between(float low, float high) {
    const std::uint32_t choice = stream_.uniform_int(16);
    const float u = stream_.uniformf();
    if (choice < 2U) {
      return choice == 0U ? low : high;
    }
    return low + (high - low) * u;
  }

 private:
  core::RandomStream stream_;
};

/// Dés d'un monde pour le tirage de ce rang : un rang par élément, par requête, etc.
inline Dice make_dice(std::uint64_t seed, std::uint64_t family, std::uint64_t index) {
  return Dice{core::Random{seed}.stream(EntityId{family + 1U}, core::Usage::Test,
                                          core::StepNumber{index})};
}

inline constexpr std::uint64_t world_family = 0;
inline constexpr std::uint64_t element_family = 1;
inline constexpr std::uint64_t query_family = 2;
inline constexpr std::uint64_t test_family = 3;

/// Grille des mondes « sur grille » : elle crée des distances égales et des contacts exacts.
inline constexpr float grid_spacing = 0.25F;
inline float snap_to_grid(float x) {
  return std::floor(x / grid_spacing) * grid_spacing;
}

struct DrawnWorld {
  World world{};
  bool on_grid{};
};

/// Position d'un point du monde, bords compris avec des murs.
inline Vec2<float> draw_position(Dice& dice, const DrawnWorld& m) {
  const auto coordinate = [&](float side) {
    const float x = m.on_grid ? snap_to_grid(dice.between(0.0F, side)) : dice.between(0.0F, side);
    return m.world.shape == Topology::Torus && x >= side ? 0.0F : x;
  };
  const float x = coordinate(m.world.sides.x);
  const float y = coordinate(m.world.sides.y);
  return {x, y};
}

inline Element draw_element(std::uint64_t seed, std::uint32_t index, const DrawnWorld& m) {
  Dice dice = make_dice(seed, element_family, index);
  Element element;
  element.id = EntityId{std::uint64_t{dice.uniform_int(index + 1U)} + 1U};
  element.position = draw_position(dice, m);
  const float max_radius = m.world.settings.max_radius;
  const float radius = dice.one_in(2) ? max_radius : dice.between(0.0F, max_radius);
  element.radius = m.on_grid ? snap_to_grid(radius) : radius;
  element.categories = dice.one_in(16) ? 0U : 1U << dice.uniform_int(4);
  if (dice.one_in(4)) {
    element.categories |= 1U << dice.uniform_int(4);
  }
  return element;
}

/// Monde du domaine de la fiche : côtés de 4 à 260 m, tore ou murs, un tiers des mondes sur la
/// grille ; identifiants avec répétitions.
inline DrawnWorld draw_world(std::uint64_t seed, std::uint32_t count) {
  Dice dice = make_dice(seed, world_family, 0);
  DrawnWorld m;
  m.on_grid = dice.one_in(3);
  const float max_side = dice.one_in(2) ? 16.0F : 260.0F;
  const float cx = dice.between(4.0F, max_side);
  const float cy = dice.one_in(2) ? cx : dice.between(4.0F, max_side);
  m.world.sides = m.on_grid ? Vec2<float>{snap_to_grid(cx), snap_to_grid(cy)} : Vec2<float>{cx, cy};
  m.world.shape = dice.one_in(2) ? Topology::Torus : Topology::Walls;
  const float smaller = std::min(m.world.sides.x, m.world.sides.y);
  SpatialIndexSettings& settings = m.world.settings;
  settings.max_radius = dice.between(0.0F, smaller / 5.0F);
  if (m.on_grid) {
    settings.max_radius = snap_to_grid(settings.max_radius);
  }
  // Limite d'ADR-0046 en tore ; aucune avec des murs.
  const float limit =
      m.world.shape == Topology::Torus ? smaller / 2.0F - settings.max_radius : 1.5F * smaller;
  settings.max_range = limit * dice.between(0.0F, 0.9999F);
  settings.cell_size = dice.between(smaller / 40.0F, 2.0F * smaller);
  m.world.elements.reserve(count);
  for (std::uint32_t index = 0; index < count; ++index) {
    m.world.elements.push_back(draw_element(seed, index, m));
  }
  return m;
}

/// Requête du domaine de la fiche. Un quart des départs sur un élément ; un huitième hors du monde.
/// Une fois sur quatre, la limite de distance est exactement la distance d'un élément : c'est là
/// qu'un voisin peut se perdre.
inline Query draw_query(std::uint64_t seed, std::uint64_t index, const DrawnWorld& m) {
  Dice dice = make_dice(seed, query_family, index);
  const World& world = m.world;
  const auto count = static_cast<std::uint32_t>(world.elements.size());
  const auto pick_element = [&]() -> const Element& { return world.elements[dice.uniform_int(count)]; };
  const float smaller = std::min(world.sides.x, world.sides.y);
  const auto round_to_grid = [&](float x) { return m.on_grid ? snap_to_grid(x) : x; };

  Query r;
  r.from = draw_position(dice, m);
  if (count > 0U && dice.one_in(4)) {
    r.from = pick_element().position;
  } else if (dice.one_in(6)) {
    r.from = r.from + world.sides * static_cast<float>(dice.uniform_int(4)) - world.sides;
  }

  Vec2<float> aim{};
  if (count > 0U) {
    aim = displacement_formula(wrap_formula(r.from, world.sides, world.shape), pick_element().position,
                         world.sides, world.shape);
  }
  const bool at_limit = count > 0U && dice.one_in(4);
  r.radius = at_limit ? core::norm(aim) : round_to_grid(dice.between(0.0F, 1.5F * smaller));
  r.range = at_limit ? std::min(core::norm(aim), world.settings.max_range)
                         : round_to_grid(dice.between(0.0F, world.settings.max_range));
  r.k = dice.one_in(2) ? dice.uniform_int(4) : dice.uniform_int(count + 3U);

  constexpr Vec2<float> axes[] = {{1.0F, 0.0F}, {-1.0F, 0.0F}, {0.0F, 1.0F}, {0.0F, -1.0F}};
  const std::uint32_t choice = dice.uniform_int(4);
  const float length = 0.01F + dice.between(0.0F, 10.0F);
  r.direction = {dice.between(-1.0F, 1.0F) * length, dice.between(-1.0F, 1.0F) * length};
  if (choice == 0U && core::norm(aim) > 0.001F) {
    r.direction = aim;
  } else if (choice == 1U || core::norm(r.direction) < 0.001F) {
    r.direction = axes[dice.uniform_int(4)] * length;
  }

  constexpr float angles[] = {0.0F, pi / 2.0F, pi};
  r.half_angle =
      dice.one_in(3) ? angles[dice.uniform_int(3)] : std::min(pi, dice.between(0.0F, pi));

  if (dice.one_in(2)) {
    r.filter.categories = 1U + dice.uniform_int(15);
  }
  if (count > 0U && dice.one_in(4)) {
    r.filter.excluded = pick_element().id;
  }
  return r;
}

/// Graine d'un monde : jamais réduite par RapidCheck (une autre graine est un autre monde).
inline std::uint64_t draw_seed() {
  return *rc::gen::noShrink(rc::gen::resize(100, rc::gen::arbitrary<std::uint64_t>()))
              .as("graine du monde");
}

/// Nombre d'éléments, de 0 à `maximum` ; de 0 à 5 une fois sur trois.
inline std::uint32_t draw_count(std::uint32_t maximum) {
  return *rc::gen::resize(100, rc::gen::weightedOneOf<std::uint32_t>(
                                   {{1, rc::gen::inRange<std::uint32_t>(0, 6)},
                                    {2, rc::gen::inRange<std::uint32_t>(0, maximum + 1U)}}))
              .as("nombre d'elements");
}

// --- Journal d'un échec -------------------------------------------------------------------------

inline std::string to_text(const World& world) {
  std::string t = (world.shape == Topology::Torus ? "tore " : "murs ") + to_text(world.sides) +
                  ", portee_max " + to_text(world.settings.max_range) + ", rayon_max " +
                  to_text(world.settings.max_radius) + ", taille_cellule " +
                  to_text(world.settings.cell_size) + "\n";
  for (std::size_t i = 0; i < world.elements.size() && i < 12; ++i) {
    const Element& e = world.elements[i];
    t += "  element " + std::to_string(i) + " : id " + std::to_string(e.id.value) + " en " +
         to_text(e.position) + ", rayon " + to_text(e.radius) + ", categories " +
         std::to_string(e.categories) + "\n";
  }
  return t;
}

inline std::string to_text(const Query& r) {
  return "depart " + to_text(r.from) + ", rayon " + to_text(r.radius) + ", k " + std::to_string(r.k) +
         ", direction " + to_text(r.direction) + ", demi_angle " + to_text(r.half_angle) + ", portee " +
         to_text(r.range) + ", categories " + std::to_string(r.filter.categories) + ", sauf " +
         std::to_string(r.filter.excluded.value);
}

/// Échec de la propriété, avec tout ce qu'il faut pour refaire le cas, si les listes diffèrent.
inline void require_equal(const std::vector<Result>& actual, const std::vector<Result>& expected,
                        const World& world, const Query& query) {
  if (actual != expected) {
    RC_LOG() << to_text(world) << to_text(query) << "\nobtenu " << to_text(actual) << "\nattendu "
             << to_text(expected) << '\n';
    RC_FAIL("resultat different de la recherche exhaustive");
  }
}

}  // namespace alife::spatial::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::spatial::Result> {
  static std::string convert(const alife::spatial::Result& r) {
    return alife::spatial::tests::to_text(r);
  }
};

template <>
struct StringMaker<alife::core::Vec2<float>> {
  static std::string convert(const alife::core::Vec2<float>& v) {
    return alife::spatial::tests::to_text(v);
  }
};

}  // namespace Catch
