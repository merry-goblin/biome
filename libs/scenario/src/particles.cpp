// SPDX-License-Identifier: MIT
#include "particles.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "alife/command/commands.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/quantity.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "section.hpp"

// Bornes : « scenarios/README.md ». Celles des quatre réglages sont aussi dans world (Parameters),
// qui les fait respecter ; les tests C4 vérifient que ce sont les mêmes.

namespace alife::scenario {

namespace {

constexpr Domain zero_to_one_million{0.0, 1e6, "doit aller de 0 à 1 000 000"};
constexpr Domain allowed_side{1e-3, 1e6, "chaque côté doit aller de 0,001 à 1 000 000 m"};
constexpr Domain allowed_velocity{-1e6, 1e6,
                                  "chaque vitesse doit aller de -1 000 000 à 1 000 000 m/s"};
constexpr Domain allowed_energy{0.0, 1e100, "doit aller de 0 à 1e100"};
constexpr IntegerDomain allowed_count{0, 1'000'000, "doit aller de 0 à 1 000 000"};
constexpr IntegerDomain allowed_number{1, (std::numeric_limits<std::int64_t>::max)(),
                                       "doit être au moins 1 : les particules sont numérotées à "
                                       "partir de 1"};

/// Un réglage du monde : une clé de `monde`, et une valeur de `evenements.parametre`.
struct ParameterSpec {
  std::string_view key{};
  world::Parameter parameter{};
  double world::Parameters::*field{};
  Domain domain{};
};

constexpr std::array<ParameterSpec, 4> parameter_specs{{
    {"vitesse_max_m_s", world::Parameter::MaxSpeed, &world::Parameters::max_speed,
     zero_to_one_million},
    {"agitation", world::Parameter::Agitation, &world::Parameters::agitation, zero_to_one},
    {"portee_echange_m", world::Parameter::ExchangeRange, &world::Parameters::exchange_range,
     zero_to_one_million},
    {"part_echangee", world::Parameter::ExchangeFraction, &world::Parameters::exchange_fraction,
     zero_to_one},
}};

std::optional<spatial::Space> read_space(Section& world) {
  constexpr std::array<std::string_view, 2> topologies{"tore", "murs"};
  const auto size = world.pair("taille_m", allowed_side, "[largeur, hauteur]");
  const auto topology = world.choice("topologie", topologies, 0);
  if (!size || !topology) {
    return std::nullopt;
  }
  return spatial::Space{{static_cast<float>((*size)[0]), static_cast<float>((*size)[1])},
                        *topology == 0 ? spatial::Topology::Torus : spatial::Topology::Walls};
}

/// La période, ou rien si elle est refusée ; `default_value` si elle n'est pas écrite.
std::optional<core::Step> read_period(Section& world, std::string_view key,
                                      core::Step default_value) {
  const std::optional<std::int64_t> duration =
      world.microseconds(key, allowed_duration, default_value.microseconds());
  return duration ? std::optional{core::Step{*duration}} : std::nullopt;
}

/// Lit la section, si elle est écrite, dans `setup`. `total_energy` est vide si elle est
/// refusée.
void read_population(Section& root, std::optional<double> total_energy, world::Setup& setup) {
  std::optional<Section> population = root.section("population_initiale", false);
  if (!population) {
    return;
  }
  const std::optional<std::int64_t> count = population->integer("nombre", allowed_count);
  const std::optional<double> max_each = population->real("energie_max_j", allowed_energy);
  population->reject_unknown_keys();
  if (!count || !max_each) {
    return;
  }
  // Le même calcul que world, arrondi compris : 3 particules de 0,1 J dépassent 0,3 J.
  if (total_energy && static_cast<double>(*count) * *max_each > *total_energy) {
    population->reject("energie_max_j",
                       "nombre × energie_max_j ne doit pas dépasser monde.energie_totale_j, soit " +
                           std::to_string(*count) + " × " + format_real(*max_each) + " pour " +
                           format_real(*total_energy) + " J");
    return;
  }
  setup.particle_count = static_cast<std::size_t>(*count);
  setup.max_initial_energy = core::Energy{*max_each};
}

// --- Commandes ----------------------------------------------------------------------------------

/// La coordonnée telle que la gardera le monde. Avant de l'arrondir en float, écarter ce qui est
/// très loin de tout monde permis : hors du domaine d'un float, la conversion est indéfinie en C++.
std::optional<float> coordinate(double meters) {
  constexpr double very_far = 1e9;
  return std::abs(meters) < very_far ? std::optional{static_cast<float>(meters)} : std::nullopt;
}

/// Vide si la position est refusée. Sans espace connu, tout nombre fini convient.
std::optional<core::Vec2<float>> read_position(Section& event,
                                               const std::optional<spatial::Space>& space) {
  const auto parsed = event.pair("position_m", finite_number, "[x, y]");
  if (!parsed || !space) {
    return std::nullopt;
  }
  const std::optional<float> x = coordinate((*parsed)[0]);
  const std::optional<float> y = coordinate((*parsed)[1]);
  // Un axe à la fois, l'autre à 0, toujours permis : la faute cite la coordonnée en cause.
  const bool x_inside = x && space->contains({*x, 0.0F});
  const bool y_inside = y && space->contains({0.0F, *y});
  if (x_inside && y_inside) {
    return core::Vec2<float>{*x, *y};
  }
  const core::Vec2<float> size = space->size();
  const bool torus = space->topology() == spatial::Topology::Torus;
  event.reject_element("position_m", x_inside ? 1 : 0,
                       std::string{x_inside ? "y" : "x"} + " est hors du monde, qui va de 0 à " +
                           format_real(x_inside ? size.y : size.x) + " m" +
                           (torus ? ", ce côté non compris (tore)" : ", côtés compris (murs)"));
  return std::nullopt;
}

std::optional<command::Command> read_addition(Section& event,
                                              const std::optional<spatial::Space>& space) {
  const auto position = read_position(event, space);
  const auto velocity = event.pair("vitesse_m_s", allowed_velocity, "[x, y]", std::array{0.0, 0.0});
  const std::optional<double> energy = event.real("energie_j", allowed_energy);
  if (!position || !velocity || !energy) {
    return std::nullopt;
  }
  return command::AddParticle{
      *position,
      {static_cast<float>((*velocity)[0]), static_cast<float>((*velocity)[1])},
      core::Energy{*energy}};
}

std::optional<command::Command> read_removal(Section& event) {
  const std::optional<std::int64_t> number = event.integer("particule", allowed_number);
  if (!number) {
    return std::nullopt;
  }
  return command::RemoveParticle{core::EntityId{static_cast<std::uint64_t>(*number)}};
}

std::optional<command::Command> read_parameter_change(Section& event) {
  std::vector<std::string_view> keys;
  keys.reserve(parameter_specs.size());
  for (const ParameterSpec& spec : parameter_specs) {
    keys.push_back(spec.key);
  }
  const std::optional<std::size_t> index = event.choice("parametre", keys);
  // Les bornes de la valeur dépendent du paramètre : s'il est refusé, il reste qu'elle est finie.
  const std::optional<double> value =
      event.real("valeur", index ? parameter_specs.at(*index).domain : finite_number);
  if (!index || !value) {
    return std::nullopt;
  }
  return command::SetParameter{parameter_specs.at(*index).parameter, *value};
}

}  // namespace

ParsedSetup read_setup(Section& world, Section& root) {
  const std::optional<spatial::Space> space = read_space(world);
  const spatial::Space fallback{{1.0F, 1.0F}, spatial::Topology::Torus};
  ParsedSetup parsed{.setup = {.space = space.value_or(fallback)}, .space = space};

  const std::optional<double> total_energy = world.real("energie_totale_j", allowed_energy);
  parsed.setup.total_energy = core::Energy{total_energy.value_or(0.0)};
  for (const ParameterSpec& spec : parameter_specs) {
    double& value = parsed.setup.parameters.*(spec.field);
    value = world.real(spec.key, spec.domain, value).value_or(value);
  }
  parsed.movement_period = read_period(world, "periode_mouvement_s", parsed.setup.movement_period);
  parsed.setup.movement_period = parsed.movement_period.value_or(parsed.setup.movement_period);
  parsed.setup.exchange_period =
      read_period(world, "periode_echange_s", parsed.setup.exchange_period)
          .value_or(parsed.setup.exchange_period);
  world.reject_unknown_keys();

  read_population(root, total_energy, parsed.setup);
  return parsed;
}

std::optional<command::Command> read_command(Section& event,
                                             const std::optional<spatial::Space>& space) {
  constexpr std::array<std::string_view, 3> types{"ajouter_particule", "retirer_particule",
                                                  "modifier_parametre"};
  const std::optional<std::size_t> type = event.choice("type", types);
  if (!type) {
    return std::nullopt;  // rien ne dit quelles autres clés sont permises
  }
  std::optional<command::Command> command;
  switch (*type) {  // dans l'ordre de `types`
    case 0:
      command = read_addition(event, space);
      break;
    case 1:
      command = read_removal(event);
      break;
    default:
      command = read_parameter_change(event);
      break;
  }
  event.reject_unknown_keys(types.at(*type));
  return command;
}

std::vector<metrics::SeriesDefinition> recorded_series(const ParsedSetup& parsed) {
  // Un monde vide, de mêmes périodes : il déclare ses séries à sa construction.
  const world::Setup empty{.space = parsed.setup.space,
                           .movement_period = parsed.setup.movement_period,
                           .exchange_period = parsed.setup.exchange_period};
  metrics::Registry registry;
  const world::ParticleWorld world{empty, 1, &registry};
  std::vector<metrics::SeriesDefinition> series_list;
  for (const metrics::Series& series : registry.series_list()) {
    series_list.push_back(series.definition());
  }
  return series_list;
}

}  // namespace alife::scenario
