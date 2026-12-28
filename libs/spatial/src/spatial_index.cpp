// SPDX-License-Identifier: MIT
#include "alife/spatial/spatial_index.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include "alife/core/vector.hpp"

// Contrat : alife/spatial/spatial_index.hpp, et fiche T0.8, section 1. « Fiche V » : fiche de
// référence « Recherche de voisins dans le plan et tore ».
//
// Deux sortes de calculs, à ne pas mélanger :
//   - le verdict sur un élément, en float, d'après les formules des contrats, au bit près ;
//   - le choix des cellules à visiter, en double, toujours élargi d'une marge : il peut faire
//     examiner un élément de trop, jamais en oublier un.

namespace alife::spatial {

namespace {

using core::Vec2;

/// Nombre maximal de cellules par axe.
constexpr double max_cells_per_axis = 4096.0;

/// Nombre maximal de cellules par élément : au-delà, parcourir des cellules vides coûte plus que
/// d'examiner quelques éléments de trop (mesures : fiche T0.8, section 3).
constexpr double max_cells_per_element = 4.0;

/// Ordre des résultats : distance, identifiant, indice.
bool before(const Result& a, const Result& b) {
  return std::tie(a.distance, a.id, a.index) < std::tie(b.distance, b.id, b.index);
}

[[noreturn]] void reject(const std::string& reason) {
  throw std::invalid_argument("alife::spatial, index : " + reason);
}

bool is_finite_and_nonnegative(float x) {
  return std::isfinite(x) && x >= 0.0F;
}

/// Ce qui interdit d'indexer cet élément ; nullptr s'il est valable.
const char* defect(const Element& element, const Space& world, float max_radius) {
  if (element.id == core::EntityId{}) {
    return "identifiant 0, réservé à « aucune entité »";
  }
  if (!world.contains(element.position)) {
    return "position hors du monde ou non finie";
  }
  if (!(element.radius >= 0.0F && element.radius <= max_radius)) {
    return "rayon indéfini, négatif ou supérieur à rayon_max";
  }
  return nullptr;
}

/// core::normalized, avec les refus du contrat.
Vec2<float> normalize_direction(Vec2<float> direction) {
  if (!std::isfinite(direction.x) || !std::isfinite(direction.y)) {
    reject("direction infinie ou indéfinie");
  }
  const Vec2<float> u = core::normalized(direction);
  if (u == Vec2<float>{}) {
    reject("direction nulle, trop courte ou trop longue pour être normalisée");
  }
  return u;
}

}  // namespace

// --- Grille -------------------------------------------------------------------------------------

/// Cellule qui contient l'abscisse x : même calcul, croissant, pour les éléments et pour les bornes
/// des recherches. En tore, les numéros continuent hors du monde : -1 désigne la dernière cellule,
/// `count` la première. Bornés avant la conversion : hors de la plage d'un int, elle serait
/// indéfinie. Un tour de plus de chaque côté suffit, car displacement ne dépasse jamais un
/// demi-tour.
int SpatialIndex::Axis::cell(double x) const {
  const double low = torus ? -count : 0;
  const double high = torus ? 2 * count : count - 1;
  return static_cast<int>(std::floor(std::clamp(x * cells_per_meter, low, high)));
}

/// Cellules de numéros `start` à `end`, ramenées dans le monde, chacune une seule fois.
SpatialIndex::CellSpan SpatialIndex::Axis::cell_span(int start, int end) const {
  return {(start + count) % count, std::min(end - start + 1, count)};
}

SpatialIndex::Axis SpatialIndex::split(float side, double min_cell) const {
  const auto meters = static_cast<double>(side);
  const double count = std::clamp(std::floor(meters / min_cell), 1.0, max_cells_per_axis);
  return {meters / count, count / meters, static_cast<int>(count),
          space_.topology() == Topology::Torus};
}

/// Marge d'arrondi d'une recherche qui porte à `length` : 0,5 mm pour 250 m, bien moins qu'une
/// cellule. Elle couvre largement l'erreur sur la distance d'un centre et, pour un regard, sur b et
/// h : quelques 2^-24 fois la longueur ou le côté du monde (fiche V, section 3).
///
/// Elle ne couvre pas l'erreur sur la distance d'impact t : pour un regard rasant, la racine
/// amplifie celle de h, et t peut être faux de plusieurs millimètres. C'est sans danger, car
/// h * h + racine * racine vaut toujours R * R, à l'arrondi près : l'impact calculé glisse le long
/// du bord du disque, sans jamais s'éloigner du centre de plus de R. Les bornes et l'arrêt de
/// visit_path ne supposent rien d'autre de t ; ils ne doivent pas compter sur sa précision.
double SpatialIndex::margin(double length) const {
  const auto side = static_cast<double>(std::max(space_.size().x, space_.size().y));
  return 0x1p-19 * (length + side);
}

/// Appelle action(élément, indice) pour chaque élément de ces cellules que le filtre retient.
template <class Action>
void SpatialIndex::visit(CellSpan x_span, CellSpan y_span, Filter filter,
                         const Action& action) const {
  // Cellules de `start` à `end` exclue de la même ligne : leurs éléments se suivent en mémoire.
  const auto scan = [&](int row, int start, int end) {
    const std::size_t first =
        static_cast<std::size_t>(row) * static_cast<std::size_t>(columns_.count);
    const std::size_t stop = starts_[first + static_cast<std::size_t>(end)];
    for (std::size_t index = starts_[first + static_cast<std::size_t>(start)]; index < stop;
         ++index) {
      const Element& element = elements_[index];
      if ((element.categories & filter.categories) != 0U && element.id != filter.excluded) {
        action(element, indices_[index]);
      }
    }
  };
  const int next = x_span.first + x_span.count;
  for (int i = 0; i < y_span.count; ++i) {
    const int row = (y_span.first + i) % rows_.count;
    scan(row, x_span.first, std::min(next, columns_.count));
    if (next > columns_.count) {  // raccord du tore
      scan(row, 0, next - columns_.count);
    }
  }
}

/// Visite toutes les cellules où un élément peut être à `radius` ou moins du départ.
template <class Action>
void SpatialIndex::visit_around(Vec2<float> from, float radius, Filter filter,
                                const Action& action) const {
  const auto x = static_cast<double>(from.x);
  const auto y = static_cast<double>(from.y);
  const auto r = static_cast<double>(radius);
  const double widened = r + margin(r);
  visit(columns_.cell_span(columns_.cell(x - widened), columns_.cell(x + widened)),
        rows_.cell_span(rows_.cell(y - widened), rows_.cell(y + widened)), filter, action);
}

/// Visite tout le monde, chaque cellule une fois, par anneaux de plus en plus larges autour de
/// celle du départ (fiche V, section 6). Après chaque anneau, finished(d) dit s'il faut s'arrêter :
/// aucun centre à venir n'est à une distance inférieure à d.
template <class Action, class Finished>
void SpatialIndex::visit_rings(Vec2<float> from, Filter filter, const Action& action,
                               const Finished& finished) const {
  // Sur un axe : cellule du départ, décalages qui donnent chaque cellule du monde une fois (en
  // tore, un demi-tour de chaque côté), et distance du départ au bord de sa cellule. Un départ hors
  // des murs est ramené au mur : tout élément en est plus loin encore.
  struct View {
    int cell;
    int first;
    int last;
    double edge;
  };
  const auto view_from = [](const Axis& axis, float x) {
    const int cell = axis.cell(static_cast<double>(x));
    const int first = axis.torus ? -(axis.count - 1) / 2 : -cell;
    const double position = std::clamp(static_cast<double>(x) * axis.cells_per_meter, 0.0,
                                       static_cast<double>(axis.count));
    const double edge = std::min(position - cell, cell + 1 - position);
    return View{cell, first, first + axis.count - 1, edge * axis.meters_per_cell};
  };
  const View x = view_from(columns_, from.x);
  const View y = view_from(rows_, from.y);
  const auto visit_row = [&](int row, int start, int end) {
    visit(columns_.cell_span(x.cell + start, x.cell + end),
          rows_.cell_span(y.cell + row, y.cell + row), filter, action);
  };

  const int last_ring = std::max({-x.first, x.last, -y.first, y.last});
  for (int ring = 0; ring <= last_ring; ++ring) {
    for (int row = std::max(-ring, y.first); row <= std::min(ring, y.last); ++row) {
      if (std::abs(row) == ring) {  // haut ou bas de l'anneau
        visit_row(row, std::max(-ring, x.first), std::min(ring, x.last));
        continue;
      }
      if (-ring >= x.first) {
        visit_row(row, -ring, -ring);
      }
      if (ring <= x.last) {
        visit_row(row, ring, ring);
      }
    }
    const double beyond =
        std::min(ring * columns_.meters_per_cell + x.edge, ring * rows_.meters_per_cell + y.edge);
    if (finished(beyond - margin(beyond))) {
      return;
    }
  }
}

/// Visite, dans l'ordre du trajet, les cellules où peut être le centre d'un disque touché par un
/// regard de direction u. Le monde est coupé en tranches d'une cellule, perpendiculaires à l'axe
/// dominant du regard ; dans chacune, seules comptent les cellules à moins du plus grand rayon
/// présent de la droite. Après chaque tranche, finished(d) dit s'il faut s'arrêter : aucun impact à
/// venir n'est à une distance inférieure à d.
template <class Action, class Finished>
void SpatialIndex::visit_path(Vec2<float> from, Vec2<float> u, float range, Filter filter,
                              const Action& action, const Finished& finished) const {
  const bool along_x = std::abs(u.x) >= std::abs(u.y);
  const Axis& long_axis = along_x ? columns_ : rows_;
  const Axis& cross_axis = along_x ? rows_ : columns_;
  const auto from_long = static_cast<double>(along_x ? from.x : from.y);
  const auto from_cross = static_cast<double>(along_x ? from.y : from.x);
  const auto u_along = static_cast<double>(along_x ? u.x : u.y);
  const auto u_cross = static_cast<double>(along_x ? u.y : u.x);

  // u n'est unitaire qu'à l'arrondi près, et s'en écarte même beaucoup pour une direction
  // minuscule : les distances du contrat, divisées par `u_norm`, sont en mètres.
  const double u_norm = core::norm(Vec2<double>{u_along, u_cross});
  const double progress = std::abs(u_along) / u_norm;  // sur l'axe dominant, par mètre de trajet
  const double slope = u_cross / u_along;
  const int sign = u_along > 0.0 ? 1 : -1;
  const double path_length = static_cast<double>(range) / u_norm;
  const double radius = static_cast<double>(present_radius_) / u_norm;
  const double rounding_margin = margin(path_length + radius);

  const auto visit_slices = [&](int low, int high) {
    const double a = from_cross + (low * long_axis.meters_per_cell - from_long) * slope;
    const double b = from_cross + ((high + 1) * long_axis.meters_per_cell - from_long) * slope;
    const double widened = radius / progress + rounding_margin;
    const CellSpan slices = long_axis.cell_span(low, high);
    const CellSpan band = cross_axis.cell_span(cross_axis.cell(std::min(a, b) - widened),
                                               cross_axis.cell(std::max(a, b) + widened));
    visit(along_x ? slices : band, along_x ? band : slices, filter, action);
  };

  // Centres possibles : de `radius` en arrière du départ à `radius` au-delà du bout du trajet.
  const int start = long_axis.cell(from_long - sign * (radius + rounding_margin));
  const int end =
      long_axis.cell(from_long + sign * (path_length * progress + radius + rounding_margin));
  if (std::abs(end - start) >= long_axis.count) {
    // Petit tore dont on ferait le tour : tout à la fois, pour ne visiter aucune cellule deux fois.
    visit_slices(std::min(start, end), std::max(start, end));
    return;
  }
  for (int slice = start;; slice += sign) {
    visit_slices(slice, slice);
    // Les centres à venir sont au-delà du bord de sortie de cette tranche, et tout impact est à
    // `radius` au plus de son centre (voir margin).
    const double edge = (sign > 0 ? slice + 1 : slice) * long_axis.meters_per_cell;
    const double remaining = (edge - from_long) * sign - radius;
    if (slice == end || finished((remaining / progress - rounding_margin) * u_norm)) {
      return;
    }
  }
}

// --- Construction -------------------------------------------------------------------------------

SpatialIndex::SpatialIndex(Space world, SpatialIndexSettings settings)
    : space_{world}, settings_{settings} {
  if (!is_finite_and_nonnegative(settings.max_range) ||
      !is_finite_and_nonnegative(settings.max_radius)) {
    reject("portee_max et rayon_max doivent être finis, positifs ou nuls");
  }
  if (!std::isfinite(settings.cell_size) || settings.cell_size <= 0.0F) {
    reject("taille_cellule doit être finie et strictement positive");
  }
  // ADR-0046. En double : la somme en float pourrait s'arrondir sous la limite.
  const float side = std::min(world.size().x, world.size().y);
  const double minimum =
      2.0 * (static_cast<double>(settings.max_range) + static_cast<double>(settings.max_radius));
  if (world.topology() == Topology::Torus && static_cast<double>(side) <= minimum) {
    std::ostringstream reason;
    reason << "monde trop petit pour un tore : son plus petit côté est de " << side
           << " m et doit dépasser " << minimum
           << " m, deux fois la somme de la plus grande portée (" << settings.max_range
           << " m) et du plus grand rayon (" << settings.max_radius << " m)";
    reject(reason.str());
  }
  rebuild({});
}

const Space& SpatialIndex::space() const noexcept {
  return space_;
}

void SpatialIndex::rebuild(std::span<const Element> elements) {
  if (elements.size() > std::numeric_limits<std::uint32_t>::max()) {
    throw std::length_error("alife::spatial, index : plus de 2^32 - 1 éléments");
  }
  for (std::size_t i = 0; i < elements.size(); ++i) {
    if (const char* reason = defect(elements[i], space_, settings_.max_radius)) {
      reject("élément " + std::to_string(i) + " : " + reason);
    }
  }

  // Cellules : pas plus petites que demandé, ni trop nombreuses pour ce nombre d'éléments.
  const double area = static_cast<double>(space_.size().x) * static_cast<double>(space_.size().y);
  const double max_cells =
      max_cells_per_element * static_cast<double>(std::max<std::size_t>(elements.size(), 1));
  const double min_cell =
      std::max(static_cast<double>(settings_.cell_size), std::sqrt(area / max_cells));
  const Axis columns = split(space_.size().x, min_cell);
  const Axis rows = split(space_.size().y, min_cell);

  // Toute la mémoire d'abord : si elle manque, la grille précédente reste cohérente.
  elements_.resize(elements.size());
  indices_.resize(elements.size());
  starts_.assign(static_cast<std::size_t>(columns.count) * static_cast<std::size_t>(rows.count) + 1,
                 0);
  columns_ = columns;
  rows_ = rows;

  // Tri par comptage (fiche V, section 3) : starts_[c] vaut d'abord le nombre d'éléments de la
  // cellule c, puis la fin de sa place, enfin son début, une fois tous ses éléments rangés.
  const auto cell = [this](const Element& element) {
    return static_cast<std::size_t>(rows_.cell(static_cast<double>(element.position.y))) *
               static_cast<std::size_t>(columns_.count) +
           static_cast<std::size_t>(columns_.cell(static_cast<double>(element.position.x)));
  };
  present_radius_ = 0.0F;
  for (const Element& element : elements) {
    ++starts_[cell(element)];
    present_radius_ = std::max(present_radius_, element.radius);
  }
  std::partial_sum(starts_.begin(), starts_.end(), starts_.begin());
  for (std::size_t i = elements.size(); i > 0; --i) {
    const Element& element = elements[i - 1];
    const std::size_t index = --starts_[cell(element)];
    elements_[index] = element;
    indices_[index] = static_cast<std::uint32_t>(i - 1);
  }
}

// --- Requêtes -----------------------------------------------------------------------------------

void SpatialIndex::check_range(float range) const {
  if (!is_finite_and_nonnegative(range) || range > settings_.max_range) {
    reject("portée indéfinie, négative ou supérieure à portee_max");
  }
}

void SpatialIndex::disk(Vec2<float> center, float radius, Filter filter,
                        std::vector<Result>& output) const {
  if (!is_finite_and_nonnegative(radius)) {
    reject("rayon de recherche infini, indéfini ou négatif");
  }
  const Vec2<float> from = space_.wrap(center);
  output.clear();
  visit_around(from, radius, filter, [&](const Element& element, std::uint32_t index) {
    const float distance = core::norm(space_.displacement(from, element.position));
    if (distance <= radius) {
      output.push_back({element.id, distance, index});
    }
  });
  std::sort(output.begin(), output.end(), before);
}

void SpatialIndex::k_nearest(Vec2<float> center, std::size_t k, Filter filter,
                             std::vector<Result>& output) const {
  const Vec2<float> from = space_.wrap(center);
  output.clear();
  if (k == 0) {
    return;
  }
  // `output` est un tas des k meilleurs candidats, le dernier dans l'ordre des résultats en tête.
  const auto examine = [&](const Element& element, std::uint32_t index) {
    const float distance = core::norm(space_.displacement(from, element.position));
    const Result candidate{element.id, distance, index};
    if (output.size() == k) {
      if (!before(candidate, output.front())) {
        return;
      }
      std::pop_heap(output.begin(), output.end(), before);
      output.pop_back();
    }
    output.push_back(candidate);
    std::push_heap(output.begin(), output.end(), before);
  };
  // Inégalité stricte : à distance égale, un identifiant plus petit passerait devant.
  visit_rings(from, filter, examine, [&](double upcoming_distance) {
    return output.size() == k && static_cast<double>(output.front().distance) < upcoming_distance;
  });
  std::sort_heap(output.begin(), output.end(), before);
}

// Verdict : fiche V, section 7.
void SpatialIndex::cone(Vec2<float> origin, Vec2<float> direction, float half_angle, float range,
                        Filter filter, std::vector<Result>& output) const {
  check_range(range);
  if (!(half_angle >= 0.0F && half_angle <= std::numbers::pi_v<float>)) {
    reject("demi-angle indéfini, négatif ou supérieur à pi");
  }
  const Vec2<float> u = normalize_direction(direction);
  const Vec2<float> from = space_.wrap(origin);
  const bool all_around = half_angle >= std::numbers::pi_v<float>;
  const float cosine = std::cos(half_angle);
  output.clear();
  visit_around(from, range, filter, [&](const Element& element, std::uint32_t index) {
    const Vec2<float> e = space_.displacement(from, element.position);
    const float distance = core::norm(e);
    if (distance <= range && (all_around || core::dot(e, u) >= cosine * distance)) {
      output.push_back({element.id, distance, index});
    }
  });
  std::sort(output.begin(), output.end(), before);
}

// Verdict : distance du centre à la droite, comme la forme stable de la fiche V, section 5 (Haines,
// Günther et Akenine-Möller 2019).
std::optional<Result> SpatialIndex::first_hit(Vec2<float> origin, Vec2<float> direction,
                                              float range, Filter filter) const {
  check_range(range);
  const Vec2<float> u = normalize_direction(direction);
  const Vec2<float> from = space_.wrap(origin);
  std::optional<Result> first;
  const auto examine = [&](const Element& element, std::uint32_t index) {
    const Vec2<float> e = space_.displacement(from, element.position);
    const float r = element.radius;
    const float b = core::dot(e, u);
    const float h = core::cross(u, e);
    if (!(b > 0.0F && std::abs(h) <= r && core::norm(e) > r)) {
      return;
    }
    const float t = std::max(0.0F, b - std::sqrt(r * r - h * h));
    const Result candidate{element.id, t, index};
    if (t <= range && (!first || before(candidate, *first))) {
      first = candidate;
    }
  };
  // Inégalité stricte : à distance égale, un identifiant plus petit passerait devant.
  visit_path(from, u, range, filter, examine, [&](double upcoming_distance) {
    return first && static_cast<double>(first->distance) < upcoming_distance;
  });
  return first;
}

}  // namespace alife::spatial
