// SPDX-License-Identifier: MIT
// Report de T0.4 (tranche T0.6, critère C18) : normalized() donne le vecteur nul quand le carré de
// la norme d'un vecteur fini déborde vers l'infini.
//
// Les composantes sont lues dans une variable volatile : MSVC ne peut pas évaluer le débordement à
// la compilation (avertissement C4756, déjà désactivé par vector.hpp).

#include <limits>
#include <type_traits>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include "alife/core/vector.hpp"
#include "test_helpers.hpp"

namespace {

using alife::core::squared_norm;
using alife::core::Vec2;
using alife::core::Vec3;
using alife::core::tests::hide_from_compiler;

/// Norme juste au-delà du seuil : 2e19 au carré dépasse 3,4e38 (float) ; 1,4e154 au carré dépasse
/// 1,8e308 (double).
template <class T>
T just_past_threshold() {
  if constexpr (std::is_same_v<T, float>) {
    return hide_from_compiler(2.0e19F);
  } else {
    return hide_from_compiler(1.4e154);
  }
}

/// Vérifie d'abord que le cas est bien celui du critère (le carré de la norme déborde), puis le
/// résultat, au sens de == (0 et -0 égaux, NaN différent de tout).
template <class Vector>
void check_zero(Vector v) {
  CAPTURE(v);
  CHECK(squared_norm(v) == std::numeric_limits<decltype(v.x)>::infinity());
  CHECK(normalized(v) == Vector{});
}

}  // namespace

// Passe dès la porte : le corps livré par T0.4 tient déjà le contrat précisé.
TEMPLATE_TEST_CASE("C18 aleatoire - report normalise", "[core][aleatoire][vecteur][C18]", float,
                   double) {
  using T = TestType;
  const T maximum = hide_from_compiler(std::numeric_limits<T>::max());
  const T threshold = just_past_threshold<T>();
  const T one{1};
  const T zero{0};

  SECTION("C18 toutes les composantes égales au plus grand nombre fini") {
    check_zero(Vec2<T>{maximum, maximum});
    check_zero(Vec3<T>{maximum, maximum, maximum});
  }

  SECTION("C18 une seule composante immense") {
    check_zero(Vec2<T>{maximum, zero});
    check_zero(Vec2<T>{one, maximum});
    check_zero(Vec3<T>{maximum, zero, zero});
    check_zero(Vec3<T>{zero, maximum, one});
    check_zero(Vec3<T>{one, one, maximum});
  }

  SECTION("C18 signes mêlés") {
    check_zero(Vec2<T>{-maximum, maximum});
    check_zero(Vec2<T>{-maximum, -maximum});
    check_zero(Vec3<T>{maximum, -maximum, maximum});
    check_zero(Vec3<T>{-maximum, -one, zero});
  }

  SECTION("C18 juste au-delà du seuil de débordement") {
    check_zero(Vec2<T>{threshold, zero});
    check_zero(Vec2<T>{zero, -threshold});
    check_zero(Vec3<T>{zero, zero, threshold});
    check_zero(Vec3<T>{threshold, -threshold, threshold});
  }
}
