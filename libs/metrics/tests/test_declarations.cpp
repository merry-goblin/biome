// SPDX-License-Identifier: MIT
// Déclarer des séries et des événements (tranche T0.10, C1) : formes refusées et acceptées, d'après
// les quatre premières lignes de la table E de la fiche de tranche, section 1.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/time.hpp"
#include "alife/metrics/events.hpp"
#include "alife/metrics/registry.hpp"
#include "alife/metrics/series.hpp"
#include "metrics_helpers.hpp"

namespace {

using namespace alife::metrics::tests;
using alife::metrics::EventDefinition;
using alife::metrics::SeriesDefinition;
using alife::metrics::EventLog;
using alife::metrics::Registry;
using alife::metrics::Series;

constexpr std::size_t field_count = 4;

/// Une série et un type d'événements bien déclarés.
struct Definitions {
  SeriesDefinition series{
      .name = "masse", .unit = "kg", .description = "masse de tous", .period = Step{10}};
  EventDefinition type{
      .name = "naissance",
      .description = "nouvel etre",
      .fields = {{.name = "parent", .unit = "1", .description = "identifiant du parent"},
                 {.name = "energie", .unit = "J", .description = "recue du parent"},
                 {.name = "x", .unit = "m", .description = "position"},
                 {.name = "y", .unit = "m", .description = "position"}}};
};

enum class Kind : std::uint8_t { Series, Type, EventField };

/// Un des huit textes d'une déclaration. Pour un champ, `rang` dit lequel ; il ne sert pas
/// ailleurs.
struct TextSlot {
  const char* what;
  Kind kind;
  bool is_name;
  std::string& (*access)(Definitions&, std::size_t index);
};

constexpr std::array<TextSlot, 8> slots{{
    {"nom de serie", Kind::Series, true,
     [](Definitions& d, std::size_t) -> std::string& { return d.series.name; }},
    {"unite de serie", Kind::Series, false,
     [](Definitions& d, std::size_t) -> std::string& { return d.series.unit; }},
    {"description de serie", Kind::Series, false,
     [](Definitions& d, std::size_t) -> std::string& { return d.series.description; }},
    {"nom de type", Kind::Type, true,
     [](Definitions& d, std::size_t) -> std::string& { return d.type.name; }},
    {"description de type", Kind::Type, false,
     [](Definitions& d, std::size_t) -> std::string& { return d.type.description; }},
    {"nom de champ", Kind::EventField, true,
     [](Definitions& d, std::size_t index) -> std::string& { return d.type.fields[index].name; }},
    {"unite de champ", Kind::EventField, false,
     [](Definitions& d, std::size_t index) -> std::string& { return d.type.fields[index].unit; }},
    {"description de champ", Kind::EventField, false,
     [](Definitions& d, std::size_t index) -> std::string& {
       return d.type.fields[index].description;
     }},
}};

/// Appelle essai(place, rang) pour chaque place ; pour un champ, à chaque rang.
template <class Action>
void for_each_slot(const Action& action) {
  for (const TextSlot& slot : slots) {
    const std::size_t indices = slot.kind == Kind::EventField ? field_count : 1;
    for (std::size_t index = 0; index < indices; ++index) {
      INFO(slot.what << ", rang " << index);
      action(slot, index);
    }
  }
}

/// Les définitions d'essai, avec ce texte à cette place.
Definitions with(const TextSlot& slot, std::size_t index, const std::string& value) {
  Definitions definitions;
  slot.access(definitions, index) = value;
  return definitions;
}

/// Texte affichable partout : un octet hors de l'ASCII imprimable s'écrit par son code, « {10} ».
std::string readable(const std::string& raw) {
  std::string result;
  for (const char byte : raw) {
    if (byte >= ' ' && byte <= '~') {
      result += byte;
    } else {
      result += "{" + std::to_string(static_cast<int>(static_cast<unsigned char>(byte))) + "}";
    }
  }
  return result;
}

/// Ce que lève la construction directe, sans registre.
Error build(const TextSlot& slot, std::size_t index, const std::string& value) {
  const Definitions definitions = with(slot, index, value);
  return error_from([&] {
    if (slot.kind == Kind::Series) {
      const Series series{definitions.series, 4};
    } else {
      const EventLog events{definitions.type};
    }
  });
}

/// Registre qui a déjà trois séries, dont une mesurée, et trois types d'événements, dont un noté.
class RegistryInUse {
 public:
  RegistryInUse() {
    energy_.record(Instant{0}, 1.5);
    for (const char* name : {"taille", "age"}) {
      registry_.add_series(
          {.name = name, .unit = "1", .description = "autre serie", .period = Step{10}});
    }
    removal_.append(Instant{7}, EntityId{3}, {2.5});
    for (const char* name : {"averse", "gel"}) {
      registry_.add_event_log({.name = name, .description = "autre type"});
    }
  }

