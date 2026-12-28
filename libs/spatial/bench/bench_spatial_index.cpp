// SPDX-License-Identifier: MIT
// Coût de l'index spatial (tranche T0.8, interface B, C17), en nombre d'instructions. Monde commun
// aux trois cas : profil « grand », tore de 250 m, 50 000 éléments de rayon 0,25 m. Nombre fixe
// d'itérations, aucune horloge, préparation hors de la zone mesurée ; après la zone, les réponses
// sont comparées à une recherche exhaustive.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/random.hpp"
#include "alife/core/entity_id.hpp"
#include "alife/core/vector.hpp"
#include "alife/spatial/space.hpp"
#include "alife/spatial/spatial_index.hpp"
#include "measured_region.hpp"

namespace {

using alife::core::Aleatoire;
using alife::core::FluxAleatoire;
using alife::core::IdEntite;
using alife::core::NumeroPas;
using alife::core::Usage;
using alife::core::Vec2;
using alife::spatial::Element;
using alife::spatial::Espace;
using alife::spatial::Filtre;
using alife::spatial::Index;
using alife::spatial::Resultat;
using alife::spatial::Topologie;

constexpr std::uint64_t graine = 20261209;
constexpr float cote = 250.0F;
constexpr float rayon_element = 0.25F;
constexpr std::uint64_t nombre_elements = 50000;

std::vector<Element> cinquante_mille_elements() {
  FluxAleatoire flux = Aleatoire{graine}.flux_monde(Usage::Essai, NumeroPas{0});
  std::vector<Element> elements;
  elements.reserve(static_cast<std::size_t>(nombre_elements));
  for (std::uint64_t id = 1; id <= nombre_elements; ++id) {
    const float x = cote * flux.uniformef();
    const float y = cote * flux.uniformef();
    elements.push_back({IdEntite{id}, {x, y}, rayon_element, 1U});
  }
  return elements;
}

Index index_vide() {
  return Index{Espace{{cote, cote}, Topologie::Tore},
               {.portee_max = 20.0F, .rayon_max = rayon_element, .taille_cellule = 2.5F}};
}

/// Écart sur un axe du tore : contrat de Espace::ecart.
float ecart_formule(float depart, float arrivee) {
  const float d = arrivee - depart;
  if (d >= cote / 2.0F) {
    return d - cote;
  }
  return d < -cote / 2.0F ? d + cote : d;
}

Vec2<float> ecart_formule(Vec2<float> depart, Vec2<float> arrivee) {
  return {ecart_formule(depart.x, arrivee.x), ecart_formule(depart.y, arrivee.y)};
}

/// Nombre d'éléments à `rayon` ou moins du point, en les examinant tous.
std::size_t compter_disque(const std::vector<Element>& elements, Vec2<float> centre, float rayon) {
  return static_cast<std::size_t>(
      std::count_if(elements.begin(), elements.end(), [&](const Element& element) {
        return alife::core::norme(ecart_formule(centre, element.position)) <= rayon;
      }));
}

/// Distance du premier disque touché par ce regard, en les examinant tous : contrat de
/// Index::premier_impact.
std::optional<float> chercher_impact(const std::vector<Element>& elements, const Element& oeil,
                                     Vec2<float> direction, float portee) {
  const Vec2<float> u = alife::core::normalise(direction);
  std::optional<float> plus_proche;
  for (const Element& element : elements) {
    const Vec2<float> e = ecart_formule(oeil.position, element.position);
    const float b = alife::core::produit_scalaire(e, u);
    const float h = alife::core::produit_vectoriel(u, e);
    const float r = element.rayon;
    if (element.id != oeil.id && alife::core::norme(e) > r && b > 0.0F && std::abs(h) <= r) {
      const float t = std::max(0.0F, b - std::sqrt(r * r - h * h));
      if (t <= portee && (!plus_proche || t < *plus_proche)) {
        plus_proche = t;
      }
    }
  }
  return plus_proche;
}

}  // namespace

TEST_CASE("1000 disques de 5 m", "[spatial][index][C17]") {
  constexpr std::size_t disques = 1000;
  const std::vector<Element> elements = cinquante_mille_elements();
  Index index = index_vide();
  index.reconstruire(elements);
  std::vector<Resultat> voisins;
  voisins.reserve(1000);
  std::size_t trouves = 0;

  CACHEGRIND_START_INSTRUMENTATION;
  for (std::size_t i = 0; i < disques; ++i) {
    index.disque(elements[i].position, 5.0F, Filtre{}, voisins);
    trouves += voisins.size();
  }
  CACHEGRIND_STOP_INSTRUMENTATION;

  std::size_t attendus = 0;
  for (std::size_t i = 0; i < disques; ++i) {
    attendus += compter_disque(elements, elements[i].position, 5.0F);
  }
  CHECK(trouves == attendus);
}

TEST_CASE("10 reconstructions", "[spatial][index][C17]") {
  const std::vector<Element> elements = cinquante_mille_elements();
  Index index = index_vide();

  CACHEGRIND_START_INSTRUMENTATION;
  for (int i = 0; i < 10; ++i) {
    index.reconstruire(elements);
  }
  CACHEGRIND_STOP_INSTRUMENTATION;

  std::vector<Resultat> voisins;
  for (const Vec2<float> centre : {Vec2<float>{0.0F, 0.0F}, Vec2<float>{125.0F, 60.0F}}) {
    index.disque(centre, 20.0F, Filtre{}, voisins);
    CHECK(voisins.size() == compter_disque(elements, centre, 20.0F));
  }
}

TEST_CASE("10000 rayons de 20 m", "[spatial][index][C17]") {
  constexpr std::size_t rayons = 10000;
  constexpr std::size_t echantillon = 500;  // la recherche exhaustive est trop longue pour tous
  const std::vector<Element> elements = cinquante_mille_elements();
  Index index = index_vide();
  index.reconstruire(elements);
  FluxAleatoire flux = Aleatoire{graine}.flux_monde(Usage::Essai, NumeroPas{1});
  std::vector<Vec2<float>> directions;
  directions.reserve(rayons);
  while (directions.size() < rayons) {
    const float x = 2.0F * flux.uniformef() - 1.0F;
    const float y = 2.0F * flux.uniformef() - 1.0F;
    directions.push_back({x, y});
  }
  std::vector<std::optional<Resultat>> impacts(rayons);

  CACHEGRIND_START_INSTRUMENTATION;
  for (std::size_t i = 0; i < rayons; ++i) {
    impacts[i] =
        index.premier_impact(elements[i].position, directions[i], 20.0F, {.sauf = elements[i].id});
  }
  CACHEGRIND_STOP_INSTRUMENTATION;

  std::size_t differences = 0;
  std::size_t touches = 0;
  for (std::size_t i = 0; i < echantillon; ++i) {
    const auto attendu = chercher_impact(elements, elements[i], directions[i], 20.0F);
    const auto obtenu =
        impacts[i] ? std::optional<float>{impacts[i]->distance} : std::optional<float>{};
    differences += obtenu == attendu ? 0U : 1U;
    touches += attendu ? 1U : 0U;
  }
  CHECK(differences == 0);
  CHECK(touches > 0);
}
