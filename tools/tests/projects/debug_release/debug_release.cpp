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

volatile std::uint64_t volatile_seed = 20261209U;
volatile double volatile_double_one = 1.0;
volatile float volatile_float_one = 1.0F;
volatile double volatile_double_zero = 0.0;
volatile double volatile_double_negative_zero = -0.0;
volatile float volatile_float_zero = 0.0F;
volatile float volatile_float_negative_zero = -0.0F;

constexpr int computation_count = 200;
constexpr int chosen_count = 64;
constexpr int function_count = 1024;

// Suite pseudo-aléatoire splitmix64 (calcul entier, exact).
class Sequence {
 public:
  explicit Sequence(std::uint64_t seed) : state_(seed) {}

  std::uint64_t next() {
    state_ += 0x9E3779B97F4A7C15ULL;
    std::uint64_t z = state_;
    z = (z ^ (z >> 30U)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27U)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31U);
  }

  // Valeur de [0, 1) faite de 53 bits exacts.
  double unit() { return static_cast<double>(next() >> 11U) * 0x1.0p-53; }

  // double de signe quelconque, de valeur absolue entre 2^-40 et 2^41.
  double any_double() {
    const std::uint64_t bits = next();
    const std::uint64_t sign = bits & 0x8000000000000000ULL;
    const std::uint64_t exponent = 1023U - 40U + ((bits >> 52U) % 81U);
    const std::uint64_t mantissa = bits & 0x000FFFFFFFFFFFFFULL;
    return std::bit_cast<double>(sign | (exponent << 52U) | mantissa);
  }

  // float de signe quelconque, de valeur absolue entre 2^-20 et 2^21.
  float any_float() {
    const auto bits = static_cast<std::uint32_t>(next() >> 32U);
    const std::uint32_t sign = bits & 0x80000000U;
    const std::uint32_t exponent = 127U - 20U + ((bits >> 23U) % 41U);
    const std::uint32_t mantissa = bits & 0x007FFFFFU;
    return std::bit_cast<float>(sign | (exponent << 23U) | mantissa);
  }

  // Entier de 64 bits quelconque.
  std::int64_t any_integer() { return std::bit_cast<std::int64_t>(next()); }

 private:
  std::uint64_t state_;
};

void write(const char* block, const char* name, int index, double value) {
  std::printf("%s %s %d %016llX\n", block, name, index,
              static_cast<unsigned long long>(std::bit_cast<std::uint64_t>(value)));
}

void write(const char* block, const char* name, int index, float value) {
  std::printf("%s %s %d %08X\n", block, name, index,
              static_cast<unsigned int>(std::bit_cast<std::uint32_t>(value)));
}

void write(const char* block, const char* name, int index, std::int64_t value) {
  std::printf("%s %s %d %016llX\n", block, name, index,
              static_cast<unsigned long long>(std::bit_cast<std::uint64_t>(value)));
}

// Bloc 1 : calcul du projet sur des valeurs quelconques.
void computation_block(Sequence& sequence) {
  for (int i = 0; i < computation_count; ++i) {
    const double a = sequence.any_double();
    const double b = sequence.any_double();
    const double c = sequence.any_double();
    const double d = sequence.any_double();
    const float af = sequence.any_float();
    const float bf = sequence.any_float();
    const float cf = sequence.any_float();
    const float df = sequence.any_float();
    const std::int64_t n = sequence.any_integer();
    write("B1", "add_d", i, a + b);
    write("B1", "sub_d", i, a - b);
    write("B1", "mul_d", i, a * b);
    write("B1", "div_d", i, a / b);
    write("B1", "sqrt_d", i, std::sqrt(std::fabs(a)));
    write("B1", "muladd_d", i, a * b + c);
    write("B1", "mulsub_d", i, a * b - c * d);
    write("B1", "f_vers_d", i, static_cast<double>(af));
    write("B1", "i_vers_d", i, static_cast<double>(n));
    write("B1", "add_f", i, af + bf);
    write("B1", "sub_f", i, af - bf);
    write("B1", "mul_f", i, af * bf);
    write("B1", "div_f", i, af / bf);
    write("B1", "sqrt_f", i, std::sqrt(std::fabs(af)));
    write("B1", "muladd_f", i, af * bf + cf);
    write("B1", "mulsub_f", i, af * bf - cf * df);
    write("B1", "d_vers_f", i, static_cast<float>(a));
    write("B1", "i_vers_f", i, static_cast<float>(n));
    write("B1", "d_vers_i", i, static_cast<std::int64_t>(a));
    write("B1", "f_vers_i", i, static_cast<std::int64_t>(af));
  }
}

