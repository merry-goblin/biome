// SPDX-License-Identifier: MIT
// Critère C12, contrôle N10 (tranche T0.4, interface N) : dans les cibles alife_core_nc_*, un
// simple avertissement ne compte pas comme une erreur (N9 : -Wno-error sous Clang, /WX- sous
// MSVC). Ce fichier est un contrôle (nom en controle_*) : sa construction doit aboutir.
//   - variante du contrôle (ALIFE_NON_COMPILATION définie) : conversion implicite de double vers
//     float par initialisation simple, float f = d; , qui donne un avertissement avec les options
//     du projet (Clang : conversion implicite avec perte de précision ; MSVC : C4244) ;
//   - témoin (sans la macro, compilé dans alife_core_tests) : float f = static_cast<float>(d); ,
//     sans avertissement.
// Si les avertissements comptaient encore comme des erreurs dans ces cibles, la construction
// échouerait et le test core:non_compilation:controle_avertissement échouerait.

namespace alife::core::tests::non_compilation {

float controle_avertissement(double d) {
#ifdef ALIFE_NON_COMPILATION
  float f = d;
#else
  float f = static_cast<float>(d);
#endif
  return f;
}

}  // namespace alife::core::tests::non_compilation
