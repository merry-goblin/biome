// SPDX-License-Identifier: MIT
//
// Programme du test « Debug = Release » (T0.15, interface D). Il écrit chaque
// résultat sous la forme de ses bits, une ligne par résultat :
//   <bloc> <nom> <indice> <bits en hexadécimal majuscule>
// Blocs :
//   B1  calcul du projet (+, -, *, /, sqrt, conversions, a*b+c, a*b-c*d),
//       comparé entre Debug et Release sur toutes les plateformes ;
//   R1  std::fma des valeurs choisies pour qu'une contraction FMA change le
//       résultat (vérifie que ces valeurs sont discriminantes) ;
//   B2  fonctions mathématiques (sin, cos, tan, exp, log, pow, atan2, et sin
//       et cos d'un même argument dans une même fonction), comparé hors de MSVC ;
//   B3  sin et cos de +0 et de -0, par des appels scalaires isolés, comparés
//       aux valeurs exactes ;
//   I3  les mêmes valeurs calculées dans une boucle, à titre d'information.
// Le nom se termine par _d (double), _f (float) ou _i (entier de 64 bits).
// Les valeurs de départ sont lues dans des variables volatile : le
// compilateur ne peut pas les connaître. Aucun aléa ni horloge : la suite
// pseudo-aléatoire (splitmix64) part d'une graine fixe.

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <numbers>

namespace {

volatile std::uint64_t graine_volatile = 20261209U;
volatile double un_double_volatile = 1.0;
volatile float un_float_volatile = 1.0F;
volatile double zero_double_volatile = 0.0;
volatile double zero_negatif_double_volatile = -0.0;
volatile float zero_float_volatile = 0.0F;
volatile float zero_negatif_float_volatile = -0.0F;

constexpr int nb_calcul = 200;
constexpr int nb_choisis = 64;
constexpr int nb_fonctions = 1024;

// Suite pseudo-aléatoire splitmix64 (calcul entier, exact).
class Suite {
 public:
  explicit Suite(std::uint64_t graine) : etat_(graine) {}

  std::uint64_t suivant() {
    etat_ += 0x9E3779B97F4A7C15ULL;
    std::uint64_t z = etat_;
    z = (z ^ (z >> 30U)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27U)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31U);
  }

  // Valeur de [0, 1) faite de 53 bits exacts.
  double unite() { return static_cast<double>(suivant() >> 11U) * 0x1.0p-53; }

  // double de signe quelconque, de valeur absolue entre 2^-40 et 2^41.
  double double_quelconque() {
    const std::uint64_t bits = suivant();
    const std::uint64_t signe = bits & 0x8000000000000000ULL;
    const std::uint64_t exposant = 1023U - 40U + ((bits >> 52U) % 81U);
    const std::uint64_t mantisse = bits & 0x000FFFFFFFFFFFFFULL;
    return std::bit_cast<double>(signe | (exposant << 52U) | mantisse);
  }

  // float de signe quelconque, de valeur absolue entre 2^-20 et 2^21.
  float float_quelconque() {
    const auto bits = static_cast<std::uint32_t>(suivant() >> 32U);
    const std::uint32_t signe = bits & 0x80000000U;
    const std::uint32_t exposant = 127U - 20U + ((bits >> 23U) % 41U);
    const std::uint32_t mantisse = bits & 0x007FFFFFU;
    return std::bit_cast<float>(signe | (exposant << 23U) | mantisse);
  }

  // Entier de 64 bits quelconque.
  std::int64_t entier() { return std::bit_cast<std::int64_t>(suivant()); }

 private:
  std::uint64_t etat_;
};

void ecrire(const char* bloc, const char* nom, int indice, double valeur) {
  std::printf("%s %s %d %016llX\n", bloc, nom, indice,
              static_cast<unsigned long long>(std::bit_cast<std::uint64_t>(valeur)));
}

void ecrire(const char* bloc, const char* nom, int indice, float valeur) {
  std::printf("%s %s %d %08X\n", bloc, nom, indice,
              static_cast<unsigned int>(std::bit_cast<std::uint32_t>(valeur)));
}

void ecrire(const char* bloc, const char* nom, int indice, std::int64_t valeur) {
  std::printf("%s %s %d %016llX\n", bloc, nom, indice,
              static_cast<unsigned long long>(std::bit_cast<std::uint64_t>(valeur)));
}

