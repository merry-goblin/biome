// SPDX-License-Identifier: MIT
// Propriétés des quatre requêtes (tranche T0.8) sur des mondes tirés au hasard dans le domaine de
// la fiche, section 1, « Invariants » : réponse égale à la recherche exhaustive (C7 à C10), ordre
// des éléments sans effet (C11), translation (C12), symétrie (C13). Comparaisons exactes, distances
// comprises. RapidCheck, graine fixe du projet, cent mondes par propriété.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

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
using alife::spatial::Filtre;
using alife::spatial::Index;
using alife::spatial::Resultat;
using alife::spatial::Topologie;

constexpr std::uint32_t elements_max = 300;
constexpr std::uint64_t requetes_par_monde = 50;

/// C7 à C10 : cent mondes, cinquante requêtes de cette sorte dans chacun.
void propriete_exhaustif(Sorte sorte) {
  const std::uint64_t graine = tirer_graine();
  const MondeTire tire = tirer_monde(graine, tirer_nombre(elements_max));
  const Index index = construire(tire.monde);
  for (std::uint64_t rang = 0; rang < requetes_par_monde; ++rang) {
    const Requete requete = tirer_requete(graine, rang, tire);
    exiger_egal(demander(sorte, index, requete), exhaustif(sorte, tire.monde, requete), tire.monde,
                requete);
  }
}

/// Mélange de Fisher-Yates.
template <class T>
void melanger(std::vector<T>& liste, Des& hasard) {
  for (std::size_t i = liste.size(); i > 1; --i) {
    std::swap(liste[i - 1], liste[hasard.entier(static_cast<std::uint32_t>(i))]);
  }
}

// --- Mondes de C12 : tout est multiple d'un pas 2^-e --------------------------------------------

/// Tore dont les côtés comptent un nombre entier de pas, au plus 2^23.
struct MondeEnPas {
  float pas{};
  std::uint32_t nx{};
  std::uint32_t ny{};
  MondeTire tire{};
};

Vec2<float> en_metres(const MondeEnPas& m, std::uint32_t ix, std::uint32_t iy) {
  return {static_cast<float>(ix) * m.pas, static_cast<float>(iy) * m.pas};
}

/// Point du monde ; une fois sur trois, à exactement un demi-côté de `repere`, en x, en y ou les
/// deux (côtés pairs).
Vec2<float> tirer_point_en_pas(Des& hasard, const MondeEnPas& m, Vec2<float> repere) {
  std::uint32_t ix = hasard.entier(m.nx);
  std::uint32_t iy = hasard.entier(m.ny);
  if (hasard.une_fois_sur(3)) {
    const std::uint32_t axes = 1U + hasard.entier(3);
    if ((axes & 1U) != 0U) {
      ix = (static_cast<std::uint32_t>(repere.x / m.pas) + m.nx / 2U) % m.nx;
    }
    if ((axes & 2U) != 0U) {
      iy = (static_cast<std::uint32_t>(repere.y / m.pas) + m.ny / 2U) % m.ny;
    }
  }
  return en_metres(m, ix, iy);
}

