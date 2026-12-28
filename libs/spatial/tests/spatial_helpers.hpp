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

using core::IdEntite;
using core::Vec2;

inline constexpr float infini = std::numeric_limits<float>::infinity();
inline constexpr float pas_un_nombre = std::numeric_limits<float>::quiet_NaN();
inline constexpr float pi = std::numbers::pi_v<float>;

/// Le float juste au-dessus, le float juste au-dessous.
inline float juste_au_dessus(float x) {
  return std::nextafter(x, infini);
}
inline float juste_sous(float x) {
  return std::nextafter(x, -infini);
}

/// Copie lue dans une variable volatile : le compilateur ne peut pas calculer son cosinus d'avance,
/// avec un arrondi qui serait différent.
inline float inconnu_du_compilateur(float valeur) {
  volatile float copie = valeur;
  return copie;
}

/// Mêmes bits : distingue 0 de -0, ce que == ne fait pas.
inline bool memes_bits(float a, float b) {
  return std::bit_cast<std::uint32_t>(a) == std::bit_cast<std::uint32_t>(b);
}
inline bool memes_bits(Vec2<float> a, Vec2<float> b) {
  return memes_bits(a.x, b.x) && memes_bits(a.y, b.y);
}

// --- Affichage ----------------------------------------------------------------------------------

inline std::string texte(float nombre) {
  std::ostringstream flux;
  flux.precision(std::numeric_limits<float>::max_digits10);
  flux << nombre;
  return flux.str();
}

inline std::string texte(Vec2<float> v) {
  return "(" + texte(v.x) + " ; " + texte(v.y) + ")";
}

inline std::string texte(const Resultat& r) {
  return std::to_string(r.id.valeur) + " a " + texte(r.distance) + " m (indice " +
         std::to_string(r.indice) + ")";
}

inline std::string texte(const std::vector<Resultat>& resultats) {
  std::string liste = std::to_string(resultats.size()) + " :";
  for (std::size_t i = 0; i < resultats.size() && i < 12; ++i) {
    liste += " [" + texte(resultats[i]) + "]";
  }
  return liste;
}

// --- Monde et requête ---------------------------------------------------------------------------

/// Tout ce qu'il faut pour construire un index, et pour s'en passer.
struct Monde {
  Vec2<float> cotes{};
  Topologie forme{};
  ReglagesIndex reglages{};
  std::vector<Element> elements{};
};

inline Index construire(const Monde& monde) {
  Index index{Espace{monde.cotes, monde.forme}, monde.reglages};
  index.reconstruire(monde.elements);
  return index;
}

enum class Sorte { Disque, KPlusProches, Cone, PremierImpact };

inline constexpr Sorte toutes_les_sortes[] = {Sorte::Disque, Sorte::KPlusProches, Sorte::Cone,
                                              Sorte::PremierImpact};

/// Paramètres des quatre requêtes à la fois : chacune prend les siens.
struct Requete {
  Vec2<float> depart{};
  float rayon{};                      ///< disque
  std::size_t k{};                    ///< k_plus_proches
  Vec2<float> direction{1.0F, 0.0F};  ///< cone, premier_impact
  float demi_angle{};                 ///< cone
  float portee{};                     ///< cone, premier_impact
  Filtre filtre{};
};

/// Interroge l'index ; un regard rend une liste de zéro ou un résultat.
inline std::vector<Resultat> demander(Sorte sorte, const Index& index, const Requete& r) {
  std::vector<Resultat> sortie;
  switch (sorte) {
    case Sorte::Disque:
      index.disque(r.depart, r.rayon, r.filtre, sortie);
      break;
    case Sorte::KPlusProches:
      index.k_plus_proches(r.depart, r.k, r.filtre, sortie);
      break;
    case Sorte::Cone:
      index.cone(r.depart, r.direction, r.demi_angle, r.portee, r.filtre, sortie);
      break;
    case Sorte::PremierImpact:
      if (const auto impact = index.premier_impact(r.depart, r.direction, r.portee, r.filtre)) {
        sortie.push_back(*impact);
      }
      break;
  }
  return sortie;
}

// --- Recherche exhaustive, d'après les contrats -------------------------------------------------

/// Contrat de Espace::replier, sur un axe d'un tore.
inline float replier_formule(float x, float cote) {
  float r = std::fmod(x, cote);
  if (r < 0.0F) {
    r = r + cote;
  }
  if (r >= cote) {
    r = 0.0F;
  }
  return r + 0.0F;
}

inline Vec2<float> replier_formule(Vec2<float> point, Vec2<float> cotes, Topologie forme) {
  if (forme == Topologie::Murs) {
    return point;
  }
  return {replier_formule(point.x, cotes.x), replier_formule(point.y, cotes.y)};
}