  Error add(const SeriesDefinition& definition) {
    return error_from([&] { registry_.add_series(definition); });
  }
  Error add(const EventDefinition& definition) {
    return error_from([&] { registry_.add_event_log(definition); });
  }
  Error add(const TextSlot& slot, std::size_t index, const std::string& value) {
    const Definitions definitions = with(slot, index, value);
    return slot.kind == Kind::Series ? add(definitions.series) : add(definitions.type);
  }

  /// Après des refus : rien n'a changé, les définitions corrigées sont acceptées, et les séries et
  /// les événements d'avant continuent.
  void check_after_rejection() {
    CHECK(registry_.series_list().size() == 3);
    CHECK(registry_.event_logs().size() == 3);
    CHECK(registry_.series("energie") == &energy_);
    CHECK(registry_.series("masse") == nullptr);
    CHECK(windows_of(energy_) == std::vector<std::string>{"[0, 10[ 1 ; 1.5 ; 1.5 ; 1.5"});
    CHECK(events_of(removal_) == std::vector<std::string>{"7 ; 3 ; 2.5"});

    CHECK(add(Definitions{}.series) == Error::None);
    CHECK(add(Definitions{}.type) == Error::None);
    CHECK(registry_.series_list().size() == 4);
    CHECK(registry_.event_logs().size() == 4);
    energy_.record(Instant{10}, 2.5);
    CHECK(registry_.series("energie") == &energy_);
    CHECK(windows_of(energy_).size() == 2);
    removal_.append(Instant{8}, EntityId{4}, {0.0});
    CHECK(removal_.count() == 2);
  }

 private:
  Registry registry_{4};
  Series& energy_{registry_.add_series(
      {.name = "energie", .unit = "J", .description = "energie totale", .period = Step{10}})};
  EventLog& removal_{registry_.add_event_log(
      {.name = "retrait",
       .description = "particule retiree",
       .fields = {{.name = "energie", .unit = "J", .description = "rendue"}}})};
};

}  // namespace

TEST_CASE("C1 T10 - textes refuses puis corriges", "[metrics][declarations][C1]") {
  const std::vector<std::string> rejected_names{"",
                                              std::string(65, 'a'),
                                              "Energie",
                                              "énergie",
                                              "energie-totale",
                                              "energie.totale",
                                              "energie totale",
                                              std::string{"ener\0gie", 8},
                                              "2energie",
                                              "_energie"};
  const std::vector<std::string> rejected_texts{"",     "un, deux", "dit \"plume\"", "unité",
                                                "a\nb", "a\r\n",    "a\x7F"};
  for_each_slot([&](const TextSlot& slot, std::size_t index) {
    RegistryInUse registry;
    for (const std::string& rejected : slot.is_name ? rejected_names : rejected_texts) {
      INFO("texte de " << rejected.size() << " octets : <" << readable(rejected) << ">");
      CHECK(registry.add(slot, index, rejected) == Error::InvalidArgument);
      CHECK(build(slot, index, rejected) == Error::InvalidArgument);
    }
    registry.check_after_rejection();
  });
}

TEST_CASE("C1 T10 - chaque caractere accepte ou refuse", "[metrics][declarations][C1]") {
  for_each_slot([](const TextSlot& slot, std::size_t index) {
    // Codes acceptés parmi les 256 octets, essayés un par un après ce début : « 48-57 95 ».
    const auto accepted_codes = [&](const std::string& start) {
      std::string codes;
      int first = -1;  // du groupe en cours, ou -1
      for (int code = 0; code <= 256; ++code) {
        const bool accepted =
            code < 256 && build(slot, index,
                                     start + static_cast<char>(static_cast<unsigned char>(code)) +
                                         "z") == Error::None;
        if (accepted && first < 0) {
          first = code;
        }
        if (!accepted && first >= 0) {
          codes += (codes.empty() ? "" : " ") + std::to_string(first);
          codes += first < code - 1 ? "-" + std::to_string(code - 1) : "";
          first = -1;
        }
      }
      return codes;
    };
    if (slot.is_name) {
      CHECK(accepted_codes("a") == "48-57 95 97-122");  // chiffres, _, lettres
      CHECK(accepted_codes("") == "97-122");            // en tête : lettres seules
    } else {
      // De l'espace au tilde, sauf le guillemet (34) et la virgule (44).
      CHECK(accepted_codes("a") == "32-33 35-43 45-126");
    }
  });
}