MondeEnPas tirer_monde_en_pas(std::uint64_t graine, std::uint32_t nombre) {
  Des hasard = des(graine, famille_monde, 0);
  MondeEnPas m;
  const std::uint32_t exposant = 2U + hasard.entier(20);  // pas de 1/4 m à 2^-21 m
  m.pas = 1.0F / static_cast<float>(1U << exposant);
  const std::uint32_t n_min = 4U << exposant;  // côté de 4 m
  const std::uint32_t n_max = std::min(260U << std::min(exposant, 20U), 1U << 23U);
  const auto tirer_cote = [&] {
    const std::uint32_t n =
        hasard.une_fois_sur(4) ? n_max : n_min + hasard.entier(n_max - n_min + 1U);
    return n - n % 2U;
  };
  m.nx = tirer_cote();
  m.ny = hasard.une_fois_sur(2) ? m.nx : tirer_cote();

  auto& monde = m.tire.monde;
  monde.cotes = en_metres(m, m.nx, m.ny);
  monde.forme = Topologie::Tore;
  const float petit = std::min(monde.cotes.x, monde.cotes.y);
  monde.reglages.rayon_max = hasard.entre(0.0F, petit / 5.0F);
  monde.reglages.portee_max =
      (petit / 2.0F - monde.reglages.rayon_max) * hasard.entre(0.0F, 0.9999F);
  monde.reglages.taille_cellule = hasard.entre(petit / 40.0F, 2.0F * petit);
  Vec2<float> precedent{};
  for (std::uint32_t rang = 0; rang < nombre; ++rang) {
    Des du_rang = des(graine, famille_test, rang);
    Element element = tirer_element(graine, rang, m.tire);
    element.position = tirer_point_en_pas(du_rang, m, precedent);
    precedent = element.position;
    monde.elements.push_back(element);
  }
  return m;
}

}  // namespace

// --- C7 à C10 : égal à l'exhaustif --------------------------------------------------------------

TEST_CASE("C7 T08 - disque egale la recherche exhaustive", "[spatial][index][C7]") {
  rc::prop("C7 disque", [] { propriete_exhaustif(Sorte::Disque); });
}

TEST_CASE("C8 T08 - k plus proches egale la recherche exhaustive", "[spatial][index][C8]") {
  rc::prop("C8 k_plus_proches", [] { propriete_exhaustif(Sorte::KPlusProches); });
}

TEST_CASE("C9 T08 - cone egale la recherche exhaustive", "[spatial][index][C9]") {
  rc::prop("C9 cone", [] { propriete_exhaustif(Sorte::Cone); });
}

TEST_CASE("C10 T08 - regard egale la recherche exhaustive", "[spatial][index][C10]") {
  rc::prop("C10 premier_impact", [] { propriete_exhaustif(Sorte::PremierImpact); });
}

// --- C11 : ordre des éléments -------------------------------------------------------------------

TEST_CASE("C11 T08 - ordre des elements sans effet", "[spatial][index][C11]") {
  rc::prop("C11 autre ordre, memes reponses, indice du bon element", [] {
    const std::uint64_t graine = tirer_graine();
    MondeTire tire = tirer_monde(graine, tirer_nombre(elements_max));
    Des hasard = des(graine, famille_test, 0);

    // Identifiants tous différents, sans lien avec le rang.
    std::vector<std::uint32_t> rangs(tire.monde.elements.size());
    for (std::uint32_t i = 0; i < rangs.size(); ++i) {
      rangs[i] = i;
    }
    melanger(rangs, hasard);
    for (std::size_t i = 0; i < rangs.size(); ++i) {
      tire.monde.elements[i].id = IdEntite{rangs[i] + 1U};
    }

    // Même monde, dans un autre ordre : l'élément de rang i y est celui de rang rangs[i].
    melanger(rangs, hasard);
    Monde autre = tire.monde;
    for (std::size_t i = 0; i < rangs.size(); ++i) {
      autre.elements[i] = tire.monde.elements[rangs[i]];
    }
    const Index index = construire(autre);
    for (std::uint64_t rang = 0; rang < 8; ++rang) {
      const Requete requete = tirer_requete(graine, rang, tire);
      for (const Sorte sorte : toutes_les_sortes) {
        std::vector<Resultat> obtenu = demander(sorte, index, requete);
        for (Resultat& resultat : obtenu) {
          RC_ASSERT(resultat.indice < rangs.size());
          resultat.indice = rangs[resultat.indice];
        }
        exiger_egal(obtenu, exhaustif(sorte, tire.monde, requete), tire.monde, requete);
      }
    }
  });
}

// --- C12 : translation --------------------------------------------------------------------------