/// Contrat de Espace::ecart, sur un axe d'un tore.
inline float ecart_formule(float depart, float arrivee, float cote) {
  float d = arrivee - depart;
  if (d >= cote / 2.0F) {
    d = d - cote;
  } else if (d < -cote / 2.0F) {
    d = d + cote;
  }
  return d;
}

inline Vec2<float> ecart_formule(Vec2<float> depart, Vec2<float> arrivee, Vec2<float> cotes,
                                 Topologie forme) {
  if (forme == Topologie::Murs) {
    return {arrivee.x - depart.x, arrivee.y - depart.y};
  }
  return {ecart_formule(depart.x, arrivee.x, cotes.x), ecart_formule(depart.y, arrivee.y, cotes.y)};
}

/// Verdict d'une requête sur un élément : la distance à rendre, ou rien. `e` : écart du départ
/// replié à l'élément ; `u` : direction normalisée.
inline std::optional<float> verdict(Sorte sorte, const Requete& r, Vec2<float> e, Vec2<float> u,
                                    float rayon_element) {
  const float d = core::norme(e);
  switch (sorte) {
    case Sorte::Disque:
      return d <= r.rayon ? std::optional<float>{d} : std::nullopt;
    case Sorte::KPlusProches:
      return d;
    case Sorte::Cone: {
      const bool dans_l_angle =
          r.demi_angle >= pi || core::produit_scalaire(e, u) >= std::cos(r.demi_angle) * d;
      return d <= r.portee && dans_l_angle ? std::optional<float>{d} : std::nullopt;
    }
    case Sorte::PremierImpact: {
      const float b = core::produit_scalaire(e, u);
      const float h = core::produit_vectoriel(u, e);
      if (!(d > rayon_element) || !(b > 0.0F) || !(std::abs(h) <= rayon_element)) {
        return std::nullopt;
      }
      const float t = std::max(0.0F, b - std::sqrt(rayon_element * rayon_element - h * h));
      return t <= r.portee ? std::optional<float>{t} : std::nullopt;
    }
  }
  return std::nullopt;
}

/// Réponse attendue : examine tous les éléments un par un, puis trie par distance, identifiant,
/// indice.
inline std::vector<Resultat> exhaustif(Sorte sorte, const Monde& monde, const Requete& r) {
  const Vec2<float> depart = replier_formule(r.depart, monde.cotes, monde.forme);
  const Vec2<float> u = core::normalise(r.direction);
  std::vector<Resultat> trouves;
  std::uint32_t indice = 0;
  for (const Element& element : monde.elements) {
    if ((element.categories & r.filtre.categories) != 0U && element.id != r.filtre.sauf) {
      const Vec2<float> e = ecart_formule(depart, element.position, monde.cotes, monde.forme);
      if (const auto distance = verdict(sorte, r, e, u, element.rayon)) {
        trouves.push_back({element.id, *distance, indice});
      }
    }
    ++indice;
  }
  std::sort(trouves.begin(), trouves.end(), [](const Resultat& a, const Resultat& b) {
    return std::tie(a.distance, a.id, a.indice) < std::tie(b.distance, b.id, b.indice);
  });
  const std::size_t garder = sorte == Sorte::PremierImpact  ? 1
                             : sorte == Sorte::KPlusProches ? r.k
                                                            : trouves.size();
  if (trouves.size() > garder) {
    trouves.resize(garder);
  }
  return trouves;
}

// --- Tirages ------------------------------------------------------------------------------------

/// Suite de nombres d'un monde, tirée d'un flux de core.
class Des {
 public:
  explicit Des(core::FluxAleatoire flux) : flux_{std::move(flux)} {}

  /// Vrai une fois sur n.
  bool une_fois_sur(std::uint32_t n) { return flux_.entier(n) == 0U; }

  /// Entier de 0 à n - 1.
  std::uint32_t entier(std::uint32_t n) { return flux_.entier(n); }

  /// Nombre de [bas, haut], chaque borne une fois sur seize.
  float entre(float bas, float haut) {
    const std::uint32_t choix = flux_.entier(16);
    const float u = flux_.uniformef();
    if (choix < 2U) {
      return choix == 0U ? bas : haut;
    }
    return bas + (haut - bas) * u;
  }

 private:
  core::FluxAleatoire flux_;
};

/// Dés d'un monde pour le tirage de ce rang : un rang par élément, par requête, etc.
inline Des des(std::uint64_t graine, std::uint64_t famille, std::uint64_t rang) {
  return Des{core::Aleatoire{graine}.flux(IdEntite{famille + 1U}, core::Usage::Essai,
                                          core::NumeroPas{rang})};
}

inline constexpr std::uint64_t famille_monde = 0;
inline constexpr std::uint64_t famille_element = 1;
inline constexpr std::uint64_t famille_requete = 2;
inline constexpr std::uint64_t famille_test = 3;

