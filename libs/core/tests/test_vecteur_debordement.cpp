// SPDX-License-Identifier: MIT
// Report de T0.4 (tranche T0.6, critère C18) : normalise() donne le vecteur nul quand le carré de
// la norme d'un vecteur fini déborde vers l'infini.
//
// Les composantes sont lues dans une variable volatile : MSVC ne peut pas évaluer le débordement à
// la compilation (avertissement C4756, déjà désactivé par vecteur.hpp).

#include <limits>
#include <type_traits>

#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include "alife/core/vecteur.hpp"
#include "outils_tests.hpp"

namespace {

using alife::core::norme_carree;
using alife::core::Vec2;
using alife::core::Vec3;
using alife::core::tests::inconnu_du_compilateur;

/// Norme juste au-delà du seuil : 2e19 au carré dépasse 3,4e38 (float) ; 1,4e154 au carré dépasse
/// 1,8e308 (double).
template <class T>
T juste_au_dela_du_seuil() {
  if constexpr (std::is_same_v<T, float>) {
    return inconnu_du_compilateur(2.0e19F);
  } else {
    return inconnu_du_compilateur(1.4e154);
  }
}

/// Vérifie d'abord que le cas est bien celui du critère (le carré de la norme déborde), puis le
/// résultat, au sens de == (0 et -0 égaux, NaN différent de tout).
template <class Vecteur>
void verifier_nul(Vecteur v) {
  CAPTURE(v);
  CHECK(norme_carree(v) == std::numeric_limits<decltype(v.x)>::infinity());
  CHECK(normalise(v) == Vecteur{});
}

}  // namespace

// Passe dès la porte : le corps livré par T0.4 tient déjà le contrat précisé.
TEMPLATE_TEST_CASE("C18 aleatoire - report normalise", "[core][aleatoire][vecteur][C18]", float,
                   double) {
  using T = TestType;
  const T maximum = inconnu_du_compilateur(std::numeric_limits<T>::max());
  const T seuil = juste_au_dela_du_seuil<T>();
  const T un{1};
  const T zero{0};

  SECTION("C18 toutes les composantes égales au plus grand nombre fini") {
    verifier_nul(Vec2<T>{maximum, maximum});
    verifier_nul(Vec3<T>{maximum, maximum, maximum});
  }

  SECTION("C18 une seule composante immense") {
    verifier_nul(Vec2<T>{maximum, zero});
    verifier_nul(Vec2<T>{un, maximum});
    verifier_nul(Vec3<T>{maximum, zero, zero});
    verifier_nul(Vec3<T>{zero, maximum, un});
    verifier_nul(Vec3<T>{un, un, maximum});
  }

  SECTION("C18 signes mêlés") {
    verifier_nul(Vec2<T>{-maximum, maximum});
    verifier_nul(Vec2<T>{-maximum, -maximum});
    verifier_nul(Vec3<T>{maximum, -maximum, maximum});
    verifier_nul(Vec3<T>{-maximum, -un, zero});
  }

  SECTION("C18 juste au-delà du seuil de débordement") {
    verifier_nul(Vec2<T>{seuil, zero});
    verifier_nul(Vec2<T>{zero, -seuil});
    verifier_nul(Vec3<T>{zero, zero, seuil});
    verifier_nul(Vec3<T>{seuil, -seuil, seuil});
  }
}
