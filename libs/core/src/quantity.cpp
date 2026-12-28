// SPDX-License-Identifier: MIT
#include "alife/core/quantity.hpp"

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
template class Quantity<unit::Meter, float>;
template Quantity<unit::Meter, float> operator+(Quantity<unit::Meter, float>,
                                                 Quantity<unit::Meter, float>) noexcept;
template Quantity<unit::Meter, float> operator-(Quantity<unit::Meter, float>,
                                                 Quantity<unit::Meter, float>) noexcept;
template Quantity<unit::Meter, float> operator-(Quantity<unit::Meter, float>) noexcept;
template Quantity<unit::Meter, float> operator*(Quantity<unit::Meter, float>, float) noexcept;
template Quantity<unit::Meter, float> operator*(float, Quantity<unit::Meter, float>) noexcept;
template Quantity<unit::Meter, float> operator/(Quantity<unit::Meter, float>, float) noexcept;
template float operator/(Quantity<unit::Meter, float>, Quantity<unit::Meter, float>) noexcept;

// --- Quantite<unite::Metre, double> ----------------------------------------------------------
template class Quantity<unit::Meter, double>;
template Quantity<unit::Meter, double> operator+(Quantity<unit::Meter, double>,
                                                  Quantity<unit::Meter, double>) noexcept;
template Quantity<unit::Meter, double> operator-(Quantity<unit::Meter, double>,
                                                  Quantity<unit::Meter, double>) noexcept;
template Quantity<unit::Meter, double> operator-(Quantity<unit::Meter, double>) noexcept;
template Quantity<unit::Meter, double> operator*(Quantity<unit::Meter, double>, double) noexcept;
template Quantity<unit::Meter, double> operator*(double, Quantity<unit::Meter, double>) noexcept;
template Quantity<unit::Meter, double> operator/(Quantity<unit::Meter, double>, double) noexcept;
template double operator/(Quantity<unit::Meter, double>, Quantity<unit::Meter, double>) noexcept;

}  // namespace alife::core