// Bloc 1 : valeurs choisies pour qu'une contraction FMA change le résultat.
// a = 1 + k 2^-27 et b = 1 + (k + 1) 2^-27 (float : 2^-13) : le produit exact
// a besoin de plus de bits que le type n'en a, si bien que a*b+c, avec le
// produit arrondi, diffère de fma(a, b, c) ; de même a*b-c*d avec c = a, d = b.
void chosen_computation_block() {
  const double one = volatile_double_one;
  const float one_f = volatile_float_one;
  for (int k = 1; k <= chosen_count; ++k) {
    const double a = one + static_cast<double>(k) * 0x1.0p-27;
    const double b = one + static_cast<double>(k + 1) * 0x1.0p-27;
    const double c = -one;
    write("B1", "muladd_choisi_d", k, a * b + c);
    write("R1", "fma_muladd_d", k, std::fma(a, b, c));
    write("B1", "mulsub_choisi_d", k, a * b - a * b);
    write("R1", "fma_mulsub_d", k, std::fma(a, b, -(a * b)));
    const float af = one_f + static_cast<float>(k) * 0x1.0p-13F;
    const float bf = one_f + static_cast<float>(k + 1) * 0x1.0p-13F;
    const float cf = -one_f;
    write("B1", "muladd_choisi_f", k, af * bf + cf);
    write("R1", "fma_muladd_f", k, std::fma(af, bf, cf));
    write("B1", "mulsub_choisi_f", k, af * bf - af * bf);
    write("R1", "fma_mulsub_f", k, std::fma(af, bf, -(af * bf)));
  }
}

// sin et cos d'un même argument dans une même fonction, comme rotation_z.
void sine_cosine(int index, double angle) {
  const double s = std::sin(angle);
  const double c = std::cos(angle);
  write("B2", "sincos_sin_d", index, s);
  write("B2", "sincos_cos_d", index, c);
}

void sine_cosine(int index, float angle) {
  const float s = std::sin(angle);
  const float c = std::cos(angle);
  write("B2", "sincos_sin_f", index, s);
  write("B2", "sincos_cos_f", index, c);
}