/// Grille des mondes « sur grille » : elle crée des distances égales et des contacts exacts.
inline constexpr float maille = 0.25F;
inline float sur_grille(float x) {
  return std::floor(x / maille) * maille;
}

struct MondeTire {
  Monde monde{};
  bool grille{};
};

/// Position d'un point du monde, bords compris avec des murs.
inline Vec2<float> tirer_position(Des& hasard, const MondeTire& m) {
  const auto coordonnee = [&](float cote) {
    const float x = m.grille ? sur_grille(hasard.entre(0.0F, cote)) : hasard.entre(0.0F, cote);
    return m.monde.forme == Topologie::Tore && x >= cote ? 0.0F : x;
  };
  const float x = coordonnee(m.monde.cotes.x);
  const float y = coordonnee(m.monde.cotes.y);
  return {x, y};
}

inline Element tirer_element(std::uint64_t graine, std::uint32_t rang, const MondeTire& m) {
  Des hasard = des(graine, famille_element, rang);
  Element element;
  element.id = IdEntite{std::uint64_t{hasard.entier(rang + 1U)} + 1U};
  element.position = tirer_position(hasard, m);
  const float rayon_max = m.monde.reglages.rayon_max;
  const float rayon = hasard.une_fois_sur(2) ? rayon_max : hasard.entre(0.0F, rayon_max);
  element.rayon = m.grille ? sur_grille(rayon) : rayon;
  element.categories = hasard.une_fois_sur(16) ? 0U : 1U << hasard.entier(4);
  if (hasard.une_fois_sur(4)) {
    element.categories |= 1U << hasard.entier(4);
  }
  return element;
}

/// Monde du domaine de la fiche : côtés de 4 à 260 m, tore ou murs, un tiers des mondes sur la
/// grille ; identifiants avec répétitions.
inline MondeTire tirer_monde(std::uint64_t graine, std::uint32_t nombre) {
  Des hasard = des(graine, famille_monde, 0);
  MondeTire m;
  m.grille = hasard.une_fois_sur(3);
  const float cote_max = hasard.une_fois_sur(2) ? 16.0F : 260.0F;
  const float cx = hasard.entre(4.0F, cote_max);
  const float cy = hasard.une_fois_sur(2) ? cx : hasard.entre(4.0F, cote_max);
  m.monde.cotes = m.grille ? Vec2<float>{sur_grille(cx), sur_grille(cy)} : Vec2<float>{cx, cy};
  m.monde.forme = hasard.une_fois_sur(2) ? Topologie::Tore : Topologie::Murs;
  const float petit = std::min(m.monde.cotes.x, m.monde.cotes.y);
  ReglagesIndex& reglages = m.monde.reglages;
  reglages.rayon_max = hasard.entre(0.0F, petit / 5.0F);
  if (m.grille) {
    reglages.rayon_max = sur_grille(reglages.rayon_max);
  }
  // Limite d'ADR-0046 en tore ; aucune avec des murs.
  const float limite =
      m.monde.forme == Topologie::Tore ? petit / 2.0F - reglages.rayon_max : 1.5F * petit;
  reglages.portee_max = limite * hasard.entre(0.0F, 0.9999F);
  reglages.taille_cellule = hasard.entre(petit / 40.0F, 2.0F * petit);
  m.monde.elements.reserve(nombre);
  for (std::uint32_t rang = 0; rang < nombre; ++rang) {
    m.monde.elements.push_back(tirer_element(graine, rang, m));
  }
  return m;
}

