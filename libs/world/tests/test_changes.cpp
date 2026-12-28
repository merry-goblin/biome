// SPDX-License-Identifier: MIT
// Modifications d'un monde (tranche T0.11) : refus et cas limites de la table R, identifiants et
// réservoir (C7) ; hash recalculé d'après son contrat (C8).

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/time.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/world/particles.hpp"
#include "world_helpers.hpp"
#include "naive_reference.hpp"

namespace {

using namespace alife::world::tests;
using alife::world::Setup;
using alife::world::ParticleWorld;
using alife::world::Parameter;
using alife::world::Parameters;
using alife::world::Particle;
using alife::world::Rejection;
using alife::world::Response;

/// Monde de 8 m sur 6 m, sans particule, avec 10 J.
Setup ten_joule_setup(Topology topology) {
  return {.seed = 21, .space = Space{{8.0F, 6.0F}, topology}, .total_energy = Energy{10.0}};
}

// --- Table R ------------------------------------------------------------------------------------

struct Trial {
  std::string reason{};
  Rejection expected{};
  std::function<Response(ParticleWorld&)> run_query{};
};

/// Les refus de la table R, pour un monde où il reste 6 J au réservoir, et dont les particules 1 à
/// 3 ont été attribuées, la 2 étant déjà retirée.
std::vector<Trial> table_r_rejections(Topology topology) {
  std::vector<Trial> trials;
  const auto addition = [&](const std::string& reason, Rejection expected, Vec2<float> position,
                         Vec2<float> velocity, double joules) {
    trials.push_back({reason, expected, [=](ParticleWorld& world) {
                        return world.add(position, velocity, Energy{joules});
                      }});
  };
  constexpr Vec2<float> here{1.0F, 1.0F};
  constexpr Vec2<float> at_rest{};
  // En tore, le côté lui-même est hors du monde ; entre des murs, le premier nombre après lui.
  const bool torus = topology == Topology::Torus;
  const float too_far_x = torus ? 8.0F : std::nextafter(8.0F, 9.0F);
  const float too_far_y = torus ? 6.0F : std::nextafter(6.0F, 9.0F);
  for (const float x : {too_far_x, -0.1F, quiet_nan_f, infinity_f, -infinity_f}) {
    addition("position x " + to_text(x), Rejection::PositionOutsideWorld, {x, 1.0F}, at_rest, 1.0);
  }
  for (const float y : {too_far_y, -0.1F, quiet_nan_f, infinity_f, -infinity_f}) {
    addition("position y " + to_text(y), Rejection::PositionOutsideWorld, {1.0F, y}, at_rest, 1.0);
  }
  for (const float v : {quiet_nan_f, infinity_f, -infinity_f}) {
    addition("vitesse x " + to_text(v), Rejection::InvalidVelocity, here, {v, 0.0F}, 1.0);
    addition("vitesse y " + to_text(v), Rejection::InvalidVelocity, here, {0.0F, v}, 1.0);
  }
  for (const double joules : {-1.0, quiet_nan, infinity, -infinity}) {
    addition("energie " + to_text(joules), Rejection::InvalidEnergy, here, at_rest, joules);
  }
  addition("energie au dessus du reservoir", Rejection::InsufficientReservoir, here, at_rest,
        std::nextafter(6.0, 7.0));
  // Plusieurs raisons à la fois : la première dans l'ordre de l'énumération.
  constexpr Vec2<float> outside{-1.0F, 1.0F};
  constexpr Vec2<float> wild{quiet_nan_f, 0.0F};
  addition("tout est faux", Rejection::PositionOutsideWorld, outside, wild, -1.0);
  addition("position et reservoir", Rejection::PositionOutsideWorld, outside, at_rest, 100.0);
  addition("vitesse et energie", Rejection::InvalidVelocity, here, wild, quiet_nan);
  addition("vitesse et reservoir", Rejection::InvalidVelocity, here, wild, 100.0);

  for (const std::uint64_t id : {std::uint64_t{0}, std::uint64_t{2}, std::uint64_t{4},
                                 std::numeric_limits<std::uint64_t>::max()}) {
    trials.push_back({"retirer " + to_text(id), Rejection::UnknownParticle,
                      [id](ParticleWorld& world) { return world.remove(EntityId{id}); }});
  }

  const auto change = [&](Parameter parameter, double value) {
    trials.push_back({"parametre " + to_text(static_cast<int>(parameter)) + " a " + to_text(value),
                      Rejection::InvalidValue,
                      [=](ParticleWorld& world) { return world.set_parameter(parameter, value); }});
  };
  for (const Parameter parameter : {Parameter::MaxSpeed, Parameter::ExchangeRange}) {
    for (const double value : {-0.1, 1'000'000.1, quiet_nan, infinity, -infinity}) {
      change(parameter, value);
    }
    change(parameter, std::nextafter(1'000'000.0, infinity));
  }
  for (const Parameter parameter : {Parameter::Agitation, Parameter::ExchangeFraction}) {
    for (const double value : {-0.1, 1.0000001, quiet_nan, infinity, -infinity}) {
      change(parameter, value);
    }
    change(parameter, std::nextafter(1.0, infinity));
  }
  return trials;
}

std::vector<std::uint64_t> ids_of(const ParticleWorld& world) {
  std::vector<std::uint64_t> ids;
  for (const Particle& item : world.particles()) {
    ids.push_back(item.id.value);
  }
  return ids;
}

constexpr Response accepted(std::uint64_t id) {
  return {Rejection::None, EntityId{id}};
}

}  // namespace

