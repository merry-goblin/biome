// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>

#include "alife/core/vecteur.hpp"

// Forme du monde dans le plan horizontal : côtés et topologie (tranche T0.8, ADR-0012, ADR-0046).
// Contrat complet : fiche de tranche « conception/07 Tranches/T0.8 - Index spatial et
// topologie.md », section 1.
//
// Longueurs en mètres, en float. Le plan est z = 0 (ADR-0021) : une position du monde (Vec3) passe
// par core::horizontal. Les formules, écrites dans les contrats ci-dessous, et l'ordre de leurs
// opérations sont fixés : l'index et les tests donnent les mêmes valeurs bit à bit.

namespace alife::spatial {

/// Tore : ce qui sort d'un côté rentre par l'autre, sans aucun bord. Murs : monde fermé.
enum class Topologie : std::uint8_t { Tore, Murs };

/// Le rectangle du monde, d'un coin en (0, 0) au coin opposé en taille(). Valeur légère, copiable,
/// jamais modifiée après sa construction : utilisable par plusieurs threads à la fois.
///
/// Un point est dans l'espace si, sur chaque axe, 0 <= x < côté en tore, et 0 <= x <= côté avec
/// des murs. Replier une position est à la charge de qui la déplace (voir replier).
class Espace {
 public:
  /// Lève std::invalid_argument si un côté n'est pas fini et strictement positif.
  Espace(core::Vec2<float> cotes, Topologie forme);

  /// Côtés du monde.
  [[nodiscard]] core::Vec2<float> taille() const noexcept;

  [[nodiscard]] Topologie topologie() const noexcept;

  /// Vrai si le point est dans l'espace (bornes ci-dessus). Faux pour un NaN ou un infini.
  [[nodiscard]] bool contient(core::Vec2<float> point) const noexcept;

  /// Tore : l'image du point qui est dans l'espace. Sur chaque axe, de côté L :
  ///   r = std::fmod(x, L) ; si r < 0, r = r + L ; si r >= L, r = 0 ; résultat r + 0.
  /// Le résultat n'est jamais L, ni -0 ; un point déjà dans l'espace garde sa valeur.
  /// Murs : le point, inchangé, même hors de l'espace (le rebond appartient à qui déplace).
  /// Lève std::invalid_argument si une coordonnée n'est pas finie.
  [[nodiscard]] core::Vec2<float> replier(core::Vec2<float> point) const;

  /// Vecteur qui mène de `depart` à `arrivee`, tous deux dans l'espace, par le plus court chemin.
  /// Sur chaque axe, d = arrivee - depart ; en tore, de côté L :
  ///   si d >= L / 2, d = d - L ; sinon, si d < -L / 2, d = d + L.
  /// Chaque composante est donc dans [-L / 2, L / 2) : à égale distance des deux côtés, le chemin
  /// choisi va toujours vers les coordonnées décroissantes. La distance est
  /// core::norme(ecart(a, b)), la même dans les deux sens au bit près.
  /// Si un point est hors de l'espace, résultat de ces formules, sans garantie.
  [[nodiscard]] core::Vec2<float> ecart(core::Vec2<float> depart,
                                        core::Vec2<float> arrivee) const noexcept;

 private:
  core::Vec2<float> taille_{};
  Topologie topologie_{};
};

}  // namespace alife::spatial
