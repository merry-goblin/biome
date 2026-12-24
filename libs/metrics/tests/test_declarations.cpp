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

#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/evenements.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "outils_metrics.hpp"

namespace {

using namespace alife::metrics::tests;
using alife::metrics::DefinitionEvenements;
using alife::metrics::DefinitionSerie;
using alife::metrics::Evenements;
using alife::metrics::Registre;
using alife::metrics::Serie;

constexpr std::size_t nombre_de_champs = 4;

/// Une série et un type d'événements bien déclarés.
struct Definitions {
  DefinitionSerie serie{
      .nom = "masse", .unite = "kg", .description = "masse de tous", .periode = Pas{10}};
  DefinitionEvenements type{
      .nom = "naissance",
      .description = "nouvel etre",
      .champs = {{.nom = "parent", .unite = "1", .description = "identifiant du parent"},
                 {.nom = "energie", .unite = "J", .description = "recue du parent"},
                 {.nom = "x", .unite = "m", .description = "position"},
                 {.nom = "y", .unite = "m", .description = "position"}}};
};

enum class Genre : std::uint8_t { Serie, Type, Champ };

/// Un des huit textes d'une déclaration. Pour un champ, `rang` dit lequel ; il ne sert pas
/// ailleurs.
struct Place {
  const char* quoi;
  Genre genre;
  bool est_un_nom;
  std::string& (*acces)(Definitions&, std::size_t rang);
};

constexpr std::array<Place, 8> places{{
    {"nom de serie", Genre::Serie, true,
     [](Definitions& d, std::size_t) -> std::string& { return d.serie.nom; }},
    {"unite de serie", Genre::Serie, false,
     [](Definitions& d, std::size_t) -> std::string& { return d.serie.unite; }},
    {"description de serie", Genre::Serie, false,
     [](Definitions& d, std::size_t) -> std::string& { return d.serie.description; }},
    {"nom de type", Genre::Type, true,
     [](Definitions& d, std::size_t) -> std::string& { return d.type.nom; }},
    {"description de type", Genre::Type, false,
     [](Definitions& d, std::size_t) -> std::string& { return d.type.description; }},
    {"nom de champ", Genre::Champ, true,
     [](Definitions& d, std::size_t rang) -> std::string& { return d.type.champs[rang].nom; }},
    {"unite de champ", Genre::Champ, false,
     [](Definitions& d, std::size_t rang) -> std::string& { return d.type.champs[rang].unite; }},
    {"description de champ", Genre::Champ, false,
     [](Definitions& d, std::size_t rang) -> std::string& {
       return d.type.champs[rang].description;
     }},
}};

/// Appelle essai(place, rang) pour chaque place ; pour un champ, à chaque rang.
template <class Essai>
void pour_chaque_place(const Essai& essai) {
  for (const Place& place : places) {
    const std::size_t rangs = place.genre == Genre::Champ ? nombre_de_champs : 1;
    for (std::size_t rang = 0; rang < rangs; ++rang) {
      INFO(place.quoi << ", rang " << rang);
      essai(place, rang);
    }
  }
}

/// Les définitions d'essai, avec ce texte à cette place.
Definitions avec(const Place& place, std::size_t rang, const std::string& valeur) {
  Definitions definitions;
  place.acces(definitions, rang) = valeur;
  return definitions;
}

/// Texte affichable partout : un octet hors de l'ASCII imprimable s'écrit par son code, « {10} ».
std::string lisible(const std::string& brut) {
  std::string resultat;
  for (const char octet : brut) {
    if (octet >= ' ' && octet <= '~') {
      resultat += octet;
    } else {
      resultat += "{" + std::to_string(static_cast<int>(static_cast<unsigned char>(octet))) + "}";
    }
  }
  return resultat;
}

/// Ce que lève la construction directe, sans registre.
Erreur construire(const Place& place, std::size_t rang, const std::string& valeur) {
  const Definitions definitions = avec(place, rang, valeur);
  return erreur_de([&] {
    if (place.genre == Genre::Serie) {
      const Serie serie{definitions.serie, 4};
    } else {
      const Evenements evenements{definitions.type};
    }
  });
}

/// Registre qui a déjà trois séries, dont une mesurée, et trois types d'événements, dont un noté.
class RegistreEnService {
 public:
  RegistreEnService() {
    energie_.mesurer(Instant{0}, 1.5);
    for (const char* nom : {"taille", "age"}) {
      registre_.ajouter_serie(
          {.nom = nom, .unite = "1", .description = "autre serie", .periode = Pas{10}});
    }
    retrait_.noter(Instant{7}, IdEntite{3}, {2.5});
    for (const char* nom : {"averse", "gel"}) {
      registre_.ajouter_evenements({.nom = nom, .description = "autre type"});
    }
  }

