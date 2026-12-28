// SPDX-License-Identifier: MIT
// Index (tranche T0.8), hors réponses des requêtes : réglages et taille du monde (C5),
// reconstruction (C6), erreurs des requêtes (C14), tableau de sortie (C15). Refus : table E de la
// fiche, section 1.

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/spatial/spatial_index.hpp"
#include "spatial_helpers.hpp"

namespace {

using namespace alife::spatial::tests;
using alife::core::IdEntite;
using alife::core::Vec2;
using alife::spatial::Element;
using alife::spatial::Espace;
using alife::spatial::Index;
using alife::spatial::ReglagesIndex;
using alife::spatial::Resultat;
using alife::spatial::Topologie;

Espace tore_100() {
  return Espace{{100.0F, 100.0F}, Topologie::Tore};
}
Espace murs_100() {
  return Espace{{100.0F, 100.0F}, Topologie::Murs};
}
constexpr ReglagesIndex reglages_usuels{10.0F, 1.0F, 5.0F};

/// Quarante éléments en ligne, de 1 en 1 mètre, d'identifiants 101 à 140 et de rayon 1.
std::vector<Element> quarante_elements() {
  std::vector<Element> elements;
  for (std::uint64_t i = 0; i < 40; ++i) {
    elements.push_back({IdEntite{101U + i}, {50.0F + static_cast<float>(i), 50.0F}, 1.0F, 1U});
  }
  return elements;
}

/// Une requête de chaque sorte qui trouve plusieurs des quarante éléments.
constexpr Requete requete_usuelle{.depart = {45.5F, 50.0F},
                                  .rayon = 8.0F,
                                  .k = 3,
                                  .direction = {1.0F, 0.0F},
                                  .demi_angle = 0.5F,
                                  .portee = 10.0F};

/// Réponses aux quatre sortes de requêtes, à la suite.
std::vector<std::vector<Resultat>> quatre_reponses(const Index& index, const Requete& requete) {
  std::vector<std::vector<Resultat>> reponses;
  for (const Sorte sorte : toutes_les_sortes) {
    reponses.push_back(demander(sorte, index, requete));
  }
  return reponses;
}

std::vector<std::vector<Resultat>> quatre_attendus(const Monde& monde, const Requete& requete) {
  std::vector<std::vector<Resultat>> reponses;
  for (const Sorte sorte : toutes_les_sortes) {
    reponses.push_back(exhaustif(sorte, monde, requete));
  }
  return reponses;
}

/// Le message contient ce nombre, et pas seulement la fin d'un nombre plus long.
bool cite(const std::string& message, const std::string& nombre) {
  for (std::size_t p = message.find(nombre); p != std::string::npos;
       p = message.find(nombre, p + 1)) {
    const char avant = p == 0 ? ' ' : message[p - 1];
    if (std::isdigit(static_cast<unsigned char>(avant)) == 0 && avant != '.' && avant != ',') {
      return true;
    }
  }
  return false;
}

/// Message de l'erreur std::invalid_argument levée par `action` ; vide si rien n'est levé.
template <class Action>
std::string message_du_refus(Action action) {
  try {
    action();
  } catch (const std::invalid_argument& erreur) {
    return erreur.what();
  }
  return {};
}

}  // namespace

// --- C5 : réglages et taille du monde -----------------------------------------------------------

TEST_CASE("C5 T08 - reglages et mondes acceptes", "[spatial][index][C5]") {
  const auto accepte = [](Vec2<float> cotes, Topologie forme, ReglagesIndex reglages) {
    INFO(texte(cotes) << ", portee " << reglages.portee_max << ", rayon " << reglages.rayon_max
                      << ", cellule " << reglages.taille_cellule);
    CHECK_NOTHROW((Index{Espace{cotes, forme}, reglages}));
  };
  accepte({juste_au_dessus(22.0F), 23.0F}, Topologie::Tore, {10.0F, 1.0F, 5.0F});
  accepte({23.0F, juste_au_dessus(22.0F)}, Topologie::Tore, {10.0F, 1.0F, 5.0F});
  accepte({20.0F, 20.0F}, Topologie::Murs, {10.0F, 1.0F, 5.0F});
  for (const Topologie forme : {Topologie::Tore, Topologie::Murs}) {
    accepte({250.0F, 250.0F}, forme, {0.0F, 1.0F, 5.0F});
    accepte({250.0F, 250.0F}, forme, {10.0F, 0.0F, 5.0F});
    accepte({250.0F, 250.0F}, forme, {0.0F, 0.0F, 5.0F});
    accepte({250.0F, 250.0F}, forme, {10.0F, 1.0F, 1000.0F});
    accepte({250.0F, 250.0F}, forme, {10.0F, 1.0F, 1.0e-6F});
  }
}