/// Requête du domaine de la fiche. Un quart des départs sur un élément ; un huitième hors du monde.
/// Une fois sur quatre, la limite de distance est exactement la distance d'un élément : c'est là
/// qu'un voisin peut se perdre.
inline Requete tirer_requete(std::uint64_t graine, std::uint64_t rang, const MondeTire& m) {
  Des hasard = des(graine, famille_requete, rang);
  const Monde& monde = m.monde;
  const auto nombre = static_cast<std::uint32_t>(monde.elements.size());
  const auto un_element = [&]() -> const Element& { return monde.elements[hasard.entier(nombre)]; };
  const float petit = std::min(monde.cotes.x, monde.cotes.y);
  const auto arrondir = [&](float x) { return m.grille ? sur_grille(x) : x; };

  Requete r;
  r.depart = tirer_position(hasard, m);
  if (nombre > 0U && hasard.une_fois_sur(4)) {
    r.depart = un_element().position;
  } else if (hasard.une_fois_sur(6)) {
    r.depart = r.depart + monde.cotes * static_cast<float>(hasard.entier(4)) - monde.cotes;
  }

  Vec2<float> vise{};
  if (nombre > 0U) {
    vise = ecart_formule(replier_formule(r.depart, monde.cotes, monde.forme), un_element().position,
                         monde.cotes, monde.forme);
  }
  const bool a_la_limite = nombre > 0U && hasard.une_fois_sur(4);
  r.rayon = a_la_limite ? core::norme(vise) : arrondir(hasard.entre(0.0F, 1.5F * petit));
  r.portee = a_la_limite ? std::min(core::norme(vise), monde.reglages.portee_max)
                         : arrondir(hasard.entre(0.0F, monde.reglages.portee_max));
  r.k = hasard.une_fois_sur(2) ? hasard.entier(4) : hasard.entier(nombre + 3U);

  constexpr Vec2<float> axes[] = {{1.0F, 0.0F}, {-1.0F, 0.0F}, {0.0F, 1.0F}, {0.0F, -1.0F}};
  const std::uint32_t choix = hasard.entier(4);
  const float longueur = 0.01F + hasard.entre(0.0F, 10.0F);
  r.direction = {hasard.entre(-1.0F, 1.0F) * longueur, hasard.entre(-1.0F, 1.0F) * longueur};
  if (choix == 0U && core::norme(vise) > 0.001F) {
    r.direction = vise;
  } else if (choix == 1U || core::norme(r.direction) < 0.001F) {
    r.direction = axes[hasard.entier(4)] * longueur;
  }

  constexpr float angles[] = {0.0F, pi / 2.0F, pi};
  r.demi_angle =
      hasard.une_fois_sur(3) ? angles[hasard.entier(3)] : std::min(pi, hasard.entre(0.0F, pi));

  if (hasard.une_fois_sur(2)) {
    r.filtre.categories = 1U + hasard.entier(15);
  }
  if (nombre > 0U && hasard.une_fois_sur(4)) {
    r.filtre.sauf = un_element().id;
  }
  return r;
}

/// Graine d'un monde : jamais réduite par RapidCheck (une autre graine est un autre monde).
inline std::uint64_t tirer_graine() {
  return *rc::gen::noShrink(rc::gen::resize(100, rc::gen::arbitrary<std::uint64_t>()))
              .as("graine du monde");
}

/// Nombre d'éléments, de 0 à `maximum` ; de 0 à 5 une fois sur trois.
inline std::uint32_t tirer_nombre(std::uint32_t maximum) {
  return *rc::gen::resize(100, rc::gen::weightedOneOf<std::uint32_t>(
                                   {{1, rc::gen::inRange<std::uint32_t>(0, 6)},
                                    {2, rc::gen::inRange<std::uint32_t>(0, maximum + 1U)}}))
              .as("nombre d'elements");
}

// --- Journal d'un échec -------------------------------------------------------------------------

inline std::string texte(const Monde& monde) {
  std::string t = (monde.forme == Topologie::Tore ? "tore " : "murs ") + texte(monde.cotes) +
                  ", portee_max " + texte(monde.reglages.portee_max) + ", rayon_max " +
                  texte(monde.reglages.rayon_max) + ", taille_cellule " +
                  texte(monde.reglages.taille_cellule) + "\n";
  for (std::size_t i = 0; i < monde.elements.size() && i < 12; ++i) {
    const Element& e = monde.elements[i];
    t += "  element " + std::to_string(i) + " : id " + std::to_string(e.id.valeur) + " en " +
         texte(e.position) + ", rayon " + texte(e.rayon) + ", categories " +
         std::to_string(e.categories) + "\n";
  }
  return t;
}

inline std::string texte(const Requete& r) {
  return "depart " + texte(r.depart) + ", rayon " + texte(r.rayon) + ", k " + std::to_string(r.k) +
         ", direction " + texte(r.direction) + ", demi_angle " + texte(r.demi_angle) + ", portee " +
         texte(r.portee) + ", categories " + std::to_string(r.filtre.categories) + ", sauf " +
         std::to_string(r.filtre.sauf.valeur);
}

/// Échec de la propriété, avec tout ce qu'il faut pour refaire le cas, si les listes diffèrent.
inline void exiger_egal(const std::vector<Resultat>& obtenu, const std::vector<Resultat>& attendu,
                        const Monde& monde, const Requete& requete) {
  if (obtenu != attendu) {
    RC_LOG() << texte(monde) << texte(requete) << "\nobtenu " << texte(obtenu) << "\nattendu "
             << texte(attendu) << '\n';
    RC_FAIL("resultat different de la recherche exhaustive");
  }
}

}  // namespace alife::spatial::tests

// --- Affichage par Catch2 -----------------------------------------------------------------------

namespace Catch {

template <>
struct StringMaker<alife::spatial::Resultat> {
  static std::string convert(const alife::spatial::Resultat& r) {
    return alife::spatial::tests::texte(r);
  }
};

template <>
struct StringMaker<alife::core::Vec2<float>> {
  static std::string convert(const alife::core::Vec2<float>& v) {
    return alife::spatial::tests::texte(v);
  }
};

}  // namespace Catch