// Bloc 2 : fonctions mathématiques, arguments dans [-2 pi, 2 pi] et au-delà.
void function_block(Sequence& sequence) {
  const double two_pi = 2.0 * std::numbers::pi;
  for (int i = 0; i < function_count; ++i) {
    const double x = (2.0 * sequence.unit() - 1.0) * two_pi;
    const double y = (2.0 * sequence.unit() - 1.0) * two_pi;
    const double base = std::fabs(x) / two_pi * 2.0 + 0.25;
    const double positive = std::fabs(x) + 0x1.0p-30;
    const auto xf = static_cast<float>(x);
    const auto yf = static_cast<float>(y);
    const auto basef = static_cast<float>(base);
    const auto positive_f = static_cast<float>(positive);
    write("B2", "sin_d", i, std::sin(x));
    write("B2", "cos_d", i, std::cos(x));
    write("B2", "tan_d", i, std::tan(x));
    write("B2", "exp_d", i, std::exp(x));
    write("B2", "log_d", i, std::log(positive));
    write("B2", "pow_d", i, std::pow(base, y));
    write("B2", "atan2_d", i, std::atan2(x, y));
    sine_cosine(i, x);
    write("B2", "sin_f", i, std::sin(xf));
    write("B2", "cos_f", i, std::cos(xf));
    write("B2", "tan_f", i, std::tan(xf));
    write("B2", "exp_f", i, std::exp(xf));
    write("B2", "log_f", i, std::log(positive_f));
    write("B2", "pow_f", i, std::pow(basef, yf));
    write("B2", "atan2_f", i, std::atan2(xf, yf));
    sine_cosine(i, xf);
  }
  const double one = volatile_double_one;
  const double beyond[] = {7.0, -7.5, 20.0, -100.25, 1000.5, -12345.678, 1.0e6, 3.0e15};
  int index = 0;
  for (const double factor : beyond) {
    const double x = one * factor;
    const auto xf = static_cast<float>(x);
    write("B2", "sin_au_dela_d", index, std::sin(x));
    write("B2", "cos_au_dela_d", index, std::cos(x));
    write("B2", "tan_au_dela_d", index, std::tan(x));
    write("B2", "sin_au_dela_f", index, std::sin(xf));
    write("B2", "cos_au_dela_f", index, std::cos(xf));
    write("B2", "tan_au_dela_f", index, std::tan(xf));
    sine_cosine(function_count + index, x);
    sine_cosine(function_count + index, xf);
    ++index;
  }
}

// Bloc 3 : sin et cos de +0 et de -0, un appel scalaire isolé par valeur,
// hors de toute boucle (comme dans rotation_z).
void zero_block() {
  const double plus = volatile_double_zero;
  const double minus = volatile_double_negative_zero;
  const float plus_f = volatile_float_zero;
  const float minus_f = volatile_float_negative_zero;
  write("B3", "sin_plus0_d", 0, std::sin(plus));
  write("B3", "sin_moins0_d", 0, std::sin(minus));
  write("B3", "cos_plus0_d", 0, std::cos(plus));
  write("B3", "cos_moins0_d", 0, std::cos(minus));
  write("B3", "sin_plus0_f", 0, std::sin(plus_f));
  write("B3", "sin_moins0_f", 0, std::sin(minus_f));
  write("B3", "cos_plus0_f", 0, std::cos(plus_f));
  write("B3", "cos_moins0_f", 0, std::cos(minus_f));
}

// Les mêmes valeurs calculées dans une boucle (information, non comparée).
void zero_loop_block() {
  double zeros[8];
  float zerosf[8];
  for (int i = 0; i < 8; ++i) {
    zeros[i] = (i % 2 == 0) ? volatile_double_zero : volatile_double_negative_zero;
    zerosf[i] = (i % 2 == 0) ? volatile_float_zero : volatile_float_negative_zero;
  }
  double sines[8];
  double cosines[8];
  float sines_f[8];
  float cosines_f[8];
  for (int i = 0; i < 8; ++i) {
    sines[i] = std::sin(zeros[i]);
    cosines[i] = std::cos(zeros[i]);
    sines_f[i] = std::sin(zerosf[i]);
    cosines_f[i] = std::cos(zerosf[i]);
  }
  for (int i = 0; i < 8; ++i) {
    write("I3", (i % 2 == 0) ? "sin_plus0_d" : "sin_moins0_d", i, sines[i]);
    write("I3", (i % 2 == 0) ? "cos_plus0_d" : "cos_moins0_d", i, cosines[i]);
    write("I3", (i % 2 == 0) ? "sin_plus0_f" : "sin_moins0_f", i, sines_f[i]);
    write("I3", (i % 2 == 0) ? "cos_plus0_f" : "cos_moins0_f", i, cosines_f[i]);
  }
}

}  // namespace

int main() {
  Sequence sequence(volatile_seed);
  computation_block(sequence);
  chosen_computation_block();
  function_block(sequence);
  zero_block();
  zero_loop_block();
  return 0;
}
