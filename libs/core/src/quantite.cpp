// SPDX-License-Identifier: MIT
#include "alife/core/quantite.hpp"

// Unité de compilation de l'en-tête quantite.hpp, dont tout le code est en ligne (T0.4). Elle
// vérifie que l'en-tête se compile seul et le soumet à l'analyse statique de la CI
// (tools/verifier_style.py tidy n'analyse que les .cpp de src/).
//
// Instanciations explicites pour float et double (fiche T0.4, QO3) : elles exposent les corps de
// toutes les fonctions aux avertissements et à l'analyse statique, et donnent des symboles à ce
// fichier (sans elles, l'archiveur de MSVC peut signaler LNK4221). Les opérations de même unité
// étant communes à toutes les unités, une unité suffit par précision. Les opérations entre
// unités, FacteurK et les conversions de durées ne sont pas des gabarits : l'inclusion de
// l'en-tête suffit à les analyser.

namespace alife::core {

// --- Quantite<unite::Metre, float> -----------------------------------------------------------
template class Quantite<unite::Metre, float>;
template Quantite<unite::Metre, float> operator+(Quantite<unite::Metre, float>,
                                                 Quantite<unite::Metre, float>) noexcept;
template Quantite<unite::Metre, float> operator-(Quantite<unite::Metre, float>,
                                                 Quantite<unite::Metre, float>) noexcept;
template Quantite<unite::Metre, float> operator-(Quantite<unite::Metre, float>) noexcept;
template Quantite<unite::Metre, float> operator*(Quantite<unite::Metre, float>, float) noexcept;
template Quantite<unite::Metre, float> operator*(float, Quantite<unite::Metre, float>) noexcept;
template Quantite<unite::Metre, float> operator/(Quantite<unite::Metre, float>, float) noexcept;
template float operator/(Quantite<unite::Metre, float>, Quantite<unite::Metre, float>) noexcept;

// --- Quantite<unite::Metre, double> ----------------------------------------------------------
template class Quantite<unite::Metre, double>;
template Quantite<unite::Metre, double> operator+(Quantite<unite::Metre, double>,
                                                  Quantite<unite::Metre, double>) noexcept;
template Quantite<unite::Metre, double> operator-(Quantite<unite::Metre, double>,
                                                  Quantite<unite::Metre, double>) noexcept;
template Quantite<unite::Metre, double> operator-(Quantite<unite::Metre, double>) noexcept;
template Quantite<unite::Metre, double> operator*(Quantite<unite::Metre, double>, double) noexcept;
template Quantite<unite::Metre, double> operator*(double, Quantite<unite::Metre, double>) noexcept;
template Quantite<unite::Metre, double> operator/(Quantite<unite::Metre, double>, double) noexcept;
template double operator/(Quantite<unite::Metre, double>, Quantite<unite::Metre, double>) noexcept;

}  // namespace alife::core
