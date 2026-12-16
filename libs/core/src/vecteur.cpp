// SPDX-License-Identifier: MIT
#include "alife/core/vecteur.hpp"

// Unité de compilation de l'en-tête vecteur.hpp, dont tout le code est en ligne (T0.4). Elle
// vérifie que l'en-tête se compile seul et le soumet à l'analyse statique de la CI
// (tools/verifier_style.py tidy n'analyse que les .cpp de src/).
//
// Instanciations explicites pour float et double (fiche T0.4, QO3) : elles exposent les corps de
// toutes les fonctions aux avertissements et à l'analyse statique, et donnent des symboles à ce
// fichier (sans elles, l'archiveur de MSVC peut signaler LNK4221). Elles ne changent rien pour
// les utilisateurs, qui instancient les mêmes fonctions en ligne.

namespace alife::core {

// --- Vec2<float> -----------------------------------------------------------------------------
template Vec2<float> operator+(Vec2<float>, Vec2<float>) noexcept;
template Vec2<float> operator-(Vec2<float>, Vec2<float>) noexcept;
template Vec2<float> operator-(Vec2<float>) noexcept;
template Vec2<float> operator*(Vec2<float>, float) noexcept;
template Vec2<float> operator*(float, Vec2<float>) noexcept;
template Vec2<float> operator/(Vec2<float>, float) noexcept;
template Vec2<float>& operator+=(Vec2<float>&, Vec2<float>) noexcept;
template Vec2<float>& operator-=(Vec2<float>&, Vec2<float>) noexcept;
template Vec2<float>& operator*=(Vec2<float>&, float) noexcept;
template Vec2<float>& operator/=(Vec2<float>&, float) noexcept;
template float produit_scalaire(Vec2<float>, Vec2<float>) noexcept;
template float produit_vectoriel(Vec2<float>, Vec2<float>) noexcept;
template float norme_carree(Vec2<float>) noexcept;
template float norme(Vec2<float>) noexcept;
template float distance_carree(Vec2<float>, Vec2<float>) noexcept;
template float distance(Vec2<float>, Vec2<float>) noexcept;
template Vec2<float> normalise(Vec2<float>) noexcept;
template Vec2<float> rotation_z(Vec2<float>, float) noexcept;
template Vec3<float> en_3d(Vec2<float>, float) noexcept;

// --- Vec3<float> -----------------------------------------------------------------------------
template Vec3<float> operator+(Vec3<float>, Vec3<float>) noexcept;
template Vec3<float> operator-(Vec3<float>, Vec3<float>) noexcept;
template Vec3<float> operator-(Vec3<float>) noexcept;
template Vec3<float> operator*(Vec3<float>, float) noexcept;
template Vec3<float> operator*(float, Vec3<float>) noexcept;
template Vec3<float> operator/(Vec3<float>, float) noexcept;
template Vec3<float>& operator+=(Vec3<float>&, Vec3<float>) noexcept;
template Vec3<float>& operator-=(Vec3<float>&, Vec3<float>) noexcept;
template Vec3<float>& operator*=(Vec3<float>&, float) noexcept;
template Vec3<float>& operator/=(Vec3<float>&, float) noexcept;
template float produit_scalaire(Vec3<float>, Vec3<float>) noexcept;
template Vec3<float> produit_vectoriel(Vec3<float>, Vec3<float>) noexcept;
template float norme_carree(Vec3<float>) noexcept;
template float norme(Vec3<float>) noexcept;
template float distance_carree(Vec3<float>, Vec3<float>) noexcept;
template float distance(Vec3<float>, Vec3<float>) noexcept;
template Vec3<float> normalise(Vec3<float>) noexcept;
template Vec3<float> rotation_z(Vec3<float>, float) noexcept;
template Vec2<float> horizontal(Vec3<float>) noexcept;

// --- Vec2<double> ----------------------------------------------------------------------------
template Vec2<double> operator+(Vec2<double>, Vec2<double>) noexcept;
template Vec2<double> operator-(Vec2<double>, Vec2<double>) noexcept;
template Vec2<double> operator-(Vec2<double>) noexcept;
template Vec2<double> operator*(Vec2<double>, double) noexcept;
template Vec2<double> operator*(double, Vec2<double>) noexcept;
template Vec2<double> operator/(Vec2<double>, double) noexcept;
template Vec2<double>& operator+=(Vec2<double>&, Vec2<double>) noexcept;
template Vec2<double>& operator-=(Vec2<double>&, Vec2<double>) noexcept;
template Vec2<double>& operator*=(Vec2<double>&, double) noexcept;
template Vec2<double>& operator/=(Vec2<double>&, double) noexcept;
template double produit_scalaire(Vec2<double>, Vec2<double>) noexcept;
template double produit_vectoriel(Vec2<double>, Vec2<double>) noexcept;
template double norme_carree(Vec2<double>) noexcept;
template double norme(Vec2<double>) noexcept;
template double distance_carree(Vec2<double>, Vec2<double>) noexcept;
template double distance(Vec2<double>, Vec2<double>) noexcept;
template Vec2<double> normalise(Vec2<double>) noexcept;
template Vec2<double> rotation_z(Vec2<double>, double) noexcept;
template Vec3<double> en_3d(Vec2<double>, double) noexcept;

// --- Vec3<double> ----------------------------------------------------------------------------
template Vec3<double> operator+(Vec3<double>, Vec3<double>) noexcept;
template Vec3<double> operator-(Vec3<double>, Vec3<double>) noexcept;
template Vec3<double> operator-(Vec3<double>) noexcept;
template Vec3<double> operator*(Vec3<double>, double) noexcept;
template Vec3<double> operator*(double, Vec3<double>) noexcept;
template Vec3<double> operator/(Vec3<double>, double) noexcept;
template Vec3<double>& operator+=(Vec3<double>&, Vec3<double>) noexcept;
template Vec3<double>& operator-=(Vec3<double>&, Vec3<double>) noexcept;
template Vec3<double>& operator*=(Vec3<double>&, double) noexcept;
template Vec3<double>& operator/=(Vec3<double>&, double) noexcept;
template double produit_scalaire(Vec3<double>, Vec3<double>) noexcept;
template Vec3<double> produit_vectoriel(Vec3<double>, Vec3<double>) noexcept;
template double norme_carree(Vec3<double>) noexcept;
template double norme(Vec3<double>) noexcept;
template double distance_carree(Vec3<double>, Vec3<double>) noexcept;
template double distance(Vec3<double>, Vec3<double>) noexcept;
template Vec3<double> normalise(Vec3<double>) noexcept;
template Vec3<double> rotation_z(Vec3<double>, double) noexcept;
template Vec2<double> horizontal(Vec3<double>) noexcept;

}  // namespace alife::core