  Erreur ajouter(const DefinitionSerie& definition) {
    return erreur_de([&] { registre_.ajouter_serie(definition); });
  }
  Erreur ajouter(const DefinitionEvenements& definition) {
    return erreur_de([&] { registre_.ajouter_evenements(definition); });
  }
  Erreur ajouter(const Place& place, std::size_t rang, const std::string& valeur) {
    const Definitions definitions = avec(place, rang, valeur);
    return place.genre == Genre::Serie ? ajouter(definitions.serie) : ajouter(definitions.type);
  }

  /// Après des refus : rien n'a changé, les définitions corrigées sont acceptées, et les séries et
  /// les événements d'avant continuent.
  void verifier_apres_refus() {
    CHECK(registre_.series().size() == 3);
    CHECK(registre_.evenements().size() == 3);
    CHECK(registre_.serie("energie") == &energie_);
    CHECK(registre_.serie("masse") == nullptr);
    CHECK(fenetres_de(energie_) == std::vector<std::string>{"[0, 10[ 1 ; 1.5 ; 1.5 ; 1.5"});
    CHECK(evenements_de(retrait_) == std::vector<std::string>{"7 ; 3 ; 2.5"});

    CHECK(ajouter(Definitions{}.serie) == Erreur::Aucune);
    CHECK(ajouter(Definitions{}.type) == Erreur::Aucune);
    CHECK(registre_.series().size() == 4);
    CHECK(registre_.evenements().size() == 4);
    energie_.mesurer(Instant{10}, 2.5);
    CHECK(registre_.serie("energie") == &energie_);
    CHECK(fenetres_de(energie_).size() == 2);
    retrait_.noter(Instant{8}, IdEntite{4}, {0.0});
    CHECK(retrait_.nombre() == 2);
  }

 private:
  Registre registre_{4};
  Serie& energie_{registre_.ajouter_serie(
      {.nom = "energie", .unite = "J", .description = "energie totale", .periode = Pas{10}})};
  Evenements& retrait_{registre_.ajouter_evenements(
      {.nom = "retrait",
       .description = "particule retiree",
       .champs = {{.nom = "energie", .unite = "J", .description = "rendue"}}})};
};

}  // namespace

TEST_CASE("C1 T10 - textes refuses puis corriges", "[metrics][declarations][C1]") {
  const std::vector<std::string> noms_refuses{"",
                                              std::string(65, 'a'),
                                              "Energie",
                                              "énergie",
                                              "energie-totale",
                                              "energie.totale",
                                              "energie totale",
                                              std::string{"ener\0gie", 8},
                                              "2energie",
                                              "_energie"};
  const std::vector<std::string> textes_refuses{"",     "un, deux", "dit \"plume\"", "unité",
                                                "a\nb", "a\r\n",    "a\x7F"};
  pour_chaque_place([&](const Place& place, std::size_t rang) {
    RegistreEnService registre;
    for (const std::string& refuse : place.est_un_nom ? noms_refuses : textes_refuses) {
      INFO("texte de " << refuse.size() << " octets : <" << lisible(refuse) << ">");
      CHECK(registre.ajouter(place, rang, refuse) == Erreur::ArgumentInvalide);
      CHECK(construire(place, rang, refuse) == Erreur::ArgumentInvalide);
    }
    registre.verifier_apres_refus();
  });
}

TEST_CASE("C1 T10 - chaque caractere accepte ou refuse", "[metrics][declarations][C1]") {
  pour_chaque_place([](const Place& place, std::size_t rang) {
    // Codes acceptés parmi les 256 octets, essayés un par un après ce début : « 48-57 95 ».
    const auto codes_acceptes = [&](const std::string& debut) {
      std::string codes;
      int premier = -1;  // du groupe en cours, ou -1
      for (int code = 0; code <= 256; ++code) {
        const bool accepte =
            code < 256 && construire(place, rang,
                                     debut + static_cast<char>(static_cast<unsigned char>(code)) +
                                         "z") == Erreur::Aucune;
        if (accepte && premier < 0) {
          premier = code;
        }
        if (!accepte && premier >= 0) {
          codes += (codes.empty() ? "" : " ") + std::to_string(premier);
          codes += premier < code - 1 ? "-" + std::to_string(code - 1) : "";
          premier = -1;
        }
      }
      return codes;
    };
    if (place.est_un_nom) {
      CHECK(codes_acceptes("a") == "48-57 95 97-122");  // chiffres, _, lettres
      CHECK(codes_acceptes("") == "97-122");            // en tête : lettres seules
    } else {
      // De l'espace au tilde, sauf le guillemet (34) et la virgule (44).
      CHECK(codes_acceptes("a") == "32-33 35-43 45-126");
    }
  });
}

