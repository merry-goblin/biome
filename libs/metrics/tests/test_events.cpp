// SPDX-License-Identifier: MIT
// Événements en mémoire (tranche T0.10) : valeurs particulières (C4), refus et relecture (C5).
// Erreurs attendues : table E de la fiche de tranche, section 1.

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/registry.hpp"
#include "metrics_helpers.hpp"

namespace {

using namespace alife::metrics::tests;
using alife::metrics::EventDefinition;
using alife::metrics::EventLog;
using alife::metrics::Registry;

using Texts = std::vector<std::string>;

EventDefinition two_field_definition() {
  return {.name = "naissance",
          .description = "nouvel etre",
          .fields = {{.name = "parent", .unit = "1", .description = "identifiant du parent"},
                     {.name = "energie", .unit = "J", .description = "recue du parent"}}};
}

}  // namespace

TEST_CASE("C4 T10 - valeurs particulieres dans un evenement", "[metrics][evenements][C4]") {
  EventLog births{two_field_definition()};
  const Error error = error_from([&] {
    births.append(Instant{0}, EntityId{1}, {-0.0, negative_nan()});
    births.append(Instant{0}, EntityId{2}, {infinity, -infinity});
  });
  CHECK(error == Error::None);
  CHECK(events_of(births) == Texts{"0 ; 1 ; 0 ; nan", "0 ; 2 ; inf ; -inf"});
}

TEST_CASE("C5 T10 - evenements gardes ou refuses", "[metrics][evenements][C5]") {
  constexpr std::size_t max_index = (std::numeric_limits<std::size_t>::max)();
  Registry registry{4};
  EventLog& births = registry.add_event_log(two_field_definition());
  CHECK(births.count() == 0);
  CHECK(error_from([&] { static_cast<void>(births.event(0)); }) == Error::OutOfRange);

  const auto append = [&](std::int64_t instant, std::initializer_list<double> values) {
    return error_from([&] { births.append(Instant{instant}, EntityId{9}, values); });
  };
  // Un instant quelconque ; deux événements identiques, puis un troisième, au même instant.
  CHECK(append(25, {7.0, 0.5}) == Error::None);
  CHECK(append(25, {7.0, 0.5}) == Error::None);
  CHECK(append(25, {8.0, 0.25}) == Error::None);
  Texts kept{"25 ; 9 ; 7 ; 0.5", "25 ; 9 ; 7 ; 0.5", "25 ; 9 ; 8 ; 0.25"};
  CHECK(events_of(births) == kept);

  // Après chaque refus, rien n'a changé ; puis un nouvel événement, d'une autre entité, garde bien
  // ses propres valeurs : un reste de l'événement refusé les décalerait.
  std::uint64_t entity = 100;
  const auto check_after_rejection = [&] {
    CHECK(events_of(births) == kept);
    const std::string number = std::to_string(entity);
    const double parent = static_cast<double>(entity) + 0.5;
    births.append(Instant{30}, EntityId{entity}, {parent, -parent});
    kept.push_back("30 ; " + number + " ; " + number + ".5 ; -" + number + ".5");
    CHECK(events_of(births) == kept);
    ++entity;
  };
  CHECK(append(40, {}) == Error::InvalidArgument);
  check_after_rejection();
  CHECK(append(40, {1.0}) == Error::InvalidArgument);
  check_after_rejection();
  CHECK(append(40, {1.0, 2.0, 3.0}) == Error::InvalidArgument);
  check_after_rejection();
  CHECK(append(24, {1.0, 2.0}) == Error::InvalidArgument);  // avant le premier
  check_after_rejection();
  CHECK(append(29, {1.0, 2.0}) == Error::InvalidArgument);  // après lui, mais avant le dernier
  check_after_rejection();
  REQUIRE(births.count() == 8);
  for (const std::size_t index : {std::size_t{8}, max_index}) {
    INFO("rang " << index);
    CHECK(error_from([&] { static_cast<void>(births.event(index)); }) == Error::OutOfRange);
  }

  // L'ordre des dates ne compte que dans un même type.
  EventLog& showers =
      registry.add_event_log({.name = "averse", .description = "pluie sur tous"});
  CHECK(error_from([&] { showers.append(Instant{3}, EntityId{}, {1.0}); }) ==
        Error::InvalidArgument);
  showers.append(Instant{3}, EntityId{}, {});
  CHECK(events_of(showers) == Texts{"3 ; 0"});
}