TEST_CASE("C7 T11 - refus de la table R sans rien changer", "[world][modifications][C7]") {
  for (const Topology topology : both_topologies) {
    ParticleWorld world{ten_joule_setup(topology), 1};
    REQUIRE(world.add({2.0F, 2.0F}, {0.5F, 0.0F}, Energy{1.0}) == accepted(1));
    REQUIRE(world.add({3.0F, 2.0F}, {0.0F, 0.5F}, Energy{2.0}) == accepted(2));
    REQUIRE(world.add({4.0F, 2.0F}, {0.0F, 0.0F}, Energy{3.0}) == accepted(3));
    REQUIRE(world.remove(EntityId{2}) == accepted(2));
    const State before = state_of(world);
    const std::uint64_t hash_before = world.hash();
    REQUIRE(before.reserve == Energy{6.0});
    for (const Trial& trial : table_r_rejections(topology)) {
      CAPTURE(name_of(topology), trial.reason);
      CHECK(trial.run_query(world) == Response{.rejection = trial.expected});
      CHECK(difference(state_of(world), before) == "");
      CHECK(world.hash() == hash_before);
    }
    // Aucun refus n'a consommé d'identifiant.
    CHECK(world.add({1.0F, 1.0F}, {}, Energy{1.0}) == accepted(4));
  }
}

TEST_CASE("C7 T11 - identifiants et reservoir", "[world][modifications][C7]") {
  ParticleWorld world{ten_joule_setup(Topology::Walls), 1};
  const auto add = [&](Vec2<float> position, double joules) {
    return world.add(position, {}, Energy{joules});
  };
  // 0,1 et 0,3 n'ont pas de valeur exacte : le réservoir perd et regagne ce nombre, arrondi
  // compris.
  double reservoir = 10.0;
  for (std::uint64_t id = 1; id <= 5; ++id) {
    const double joules = 0.1 + 0.3 * static_cast<double>(id);
    REQUIRE(add({static_cast<float>(id), 1.0F}, joules) == accepted(id));
    reservoir -= joules;
    CHECK(world.reservoir().value() == reservoir);
  }
  CHECK(world.remove(EntityId{2}) == accepted(2));
  reservoir += 0.1 + 0.3 * 2.0;
  CHECK(world.reservoir().value() == reservoir);
  CHECK(world.remove(EntityId{2}) == Response{.rejection = Rejection::UnknownParticle});
  CHECK(add({6.0F, 1.0F}, 0.0) == accepted(6));  // une énergie nulle est permise
  CHECK(ids_of(world) == std::vector<std::uint64_t>{1, 3, 4, 5, 6});
  for (const Particle& item : world.particles()) {
    CHECK(item.position == Vec3<float>{static_cast<float>(item.id.value), 1.0F, 0.0F});
  }

  // L'identifiant de la dernière particule, retirée, ne ressert pas non plus ; ni celui d'un monde
  // vidé.
  CHECK(world.remove(EntityId{6}) == accepted(6));
  CHECK(add({7.0F, 1.0F}, 1.0) == accepted(7));
  for (const std::uint64_t id : ids_of(world)) {
    CHECK(world.remove(EntityId{id}) == accepted(id));
  }
  CHECK(world.particles().empty());

  // Toute l'énergie du réservoir, sur le mur, et plus vite que vitesse_max.
  const Energy everything = world.reservoir();
  CHECK(world.add({8.0F, 6.0F}, {-50.0F, 3.0F}, everything) == accepted(8));
  CHECK(world.reservoir() == Energy{0.0});
  REQUIRE(world.particles().size() == 1);
  CHECK(world.particles().front() ==
        Particle{EntityId{8}, {8.0F, 6.0F, 0.0F}, {-50.0F, 3.0F, 0.0F}, everything});
}