TEST_CASE("C1 T10 - noms deja pris et reglages refuses", "[metrics][declarations][C1]") {
  SECTION("aucune fenetre") {
    CHECK(erreur_de([] { const Registre registre{0}; }) == Erreur::ArgumentInvalide);
    CHECK(erreur_de([] { const Serie serie{Definitions{}.serie, 0}; }) == Erreur::ArgumentInvalide);
  }
  SECTION("noms deja pris") {
    // Par le premier inscrit, le deuxième ou le dernier.
    RegistreEnService registre;
    Definitions definitions;
    for (const char* pris : {"energie", "taille", "age"}) {
      INFO(pris);
      definitions.serie.nom = pris;
      CHECK(registre.ajouter(definitions.serie) == Erreur::ArgumentInvalide);
    }
    for (const char* pris : {"retrait", "averse", "gel"}) {
      INFO(pris);
      definitions.type.nom = pris;
      CHECK(registre.ajouter(definitions.type) == Erreur::ArgumentInvalide);
    }
    registre.verifier_apres_refus();
  }
  SECTION("champs") {
    RegistreEnService registre;
    const auto refuser = [&](std::size_t rang, const std::string& nom) {
      INFO("champ " << rang << " : " << nom);
      Definitions definitions;
      definitions.type.champs[rang].nom = nom;
      CHECK(registre.ajouter(definitions.type) == Erreur::ArgumentInvalide);
      CHECK(erreur_de([&] { const Evenements evenements{definitions.type}; }) ==
            Erreur::ArgumentInvalide);
    };
    for (std::size_t rang = 0; rang < nombre_de_champs; ++rang) {
      refuser(rang, "t_us");
      refuser(rang, "entite");
      // Le nom de chacun des autres champs : voisins ou non, avant ou après.
      for (std::size_t autre = 0; autre < nombre_de_champs; ++autre) {
        if (autre != rang) {
          refuser(rang, Definitions{}.type.champs[autre].nom);
        }
      }
    }
    registre.verifier_apres_refus();
  }
}

TEST_CASE("C1 T10 - declarations acceptees et relues", "[metrics][declarations][C1]") {
  const std::string nom_long = "a" + std::string(63, '9');
  Registre registre{1};
  const Serie& con =
      registre.ajouter_serie({.nom = "con",  // nom réservé par Windows : le préfixe l'écarte
                              .unite = "m/s",
                              .description = " ~!#%()",
                              .periode = Pas{250}});
  const Serie& longue = registre.ajouter_serie(
      {.nom = nom_long, .unite = "1", .description = "x", .periode = Pas{1}});
  const Evenements& type_con =
      registre.ajouter_evenements({.nom = "con", .description = "sans champ"});
  const Evenements& naissance = registre.ajouter_evenements(Definitions{}.type);

  // Un nom de 64 caractères est permis partout.
  pour_chaque_place([&](const Place& place, std::size_t rang) {
    if (place.est_un_nom) {
      CHECK(construire(place, rang, nom_long) == Erreur::Aucune);
    }
  });

  CHECK(registre.serie("con") == &con);
  CHECK(registre.serie(nom_long) == &longue);
  for (const std::string_view inconnu : {"", "co", "cons", "naissance"}) {
    INFO(inconnu);
    CHECK(registre.serie(inconnu) == nullptr);
  }

  CHECK(con.definition().nom == "con");
  CHECK(con.definition().unite == "m/s");
  CHECK(con.definition().description == " ~!#%()");
  CHECK(con.definition().periode.microsecondes() == 250);
  CHECK(type_con.definition().champs.empty());
  CHECK(naissance.definition().nom == "naissance");
  CHECK(naissance.definition().description == "nouvel etre");
  REQUIRE(naissance.definition().champs.size() == nombre_de_champs);
  CHECK(naissance.definition().champs[1].nom == "energie");
  CHECK(naissance.definition().champs[1].unite == "J");
  CHECK(naissance.definition().champs[1].description == "recue du parent");

  // Dans l'ordre des ajouts : ce sont les objets rendus.
  REQUIRE(registre.series().size() == 2);
  CHECK(&registre.series()[0] == &con);
  CHECK(&registre.series()[1] == &longue);
  REQUIRE(registre.evenements().size() == 2);
  CHECK(&registre.evenements()[0] == &type_con);
  CHECK(&registre.evenements()[1] == &naissance);
}