// Bloc 1 : calcul du projet sur des valeurs quelconques.
void bloc_calcul(Suite& suite) {
  for (int i = 0; i < nb_calcul; ++i) {
    const double a = suite.double_quelconque();
    const double b = suite.double_quelconque();
    const double c = suite.double_quelconque();
    const double d = suite.double_quelconque();
    const float af = suite.float_quelconque();
    const float bf = suite.float_quelconque();
    const float cf = suite.float_quelconque();
    const float df = suite.float_quelconque();
    const std::int64_t n = suite.entier();
    ecrire("B1", "add_d", i, a + b);
    ecrire("B1", "sub_d", i, a - b);
    ecrire("B1", "mul_d", i, a * b);
    ecrire("B1", "div_d", i, a / b);
    ecrire("B1", "sqrt_d", i, std::sqrt(std::fabs(a)));
    ecrire("B1", "muladd_d", i, a * b + c);
    ecrire("B1", "mulsub_d", i, a * b - c * d);
    ecrire("B1", "f_vers_d", i, static_cast<double>(af));
    ecrire("B1", "i_vers_d", i, static_cast<double>(n));
    ecrire("B1", "add_f", i, af + bf);
    ecrire("B1", "sub_f", i, af - bf);
    ecrire("B1", "mul_f", i, af * bf);
    ecrire("B1", "div_f", i, af / bf);
    ecrire("B1", "sqrt_f", i, std::sqrt(std::fabs(af)));
    ecrire("B1", "muladd_f", i, af * bf + cf);
    ecrire("B1", "mulsub_f", i, af * bf - cf * df);
    ecrire("B1", "d_vers_f", i, static_cast<float>(a));
    ecrire("B1", "i_vers_f", i, static_cast<float>(n));
    ecrire("B1", "d_vers_i", i, static_cast<std::int64_t>(a));
    ecrire("B1", "f_vers_i", i, static_cast<std::int64_t>(af));
  }
}

// Bloc 1 : valeurs choisies pour qu'une contraction FMA change le résultat.
// a = 1 + k 2^-27 et b = 1 + (k + 1) 2^-27 (float : 2^-13) : le produit exact
// a besoin de plus de bits que le type n'en a, si bien que a*b+c, avec le
// produit arrondi, diffère de fma(a, b, c) ; de même a*b-c*d avec c = a, d = b.
void bloc_calcul_choisi() {
  const double un = un_double_volatile;
  const float unf = un_float_volatile;
  for (int k = 1; k <= nb_choisis; ++k) {
    const double a = un + static_cast<double>(k) * 0x1.0p-27;
    const double b = un + static_cast<double>(k + 1) * 0x1.0p-27;
    const double c = -un;
    ecrire("B1", "muladd_choisi_d", k, a * b + c);
    ecrire("R1", "fma_muladd_d", k, std::fma(a, b, c));
    ecrire("B1", "mulsub_choisi_d", k, a * b - a * b);
    ecrire("R1", "fma_mulsub_d", k, std::fma(a, b, -(a * b)));
    const float af = unf + static_cast<float>(k) * 0x1.0p-13F;
    const float bf = unf + static_cast<float>(k + 1) * 0x1.0p-13F;
    const float cf = -unf;
    ecrire("B1", "muladd_choisi_f", k, af * bf + cf);
    ecrire("R1", "fma_muladd_f", k, std::fma(af, bf, cf));
    ecrire("B1", "mulsub_choisi_f", k, af * bf - af * bf);
    ecrire("R1", "fma_mulsub_f", k, std::fma(af, bf, -(af * bf)));
  }
}

// sin et cos d'un même argument dans une même fonction, comme rotation_z.
void sinus_cosinus(int indice, double angle) {
  const double s = std::sin(angle);
  const double c = std::cos(angle);
  ecrire("B2", "sincos_sin_d", indice, s);
  ecrire("B2", "sincos_cos_d", indice, c);
}

void sinus_cosinus(int indice, float angle) {
  const float s = std::sin(angle);
  const float c = std::cos(angle);
  ecrire("B2", "sincos_sin_f", indice, s);
  ecrire("B2", "sincos_cos_f", indice, c);
}