TEST_CASE("C1 T10 - noms deja pris et reglages refuses", "[metrics][declarations][C1]") {
  SECTION("aucune fenetre") {
    CHECK(error_from([] { const Registry registry{0}; }) == Error::InvalidArgument);
    CHECK(error_from([] { const Series series{Definitions{}.series, 0}; }) == Error::InvalidArgument);
  }
  SECTION("noms deja pris") {
    // Par le premier inscrit, le deuxième ou le dernier.
    RegistryInUse registry;
    Definitions definitions;
    for (const char* taken : {"energie", "taille", "age"}) {
      INFO(taken);
      definitions.series.name = taken;
      CHECK(registry.add(definitions.series) == Error::InvalidArgument);
    }
    for (const char* taken : {"retrait", "averse", "gel"}) {
      INFO(taken);
      definitions.type.name = taken;
      CHECK(registry.add(definitions.type) == Error::InvalidArgument);
    }
    registry.check_after_rejection();
  }
  SECTION("champs") {
    RegistryInUse registry;
    const auto reject = [&](std::size_t index, const std::string& name) {
      INFO("champ " << index << " : " << name);
      Definitions definitions;
      definitions.type.fields[index].name = name;
      CHECK(registry.add(definitions.type) == Error::InvalidArgument);
      CHECK(error_from([&] { const EventLog events{definitions.type}; }) ==
            Error::InvalidArgument);
    };
    for (std::size_t index = 0; index < field_count; ++index) {
      reject(index, "t_us");
      reject(index, "entite");
      // Le nom de chacun des autres champs : voisins ou non, avant ou après.
      for (std::size_t other = 0; other < field_count; ++other) {
        if (other != index) {
          reject(index, Definitions{}.type.fields[other].name);
        }
      }
    }
    registry.check_after_rejection();
  }
}

TEST_CASE("C1 T10 - declarations acceptees et relues", "[metrics][declarations][C1]") {
  const std::string long_name = "a" + std::string(63, '9');
  Registry registry{1};
  const Series& con_series =
      registry.add_series({.name = "con",  // nom réservé par Windows : le préfixe l'écarte
                              .unit = "m/s",
                              .description = " ~!#%()",
                              .period = Step{250}});
  const Series& long_series = registry.add_series(
      {.name = long_name, .unit = "1", .description = "x", .period = Step{1}});
  const EventLog& con_events =
      registry.add_event_log({.name = "con", .description = "sans champ"});
  const EventLog& birth = registry.add_event_log(Definitions{}.type);

  // Un nom de 64 caractères est permis partout.
  for_each_slot([&](const TextSlot& slot, std::size_t index) {
    if (slot.is_name) {
      CHECK(build(slot, index, long_name) == Error::None);
    }
  });

  CHECK(registry.series("con") == &con_series);
  CHECK(registry.series(long_name) == &long_series);
  for (const std::string_view unknown : {"", "co", "cons", "naissance"}) {
    INFO(unknown);
    CHECK(registry.series(unknown) == nullptr);
  }

  CHECK(con_series.definition().name == "con");
  CHECK(con_series.definition().unit == "m/s");
  CHECK(con_series.definition().description == " ~!#%()");
  CHECK(con_series.definition().period.microseconds() == 250);
  CHECK(con_events.definition().fields.empty());
  CHECK(birth.definition().name == "naissance");
  CHECK(birth.definition().description == "nouvel etre");
  REQUIRE(birth.definition().fields.size() == field_count);
  CHECK(birth.definition().fields[1].name == "energie");
  CHECK(birth.definition().fields[1].unit == "J");
  CHECK(birth.definition().fields[1].description == "recue du parent");

  // Dans l'ordre des ajouts : ce sont les objets rendus.
  REQUIRE(registry.series_list().size() == 2);
  CHECK(&registry.series_list()[0] == &con_series);
  CHECK(&registry.series_list()[1] == &long_series);
  REQUIRE(registry.event_logs().size() == 2);
  CHECK(&registry.event_logs()[0] == &con_events);
  CHECK(&registry.event_logs()[1] == &birth);
}
