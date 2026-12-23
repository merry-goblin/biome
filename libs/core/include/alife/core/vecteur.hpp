// SPDX-License-Identifier: MIT
#pragma once

#include <cmath>
#include <type_traits>

// MSVC : avertissement C4756 (« overflow in constant arithmetic ») désactivé. En Release,
// l'optimiseur évalue à la compilation des appels aux composantes immenses (tests C3, « jamais de
// NaN pour une entrée finie ») : le carré de la norme, en 2D comme en 3D, y déborde vers l'infini,
// comme le veut le contrat (résultat des formules hors du domaine). Avec /WX, l'avertissement
// devient l'erreur C2220. C4756 est un avertissement de génération de code : son état compte dans
// la fonction appelante, où le calcul est déplié, et non à l'endroit de la formule. La
// désactivation n'est donc pas refermée par un pop en fin d'en-tête ; elle vaut pour le reste de
// chaque unité de compilation qui inclut cet en-tête.
#if defined(_MSC_VER)
#pragma warning(disable : 4756)
#endif

// Vecteurs du plan et de l'espace (tranche T0.4). Contrat complet : fiche de tranche
// « conception/07 Tranches/T0.4 - Géométrie, unités, identifiants.md », section 1.
//
// Convention d'axes (ADR-0021) : Z vers le haut, le sol est le plan XY. Le repère est direct :
// produit_vectoriel({1, 0, 0}, {0, 1, 0}) = {0, 0, 1}. Un angle positif, en radians, tourne de
// l'axe X vers l'axe Y (sens trigonométrique vu d'au-dessus).
//
// T vaut float ou double. Formules et ordre des opérations sont fixés (déterminisme, ADR-0025) :
// chaque résultat est égal, bit à bit, à la formule écrite dans son contrat, évaluée en T de
// gauche à droite, sans contraction FMA ; std::sqrt, std::cos et std::sin sont pris en T.
//
// Domaine des propriétés de précision (fiche, section 1, « Invariants ») : coordonnées nulles ou
// de valeur absolue comprise entre 1e-3 et 1e3, angles dans [-pi, pi]. Hors de ce domaine
// (infinis, NaN, dépassements de capacité), le résultat est celui des formules, sans autre
// garantie.
//
// Les corps sont regroupés en fin de fichier, après les déclarations et leurs contrats.

namespace alife::core {

/// Vecteur du plan horizontal. Composantes en unités SI (mètres pour une position).
template <class T>
struct Vec2 {
  static_assert(std::is_same_v<T, float> || std::is_same_v<T, double>, "T : float ou double");

  T x{};
  T y{};

  /// Égalité exacte, composante par composante (0 et -0 égaux, NaN différent de tout).
  friend constexpr bool operator==(const Vec2&, const Vec2&) = default;
};

/// Vecteur de l'espace, z vers le haut. Composantes en unités SI (mètres pour une position).
template <class T>
struct Vec3 {
  static_assert(std::is_same_v<T, float> || std::is_same_v<T, double>, "T : float ou double");

  T x{};
  T y{};
  T z{};