TEST_CASE("C5 T08 - reglage invalide refuse", "[spatial][index][C5]") {
  for (const Espace& espace : {tore_100(), murs_100()}) {
    for (const float faux : {pas_un_nombre, infini, -infini, -1.0F}) {
      INFO((espace.topologie() == Topologie::Tore ? "tore" : "murs") << ", reglage " << faux);
      CHECK_THROWS_AS((Index{espace, {faux, 1.0F, 5.0F}}), std::invalid_argument);
      CHECK_THROWS_AS((Index{espace, {10.0F, faux, 5.0F}}), std::invalid_argument);
      CHECK_THROWS_AS((Index{espace, {10.0F, 1.0F, faux}}), std::invalid_argument);
    }
    CHECK_THROWS_AS((Index{espace, {10.0F, 1.0F, 0.0F}}), std::invalid_argument);
  }
}

TEST_CASE("C5 T08 - monde trop petit refuse en tore avec son message", "[spatial][index][C5]") {
  const auto message = [](Vec2<float> cotes) {
    return message_du_refus(
        [&] { const Index index{Espace{cotes, Topologie::Tore}, {10.0F, 1.0F, 5.0F}}; });
  };
  // Vingt mètres suffiraient à la règle « deux fois la portée » : le rayon compte aussi (ADR-0046).
  for (const Vec2<float> cotes :
       {Vec2<float>{20.0F, 20.0F}, Vec2<float>{250.0F, 20.0F}, Vec2<float>{20.0F, 250.0F}}) {
    const std::string refus = message(cotes);
    INFO(texte(cotes) << " : " << refus);
    CHECK(refus.find("trop petit") != std::string::npos);
    CHECK(cite(refus, "20 m"));
    CHECK(cite(refus, "22 m"));
    CHECK(cite(refus, "10 m"));
    CHECK(cite(refus, "1 m"));
  }
  // Exactement deux fois : refusé aussi.
  CHECK(message({22.0F, 22.0F}).find("trop petit") != std::string::npos);
  CHECK(message({250.0F, 22.0F}).find("trop petit") != std::string::npos);
}

TEST_CASE("C5 T08 - reglages extremes et reponses justes", "[spatial][index][C5]") {
  // Cellule de 1e-6 m dans 250 m : 250 millions de cellules par axe si l'index ne les bornait pas.
  constexpr std::uint64_t graine = 508;
  for (const Topologie forme : {Topologie::Tore, Topologie::Murs}) {
    for (const ReglagesIndex reglages :
         {ReglagesIndex{100.0F, 5.0F, 1.0e-6F}, ReglagesIndex{100.0F, 5.0F, 1000.0F},
          ReglagesIndex{0.0F, 5.0F, 5.0F}, ReglagesIndex{100.0F, 0.0F, 5.0F}}) {
      MondeTire tire;
      tire.monde.cotes = {250.0F, 250.0F};
      tire.monde.forme = forme;
      tire.monde.reglages = reglages;
      for (std::uint32_t rang = 0; rang < 60; ++rang) {
        tire.monde.elements.push_back(tirer_element(graine, rang, tire));
      }
      const Index index = construire(tire.monde);
      for (std::uint64_t rang = 0; rang < 20; ++rang) {
        const Requete requete = tirer_requete(graine, rang, tire);
        INFO(texte(tire.monde) << texte(requete));
        CHECK(quatre_reponses(index, requete) == quatre_attendus(tire.monde, requete));
      }
    }
  }
}

// --- C6 : reconstruire --------------------------------------------------------------------------

TEST_CASE("C6 T08 - avant toute reconstruction rien n est trouve", "[spatial][index][C6]") {
  Index index{tore_100(), reglages_usuels};
  for (const Sorte sorte : toutes_les_sortes) {
    CHECK(demander(sorte, index, requete_usuelle).empty());
  }
  // Le même index, une fois rempli, répond : l'absence de réponse venait bien du vide.
  const Monde monde{tore_100().taille(), Topologie::Tore, reglages_usuels, quarante_elements()};
  index.reconstruire(monde.elements);
  CHECK(quatre_reponses(index, requete_usuelle) == quatre_attendus(monde, requete_usuelle));
}