TEST_CASE("C7 T11 - reglages acceptes sans toucher au depart", "[world][modifications][C7]") {
  ParticleWorld world{ten_joule_setup(Topology::Torus), 1};
  // Les deux bornes de chaque domaine, puis une valeur que float arrondirait ; les autres
  // paramètres ne changent pas.
  Parameters expected_values{};
  REQUIRE(world.parameters() == expected_values);
  const auto set_parameter = [&](Parameter parameter, double& field, double value) {
    CAPTURE(static_cast<int>(parameter), value);
    field = value;
    CHECK(world.set_parameter(parameter, value) == Response{});
    CHECK(world.parameters() == expected_values);
  };
  for (const double fraction : {0.0, 1.0, 0.3}) {
    set_parameter(Parameter::Agitation, expected_values.agitation, fraction);
    set_parameter(Parameter::ExchangeFraction, expected_values.exchange_fraction, fraction);
  }
  for (const double value : {0.0, 1'000'000.0, 3.3}) {
    set_parameter(Parameter::MaxSpeed, expected_values.max_speed, value);
    set_parameter(Parameter::ExchangeRange, expected_values.exchange_range, value);
  }
  // Le départ, lui, reste celui de la construction : c'est lui qui sert au rejeu.
  const Setup& setup = world.setup();
  CHECK(setup.parameters == Parameters{});
  CHECK(setup.seed == 21);
  CHECK(setup.space.size() == Vec2<float>{8.0F, 6.0F});
  CHECK(setup.space.topology() == Topology::Torus);
  CHECK(setup.particle_count == 0);
  CHECK(setup.total_energy == Energy{10.0});
  CHECK(setup.max_initial_energy == Energy{0.0});
  CHECK(setup.movement_period == Step{10'000});
  CHECK(setup.exchange_period == Step{20'000});
}

TEST_CASE("C8 T11 - hash recalcule d apres le contrat", "[world][modifications][C8]") {
  for (const Topology topology : both_topologies) {
    ParticleWorld world{{.seed = 77,
                           .space = Space{{9.0F, 7.0F}, topology},
                           .particle_count = 20,
                           .total_energy = Energy{100.0},
                           .max_initial_energy = Energy{4.0}},
                          1};
    std::uint64_t last = 20;
    std::vector<std::uint64_t> seen_hashes;
    const auto check = [&](const char* when) {
      INFO(name_of(topology) << ", " << when);
      CHECK(world.hash() == contract_hash(state_of(world), last));
      seen_hashes.push_back(world.hash());
    };
    check("au depart");
    world.advance_to(Instant{1});
    check("apres un pas");
    world.advance_to(Instant{2});
    check("apres une microseconde sans aucun pas");
    world.advance_to(Instant{70'000});
    check("apres sept pas");
    world.add({8.5F, 0.25F}, {0.5F, -0.25F}, Energy{3.3});
    ++last;
    check("apres un ajout");
    world.set_parameter(Parameter::MaxSpeed, 2.1);
    check("vitesse_max");
    world.set_parameter(Parameter::Agitation, 0.7);
    check("agitation");
    world.set_parameter(Parameter::ExchangeRange, 1.9);
    check("portee_echange");
    world.set_parameter(Parameter::ExchangeFraction, 0.3);
    check("part_echangee");
    world.remove(EntityId{21});
    check("apres le retrait de la derniere");
    world.remove(EntityId{1});
    check("apres le retrait de la premiere");
    world.advance_to(Instant{100'000});
    check("apres d autres pas");
    // Chaque étape change le hash, le seul instant compris.
    for (std::size_t index = 1; index < seen_hashes.size(); ++index) {
      CAPTURE(index);
      CHECK(seen_hashes[index] != seen_hashes[index - 1]);
    }
  }

  // Un monde sans aucune particule : seul l'instant change.
  ParticleWorld empty{ten_joule_setup(Topology::Torus), 1};
  State expected = state_of(empty);
  CHECK(empty.hash() == contract_hash(expected, 0));
  empty.advance_to(Instant{12'345});
  expected.instant = Instant{12'345};
  CHECK(empty.hash() == contract_hash(expected, 0));
}