  /// Égalité exacte, composante par composante (0 et -0 égaux, NaN différent de tout).
  friend constexpr bool operator==(const Vec3&, const Vec3&) = default;
};

// --- Arithmétique, composante par composante ----------------------------------------------------
// a + b = {a.x + b.x, ...} ; a - b = {a.x - b.x, ...} ; -v = {-v.x, ...} ;
// v * s = {v.x * s, ...} ; s * v = {s * v.x, ...} ; v / s = {v.x / s, ...} (une division par
// composante, jamais une multiplication par 1 / s). a += b équivaut à a = a + b ; de même pour
// -=, *= et /=. Le scalaire s est de type T et ne sert pas à déduire T : il est converti comme
// un argument ordinaire. Aucune opération entre Vec2 et Vec3, ni entre précisions différentes.

template <class T>
constexpr Vec2<T> operator+(Vec2<T> a, Vec2<T> b) noexcept;
template <class T>
constexpr Vec2<T> operator-(Vec2<T> a, Vec2<T> b) noexcept;
template <class T>
constexpr Vec2<T> operator-(Vec2<T> v) noexcept;
template <class T>
constexpr Vec2<T> operator*(Vec2<T> v, std::type_identity_t<T> s) noexcept;
template <class T>
constexpr Vec2<T> operator*(std::type_identity_t<T> s, Vec2<T> v) noexcept;
template <class T>
constexpr Vec2<T> operator/(Vec2<T> v, std::type_identity_t<T> s) noexcept;
template <class T>
constexpr Vec2<T>& operator+=(Vec2<T>& a, Vec2<T> b) noexcept;
template <class T>
constexpr Vec2<T>& operator-=(Vec2<T>& a, Vec2<T> b) noexcept;
template <class T>
constexpr Vec2<T>& operator*=(Vec2<T>& v, std::type_identity_t<T> s) noexcept;
template <class T>
constexpr Vec2<T>& operator/=(Vec2<T>& v, std::type_identity_t<T> s) noexcept;

template <class T>
constexpr Vec3<T> operator+(Vec3<T> a, Vec3<T> b) noexcept;
template <class T>
constexpr Vec3<T> operator-(Vec3<T> a, Vec3<T> b) noexcept;
template <class T>
constexpr Vec3<T> operator-(Vec3<T> v) noexcept;
template <class T>
constexpr Vec3<T> operator*(Vec3<T> v, std::type_identity_t<T> s) noexcept;
template <class T>
constexpr Vec3<T> operator*(std::type_identity_t<T> s, Vec3<T> v) noexcept;
template <class T>
constexpr Vec3<T> operator/(Vec3<T> v, std::type_identity_t<T> s) noexcept;
template <class T>
constexpr Vec3<T>& operator+=(Vec3<T>& a, Vec3<T> b) noexcept;
template <class T>
constexpr Vec3<T>& operator-=(Vec3<T>& a, Vec3<T> b) noexcept;
template <class T>
constexpr Vec3<T>& operator*=(Vec3<T>& v, std::type_identity_t<T> s) noexcept;
template <class T>
constexpr Vec3<T>& operator/=(Vec3<T>& v, std::type_identity_t<T> s) noexcept;

// --- Produits, normes, distances ----------------------------------------------------------------

/// a.x * b.x + a.y * b.y.
template <class T>
constexpr T produit_scalaire(Vec2<T> a, Vec2<T> b) noexcept;

/// (a.x * b.x + a.y * b.y) + a.z * b.z.
template <class T>
constexpr T produit_scalaire(Vec3<T> a, Vec3<T> b) noexcept;

/// Composante z du produit vectoriel des deux vecteurs placés à z = 0 : a.x * b.y - a.y * b.x.
template <class T>
constexpr T produit_vectoriel(Vec2<T> a, Vec2<T> b) noexcept;

/// {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x} (repère direct).
template <class T>
constexpr Vec3<T> produit_vectoriel(Vec3<T> a, Vec3<T> b) noexcept;

/// produit_scalaire(v, v).
template <class T>
constexpr T norme_carree(Vec2<T> v) noexcept;
template <class T>
constexpr T norme_carree(Vec3<T> v) noexcept;

/// std::sqrt(norme_carree(v)).
template <class T>
T norme(Vec2<T> v) noexcept;
template <class T>
T norme(Vec3<T> v) noexcept;

/// norme_carree(a - b).
template <class T>
constexpr T distance_carree(Vec2<T> a, Vec2<T> b) noexcept;
template <class T>
constexpr T distance_carree(Vec3<T> a, Vec3<T> b) noexcept;

/// norme(a - b). Symétrique au bit près : distance(a, b) == distance(b, a).
template <class T>
T distance(Vec2<T> a, Vec2<T> b) noexcept;
template <class T>
T distance(Vec3<T> a, Vec3<T> b) noexcept;

/// Vecteur unitaire de même direction : chaque composante divisée par norme(v). Si
/// norme_carree(v) == 0 (vecteur nul, ou trop petit pour que le carré de sa norme soit
/// représentable), renvoie le vecteur nul. Un vecteur fini si grand que norme_carree(v) déborde
/// vers l'infini (norme au-delà de 1,8e19 en float, de 1,3e154 en double) donne lui aussi le
/// vecteur nul, au signe des zéros près (précisé par T0.6) : jamais de NaN pour une entrée finie.
template <class T>
Vec2<T> normalise(Vec2<T> v) noexcept;
template <class T>
Vec3<T> normalise(Vec3<T> v) noexcept;

// --- Rotation autour de Z, passage du plan à l'espace -------------------------------------------

/// Rotation d'angle `angle` (radians) autour de l'axe Z. Avec c = std::cos(angle) et
/// s = std::sin(angle), calculés en T : {v.x * c - v.y * s, v.x * s + v.y * c}.
template <class T>
Vec2<T> rotation_z(Vec2<T> v, std::type_identity_t<T> angle) noexcept;

/// Même rotation, z inchangé : {v.x * c - v.y * s, v.x * s + v.y * c, v.z}.
template <class T>
Vec3<T> rotation_z(Vec3<T> v, std::type_identity_t<T> angle) noexcept;

/// {v.x, v.y, z} : vecteur du plan placé à l'altitude z (0 par défaut).
template <class T>
constexpr Vec3<T> en_3d(Vec2<T> v, std::type_identity_t<T> z = T{}) noexcept;

/// {v.x, v.y} : projection sur le plan horizontal.
template <class T>
constexpr Vec2<T> horizontal(Vec3<T> v) noexcept;

// --- Corps ---------------------------------------------------------------------------------------
// Source des formules : table F de la fiche T0.4 (section 1), recopiée dans les contrats
// ci-dessus. Chaque corps l'écrit à la lettre, dans l'ordre indiqué : les tests C4 comparent le
// résultat, bit à bit, à la même formule calculée composante par composante.

template <class T>
constexpr Vec2<T> operator+(Vec2<T> a, Vec2<T> b) noexcept {
  return {a.x + b.x, a.y + b.y};
}

template <class T>
constexpr Vec2<T> operator-(Vec2<T> a, Vec2<T> b) noexcept {
  return {a.x - b.x, a.y - b.y};
}

template <class T>
constexpr Vec2<T> operator-(Vec2<T> v) noexcept {
  return {-v.x, -v.y};
}

template <class T>
constexpr Vec2<T> operator*(Vec2<T> v, std::type_identity_t<T> s) noexcept {
  return {v.x * s, v.y * s};
}

template <class T>
constexpr Vec2<T> operator*(std::type_identity_t<T> s, Vec2<T> v) noexcept {
  return {s * v.x, s * v.y};
}

// Une division par composante : multiplier par 1 / s arrondirait deux fois.
template <class T>
constexpr Vec2<T> operator/(Vec2<T> v, std::type_identity_t<T> s) noexcept {
  return {v.x / s, v.y / s};
}

template <class T>
constexpr Vec2<T>& operator+=(Vec2<T>& a, Vec2<T> b) noexcept {
  a = a + b;
  return a;
}

template <class T>
constexpr Vec2<T>& operator-=(Vec2<T>& a, Vec2<T> b) noexcept {
  a = a - b;
  return a;
}

template <class T>
constexpr Vec2<T>& operator*=(Vec2<T>& v, std::type_identity_t<T> s) noexcept {
  v = v * s;
  return v;
}

template <class T>
constexpr Vec2<T>& operator/=(Vec2<T>& v, std::type_identity_t<T> s) noexcept {
  v = v / s;
  return v;
}

template <class T>
constexpr Vec3<T> operator+(Vec3<T> a, Vec3<T> b) noexcept {
  return {a.x + b.x, a.y + b.y, a.z + b.z};
}

template <class T>
constexpr Vec3<T> operator-(Vec3<T> a, Vec3<T> b) noexcept {
  return {a.x - b.x, a.y - b.y, a.z - b.z};
}

template <class T>
constexpr Vec3<T> operator-(Vec3<T> v) noexcept {
  return {-v.x, -v.y, -v.z};
}

template <class T>
constexpr Vec3<T> operator*(Vec3<T> v, std::type_identity_t<T> s) noexcept {
  return {v.x * s, v.y * s, v.z * s};
}

template <class T>
constexpr Vec3<T> operator*(std::type_identity_t<T> s, Vec3<T> v) noexcept {
  return {s * v.x, s * v.y, s * v.z};
}

// Une division par composante : multiplier par 1 / s arrondirait deux fois.
template <class T>
constexpr Vec3<T> operator/(Vec3<T> v, std::type_identity_t<T> s) noexcept {
  return {v.x / s, v.y / s, v.z / s};
}

template <class T>
constexpr Vec3<T>& operator+=(Vec3<T>& a, Vec3<T> b) noexcept {
  a = a + b;
  return a;
}

template <class T>
constexpr Vec3<T>& operator-=(Vec3<T>& a, Vec3<T> b) noexcept {
  a = a - b;
  return a;
}

template <class T>
constexpr Vec3<T>& operator*=(Vec3<T>& v, std::type_identity_t<T> s) noexcept {
  v = v * s;
  return v;
}

template <class T>
constexpr Vec3<T>& operator/=(Vec3<T>& v, std::type_identity_t<T> s) noexcept {
  v = v / s;
  return v;
}

template <class T>
constexpr T produit_scalaire(Vec2<T> a, Vec2<T> b) noexcept {
  return a.x * b.x + a.y * b.y;
}

// Parenthèses écrites pour fixer l'ordre de la table F : (x + y) + z.
template <class T>
constexpr T produit_scalaire(Vec3<T> a, Vec3<T> b) noexcept {
  return (a.x * b.x + a.y * b.y) + a.z * b.z;
}

template <class T>
constexpr T produit_vectoriel(Vec2<T> a, Vec2<T> b) noexcept {
  return a.x * b.y - a.y * b.x;
}

// Repère direct (ADR-0021) : x × y = z, y × z = x, z × x = y.
template <class T>
constexpr Vec3<T> produit_vectoriel(Vec3<T> a, Vec3<T> b) noexcept {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

template <class T>
constexpr T norme_carree(Vec2<T> v) noexcept {
  return produit_scalaire(v, v);
}

template <class T>
constexpr T norme_carree(Vec3<T> v) noexcept {
  return produit_scalaire(v, v);
}

template <class T>
T norme(Vec2<T> v) noexcept {
  return std::sqrt(norme_carree(v));
}

template <class T>
T norme(Vec3<T> v) noexcept {
  return std::sqrt(norme_carree(v));
}

template <class T>
constexpr T distance_carree(Vec2<T> a, Vec2<T> b) noexcept {
  return norme_carree(a - b);
}

template <class T>
constexpr T distance_carree(Vec3<T> a, Vec3<T> b) noexcept {
  return norme_carree(a - b);
}

// Symétrique au bit près : b - a est l'opposé exact de a - b (arrondi IEEE 754 symétrique), et
// le carré efface le signe.
template <class T>
T distance(Vec2<T> a, Vec2<T> b) noexcept {
  return norme(a - b);
}

template <class T>
T distance(Vec3<T> a, Vec3<T> b) noexcept {
  return norme(a - b);
}

// Le carré de la norme n'est calculé qu'une fois : std::sqrt(carre) est, bit à bit, norme(v).
// Le test porte sur le carré, comme le dit le contrat : un vecteur dont le carré de la norme
// s'arrondit à zéro donne le vecteur nul, et jamais une division 0 / 0 (NaN).
template <class T>
Vec2<T> normalise(Vec2<T> v) noexcept {
  const T carre = norme_carree(v);
  if (carre == T{0}) {
    return {};
  }
  const T longueur = std::sqrt(carre);
  return {v.x / longueur, v.y / longueur};
}

template <class T>
Vec3<T> normalise(Vec3<T> v) noexcept {
  const T carre = norme_carree(v);
  if (carre == T{0}) {
    return {};
  }
  const T longueur = std::sqrt(carre);
  return {v.x / longueur, v.y / longueur, v.z / longueur};
}

// Matrice de rotation d'angle θ autour de Z, sens trigonométrique vu d'au-dessus (ADR-0021).
// std::cos et std::sin de T (cosf et sinf en float) : précision dans la fiche de référence
// « conception/08 Références/Précision de sin et cos.md » (au plus 1 ulp pour la glibc).
template <class T>
Vec2<T> rotation_z(Vec2<T> v, std::type_identity_t<T> angle) noexcept {
  const T c = std::cos(angle);
  const T s = std::sin(angle);
  return {v.x * c - v.y * s, v.x * s + v.y * c};
}

template <class T>
Vec3<T> rotation_z(Vec3<T> v, std::type_identity_t<T> angle) noexcept {
  const T c = std::cos(angle);
  const T s = std::sin(angle);
  return {v.x * c - v.y * s, v.x * s + v.y * c, v.z};
}

template <class T>
constexpr Vec3<T> en_3d(Vec2<T> v, std::type_identity_t<T> z) noexcept {
  return {v.x, v.y, z};
}

template <class T>
constexpr Vec2<T> horizontal(Vec3<T> v) noexcept {
  return {v.x, v.y};
}

}  // namespace alife::core