TEST_CASE("C6 T08 - element invalide refuse et contenu precedent garde", "[spatial][index][C6]") {
  struct Defaut {
    const char* nom;
    Element element;
  };
  const Element bon{IdEntite{900}, {50.0F, 60.0F}, 1.0F, 1U};
  const auto avec = [&](auto changer) {
    Element element = bon;
    changer(element);
    return element;
  };
  const std::vector<Defaut> communs{
      {"identifiant 0", avec([](Element& e) { e.id = IdEntite{}; })},
      {"x NaN", avec([](Element& e) { e.position.x = pas_un_nombre; })},
      {"y infini", avec([](Element& e) { e.position.y = infini; })},
      {"x negatif", avec([](Element& e) { e.position.x = -1.0F; })},
      {"y trop grand", avec([](Element& e) { e.position.y = juste_au_dessus(100.0F); })},
      {"rayon NaN", avec([](Element& e) { e.rayon = pas_un_nombre; })},
      {"rayon negatif", avec([](Element& e) { e.rayon = -1.0F; })},
      {"rayon trop grand", avec([](Element& e) { e.rayon = juste_au_dessus(1.0F); })}};

  for (const Espace& espace : {tore_100(), murs_100()}) {
    std::vector<Defaut> defauts = communs;
    if (espace.topologie() == Topologie::Tore) {
      defauts.push_back({"sur le cote en x", avec([](Element& e) { e.position.x = 100.0F; })});
      defauts.push_back({"sur le cote en y", avec([](Element& e) { e.position.y = 100.0F; })});
    }
    const Monde monde{espace.taille(), espace.topologie(), reglages_usuels, quarante_elements()};
    Index index = construire(monde);
    const auto attendus = quatre_attendus(monde, requete_usuelle);
    for (const Defaut& defaut : defauts) {
      // Le défaut est à l'indice 23, au milieu d'une suite par ailleurs valable et différente.
      std::vector<Element> suite(40, bon);
      suite[23] = defaut.element;
      const std::string refus = message_du_refus([&] { index.reconstruire(suite); });
      INFO(defaut.nom << " : " << refus);
      CHECK(cite(refus, "23"));
      CHECK(quatre_reponses(index, requete_usuelle) == attendus);
    }
  }
}

TEST_CASE("C6 T08 - cas limites acceptes", "[spatial][index][C6]") {
  Monde monde{murs_100().taille(), Topologie::Murs, reglages_usuels, quarante_elements()};
  Index index = construire(monde);
  const auto verifier = [&] {
    CHECK(quatre_reponses(index, requete_usuelle) == quatre_attendus(monde, requete_usuelle));
  };

  // Rayon égal au maximum (celui des quarante éléments), identifiants en double, élément dans le
  // coin des murs, catégories 0.
  monde.elements.push_back({IdEntite{101}, {47.0F, 50.0F}, 1.0F, 1U});
  monde.elements.push_back({IdEntite{7}, {100.0F, 100.0F}, 1.0F, 1U});
  monde.elements.push_back({IdEntite{8}, {45.5F, 50.0F}, 0.0F, 0U});
  index.reconstruire(monde.elements);
  verifier();
  const std::vector<Resultat> voisins = demander(Sorte::Disque, index, requete_usuelle);
  REQUIRE(voisins.size() == 5);
  CHECK(voisins[0] == Resultat{IdEntite{101}, 1.5F, 40});
  CHECK(voisins[1] == Resultat{IdEntite{101}, 4.5F, 0});

  // Une seconde reconstruction remplace la première ; les éléments sont copiés.
  {
    std::vector<Element> source{{IdEntite{3}, {50.0F, 50.0F}, 1.0F, 1U}};
    index.reconstruire(source);
    monde.elements = source;
    source[0].position = {10.0F, 10.0F};
  }
  verifier();

  // Suite vide.
  index.reconstruire({});
  monde.elements.clear();
  verifier();
}

// --- C14 : erreurs des requêtes -----------------------------------------------------------------