TEST_CASE("C12 T08 - translation sans effet sur un tore", "[spatial][index][C12]") {
  rc::prop("C12 positions multiples d un pas, tout le monde translate", [] {
    const std::uint64_t graine = tirer_graine();
    const MondeEnPas m = tirer_monde_en_pas(graine, tirer_nombre(100));
    const Monde& monde = m.tire.monde;
    const Espace espace{monde.cotes, monde.forme};
    Des hasard = des(graine, famille_test, elements_max);

    // Translation de moins d'un côté, dans un sens ou dans l'autre.
    Vec2<float> t = en_metres(m, hasard.entier(m.nx), hasard.entier(m.ny));
    if (hasard.une_fois_sur(2)) {
      t = -t;
    }
    Monde translate = monde;
    for (Element& element : translate.elements) {
      element.position = espace.replier(element.position + t);
    }
    const Index avant = construire(monde);
    const Index apres = construire(translate);

    for (std::uint64_t rang = 0; rang < 8; ++rang) {
      Requete requete = tirer_requete(graine, rang, m.tire);
      const Vec2<float> repere =
          monde.elements.empty()
              ? Vec2<float>{}
              : monde.elements[hasard.entier(static_cast<std::uint32_t>(monde.elements.size()))]
                    .position;
      requete.depart = hasard.une_fois_sur(4) ? repere : tirer_point_en_pas(hasard, m, repere);
      Requete translatee = requete;
      translatee.depart = requete.depart + t;  // replié par l'index

      const Vec2<float> ecart = espace.ecart(requete.depart, repere);
      const Vec2<float> ecart_translate =
          espace.ecart(espace.replier(translatee.depart), espace.replier(repere + t));
      RC_LOG() << "translation " << texte(t) << ", ecart " << texte(ecart) << ", translate "
               << texte(ecart_translate) << '\n';
      RC_ASSERT(memes_bits(ecart, ecart_formule(requete.depart, repere, monde.cotes, monde.forme)));
      RC_ASSERT(memes_bits(ecart_translate, ecart));
      for (const Sorte sorte : toutes_les_sortes) {
        const std::vector<Resultat> attendu = exhaustif(sorte, monde, requete);
        exiger_egal(demander(sorte, avant, requete), attendu, monde, requete);
        exiger_egal(demander(sorte, apres, translatee), attendu, translate, translatee);
      }
    }
  });
}

// --- C13 : symétrie -----------------------------------------------------------------------------

TEST_CASE("C13 T08 - disque symetrique entre deux elements", "[spatial][index][C13]") {
  rc::prop("C13 si i trouve j alors j trouve i a la meme distance", [] {
    const std::uint64_t graine = tirer_graine();
    MondeTire tire = tirer_monde(graine, tirer_nombre(80));
    std::vector<Element>& elements = tire.monde.elements;
    for (Element& element : elements) {
      element.categories = 1U;
    }
    const Index index = construire(tire.monde);
    const float rayon = tirer_requete(graine, 0, tire).rayon;

    // distances[i * n + j] : distance de j vue de i ; -1 si i ne trouve pas j.
    const std::size_t n = elements.size();
    std::vector<float> distances(n * n, -1.0F);
    std::vector<Resultat> voisins;
    for (std::size_t i = 0; i < n; ++i) {
      index.disque(elements[i].position, rayon, Filtre{}, voisins);
      for (const Resultat& voisin : voisins) {
        RC_ASSERT(voisin.indice < n);
        distances[i * n + voisin.indice] = voisin.distance;
      }
    }
    RC_LOG() << texte(tire.monde) << "rayon " << texte(rayon) << '\n';
    for (std::size_t i = 0; i < n; ++i) {
      // Chacun se trouve lui-même : le contrôle qui suit porte donc sur de vraies réponses.
      RC_ASSERT(distances[i * n + i] == 0.0F);
      for (std::size_t j = 0; j < i; ++j) {
        RC_ASSERT(distances[i * n + j] == distances[j * n + i]);
      }
    }
  });
}