// Bloc 2 : fonctions mathématiques, arguments dans [-2 pi, 2 pi] et au-delà.
void bloc_fonctions(Suite& suite) {
  const double deux_pi = 2.0 * std::numbers::pi;
  for (int i = 0; i < nb_fonctions; ++i) {
    const double x = (2.0 * suite.unite() - 1.0) * deux_pi;
    const double y = (2.0 * suite.unite() - 1.0) * deux_pi;
    const double base = std::fabs(x) / deux_pi * 2.0 + 0.25;
    const double positif = std::fabs(x) + 0x1.0p-30;
    const auto xf = static_cast<float>(x);
    const auto yf = static_cast<float>(y);
    const auto basef = static_cast<float>(base);
    const auto positiff = static_cast<float>(positif);
    ecrire("B2", "sin_d", i, std::sin(x));
    ecrire("B2", "cos_d", i, std::cos(x));
    ecrire("B2", "tan_d", i, std::tan(x));
    ecrire("B2", "exp_d", i, std::exp(x));
    ecrire("B2", "log_d", i, std::log(positif));
    ecrire("B2", "pow_d", i, std::pow(base, y));
    ecrire("B2", "atan2_d", i, std::atan2(x, y));
    sinus_cosinus(i, x);
    ecrire("B2", "sin_f", i, std::sin(xf));
    ecrire("B2", "cos_f", i, std::cos(xf));
    ecrire("B2", "tan_f", i, std::tan(xf));
    ecrire("B2", "exp_f", i, std::exp(xf));
    ecrire("B2", "log_f", i, std::log(positiff));
    ecrire("B2", "pow_f", i, std::pow(basef, yf));
    ecrire("B2", "atan2_f", i, std::atan2(xf, yf));
    sinus_cosinus(i, xf);
  }
  const double un = un_double_volatile;
  const double au_dela[] = {7.0, -7.5, 20.0, -100.25, 1000.5, -12345.678, 1.0e6, 3.0e15};
  int indice = 0;
  for (const double facteur : au_dela) {
    const double x = un * facteur;
    const auto xf = static_cast<float>(x);
    ecrire("B2", "sin_au_dela_d", indice, std::sin(x));
    ecrire("B2", "cos_au_dela_d", indice, std::cos(x));
    ecrire("B2", "tan_au_dela_d", indice, std::tan(x));
    ecrire("B2", "sin_au_dela_f", indice, std::sin(xf));
    ecrire("B2", "cos_au_dela_f", indice, std::cos(xf));
    ecrire("B2", "tan_au_dela_f", indice, std::tan(xf));
    sinus_cosinus(nb_fonctions + indice, x);
    sinus_cosinus(nb_fonctions + indice, xf);
    ++indice;
  }
}

// Bloc 3 : sin et cos de +0 et de -0, un appel scalaire isolé par valeur,
// hors de toute boucle (comme dans rotation_z).
void bloc_zero() {
  const double plus = zero_double_volatile;
  const double moins = zero_negatif_double_volatile;
  const float plusf = zero_float_volatile;
  const float moinsf = zero_negatif_float_volatile;
  ecrire("B3", "sin_plus0_d", 0, std::sin(plus));
  ecrire("B3", "sin_moins0_d", 0, std::sin(moins));
  ecrire("B3", "cos_plus0_d", 0, std::cos(plus));
  ecrire("B3", "cos_moins0_d", 0, std::cos(moins));
  ecrire("B3", "sin_plus0_f", 0, std::sin(plusf));
  ecrire("B3", "sin_moins0_f", 0, std::sin(moinsf));
  ecrire("B3", "cos_plus0_f", 0, std::cos(plusf));
  ecrire("B3", "cos_moins0_f", 0, std::cos(moinsf));
}

// Les mêmes valeurs calculées dans une boucle (information, non comparée).
void bloc_zero_boucle() {
  double zeros[8];
  float zerosf[8];
  for (int i = 0; i < 8; ++i) {
    zeros[i] = (i % 2 == 0) ? zero_double_volatile : zero_negatif_double_volatile;
    zerosf[i] = (i % 2 == 0) ? zero_float_volatile : zero_negatif_float_volatile;
  }
  double sinus[8];
  double cosinus[8];
  float sinusf[8];
  float cosinusf[8];
  for (int i = 0; i < 8; ++i) {
    sinus[i] = std::sin(zeros[i]);
    cosinus[i] = std::cos(zeros[i]);
    sinusf[i] = std::sin(zerosf[i]);
    cosinusf[i] = std::cos(zerosf[i]);
  }
  for (int i = 0; i < 8; ++i) {
    ecrire("I3", (i % 2 == 0) ? "sin_plus0_d" : "sin_moins0_d", i, sinus[i]);
    ecrire("I3", (i % 2 == 0) ? "cos_plus0_d" : "cos_moins0_d", i, cosinus[i]);
    ecrire("I3", (i % 2 == 0) ? "sin_plus0_f" : "sin_moins0_f", i, sinusf[i]);
    ecrire("I3", (i % 2 == 0) ? "cos_plus0_f" : "cos_moins0_f", i, cosinusf[i]);
  }
}

}  // namespace

int main() {
  Suite suite(graine_volatile);
  bloc_calcul(suite);
  bloc_calcul_choisi();
  bloc_fonctions(suite);
  bloc_zero();
  bloc_zero_boucle();
  return 0;
}