TEST_CASE("C14 T08 - parametre invalide refuse et sortie intacte", "[spatial][index][C14]") {
  const std::vector<Resultat> avant{{IdEntite{42}, 1.0F, 7}, {IdEntite{43}, 2.0F, 8}};
  const auto refuse = [&](Sorte sorte, const Index& index, const Requete& r) {
    INFO("sorte " << static_cast<int>(sorte) << ", " << texte(r));
    std::vector<Resultat> sortie = avant;
    switch (sorte) {
      case Sorte::Disque:
        CHECK_THROWS_AS(index.disque(r.depart, r.rayon, r.filtre, sortie), std::invalid_argument);
        break;
      case Sorte::KPlusProches:
        CHECK_THROWS_AS(index.k_plus_proches(r.depart, r.k, r.filtre, sortie),
                        std::invalid_argument);
        break;
      case Sorte::Cone:
        CHECK_THROWS_AS(index.cone(r.depart, r.direction, r.demi_angle, r.portee, r.filtre, sortie),
                        std::invalid_argument);
        break;
      case Sorte::PremierImpact:
        CHECK_THROWS_AS(index.premier_impact(r.depart, r.direction, r.portee, r.filtre),
                        std::invalid_argument);
        break;
    }
    CHECK(sortie == avant);
  };
  const auto avec = [](auto changer) {
    Requete r = requete_usuelle;
    changer(r);
    return r;
  };

  for (const Espace& espace : {tore_100(), murs_100()}) {
    const Index vide{espace, reglages_usuels};
    Index peuple{espace, reglages_usuels};
    peuple.reconstruire(quarante_elements());
    for (const Index* index :
         {static_cast<const Index*>(&vide), static_cast<const Index*>(&peuple)}) {
      for (const float faux : {pas_un_nombre, infini, -infini}) {
        for (const Sorte sorte : toutes_les_sortes) {
          refuse(sorte, *index, avec([&](Requete& r) { r.depart.x = faux; }));
          refuse(sorte, *index, avec([&](Requete& r) { r.depart.y = faux; }));
        }
        refuse(Sorte::KPlusProches, *index, avec([&](Requete& r) {
                 r.depart.x = faux;
                 r.k = 0;
               }));
        refuse(Sorte::Disque, *index, avec([&](Requete& r) { r.rayon = faux; }));
        refuse(Sorte::Cone, *index, avec([&](Requete& r) { r.demi_angle = faux; }));
      }
      refuse(Sorte::Disque, *index, avec([](Requete& r) { r.rayon = -1.0F; }));
      refuse(Sorte::Cone, *index, avec([](Requete& r) { r.demi_angle = -0.1F; }));
      refuse(Sorte::Cone, *index, avec([](Requete& r) { r.demi_angle = juste_au_dessus(pi); }));
      for (const Sorte sorte : {Sorte::Cone, Sorte::PremierImpact}) {
        for (const float faux : {pas_un_nombre, infini, -1.0F, juste_au_dessus(10.0F)}) {
          refuse(sorte, *index, avec([&](Requete& r) { r.portee = faux; }));
        }
        for (const Vec2<float> faux :
             {Vec2<float>{0.0F, 0.0F}, Vec2<float>{1.0e-30F, 0.0F}, Vec2<float>{1.0e30F, 0.0F},
              Vec2<float>{pas_un_nombre, 1.0F}, Vec2<float>{1.0F, infini}}) {
          refuse(sorte, *index, avec([&](Requete& r) { r.direction = faux; }));
        }
      }
    }
  }
}

// --- C15 : tableau de sortie --------------------------------------------------------------------

TEST_CASE("C15 T08 - sortie remplacee et reemployee sans allocation", "[spatial][index][C15]") {
  const Monde monde{tore_100().taille(), Topologie::Tore, reglages_usuels, quarante_elements()};
  const Index index = construire(monde);
  const Resultat ancien{IdEntite{42}, 1.0F, 7};
  const auto interroger = [&](Sorte sorte, const Requete& r, std::vector<Resultat>& sortie) {
    if (sorte == Sorte::Disque) {
      index.disque(r.depart, r.rayon, r.filtre, sortie);
    } else if (sorte == Sorte::KPlusProches) {
      index.k_plus_proches(r.depart, r.k, r.filtre, sortie);
    } else {
      index.cone(r.depart, r.direction, r.demi_angle, r.portee, r.filtre, sortie);
    }
  };
  for (const Sorte sorte : {Sorte::Disque, Sorte::KPlusProches, Sorte::Cone}) {
    INFO("sorte " << static_cast<int>(sorte));
    const std::vector<Resultat> attendu = exhaustif(sorte, monde, requete_usuelle);
    REQUIRE(attendu.size() >= 3);

    // Capacité tout juste suffisante, et déjà remplie d'anciens résultats.
    std::vector<Resultat> sortie(attendu.size(), ancien);
    sortie.shrink_to_fit();
    const Resultat* const adresse = sortie.data();
    const std::size_t capacite = sortie.capacity();
    interroger(sorte, requete_usuelle, sortie);
    CHECK(sortie == attendu);
    CHECK(sortie.data() == adresse);
    CHECK(sortie.capacity() == capacite);

    // Remplacé par rien : aucun élément n'est de la catégorie 2.
    Requete sans_reponse = requete_usuelle;
    sans_reponse.filtre.categories = 2U;
    interroger(sorte, sans_reponse, sortie);
    CHECK(sortie.empty());
    CHECK(sortie.data() == adresse);
    CHECK(sortie.capacity() == capacite);

    // Tableau trop petit : agrandi, l'ancien contenu disparaît.
    std::vector<Resultat> petite(1, ancien);
    interroger(sorte, requete_usuelle, petite);
    CHECK(petite == attendu);
  }
}
