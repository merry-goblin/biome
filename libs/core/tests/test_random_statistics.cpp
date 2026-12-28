// SPDX-License-Identifier: MIT
// Statistiques des tirages (tranche T0.6) : moyenne et variance (C14, table S), forme des lois
// (C15, table K). Tolérances et seuils : fiche « conception/08 Références/Philox et distributions
// aléatoires.md », question 8 (5 écarts-types ; risque de 1e-6 par comparaison de forme).
//
// Graines fixes : chaque test passe toujours ou échoue toujours. Un échec signale un défaut ; ne
// JAMAIS changer la graine pour le faire passer. Aucune assertion par tirage (trop lent) : les
// anomalies sont comptées, et le compteur est vérifié à la fin.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/entity_id.hpp"
#include "alife/core/random.hpp"
#include "random_helpers.hpp"

namespace {

using alife::core::EntityId;
using alife::core::Random;
using alife::core::RandomStream;
using alife::core::StepNumber;
using alife::core::Usage;
using alife::core::tests::open_stream;

constexpr std::size_t one_million = 1000000;

/// Flux des tables S et K : graine 20261222, entité 1, usage Essai, pas = numéro de la ligne.
RandomStream row_stream(std::uint64_t row) {
  return open_stream({20261222, 1, Usage::Test, row, 0});
}

/// Somme et somme des carrés des écarts à une valeur de référence, en double.
class Moments {
 public:
  explicit Moments(double center) : center_{center} {}

  void add(double x) {
    const double deviation = x - center_;
    sum_ += deviation;
    sum_of_squares_ += deviation * deviation;
    count_ += 1.0;
  }

  double count() const { return count_; }
  double mean() const { return center_ + sum_ / count_; }

  /// Variance empirique, diviseur N - 1.
  double variance() const { return (sum_of_squares_ - sum_ * sum_ / count_) / (count_ - 1.0); }

 private:
  double center_;
  double sum_{};
  double sum_of_squares_{};
  double count_{};
};

/// Une valeur attendue et sa tolérance (5 écarts-types).
struct Expected {
  double value;
  double tolerance;
};

/// Un NaN rend la comparaison fausse, donc fait échouer le test.
void check_mean(const Moments& moments, Expected expected) {
  REQUIRE(moments.count() == 1.0e6);
  const double mean = moments.mean();
  CAPTURE(mean, expected.value, expected.tolerance);
  CHECK(std::abs(mean - expected.value) <= expected.tolerance);
}

void check_variance(const Moments& moments, Expected expected) {
  const double variance = moments.variance();
  CAPTURE(variance, expected.value, expected.tolerance);
  CHECK(std::abs(variance - expected.value) <= expected.tolerance);
}

/// 10^6 tirages successifs du flux de la ligne.
template <class Draw>
Moments measure(std::uint64_t row, double center, Draw draw) {
  RandomStream stream = row_stream(row);
  Moments moments{center};
  for (std::size_t i = 0; i < one_million; ++i) {
    moments.add(static_cast<double>(draw(stream)));
  }
  return moments;
}

/// Second parcours : premier tirage de chacun des flux des entités 1 à 1 000 et des pas 0 à 999.
template <class Draw>
Moments measure_across(double center, Draw draw) {
  const Random random{20261223};
  Moments moments{center};
  for (std::uint64_t entity = 1; entity <= 1000; ++entity) {
    for (std::uint64_t step = 0; step < 1000; ++step) {
      RandomStream stream = random.stream(EntityId{entity}, Usage::Test, StepNumber{step});
      moments.add(static_cast<double>(draw(stream)));
    }
  }
  return moments;
}

constexpr double one_twelfth = 1.0 / 12.0;

}  // namespace

// --- C14 : moyenne et variance (table S) --------------------------------------------------------

TEST_CASE("C14 aleatoire - moyenne et variance - uniformes", "[core][aleatoire][C14]") {
  SECTION("C14 ligne 1 : uniforme") {
    const Moments m = measure(1, 0.5, [](RandomStream& f) { return f.uniform(); });
    check_mean(m, {0.5, 1.443e-3});
    check_variance(m, {one_twelfth, 3.727e-4});
  }
  SECTION("C14 ligne 2 : uniformef") {
    const Moments m = measure(2, 0.5, [](RandomStream& f) { return f.uniformf(); });
    check_mean(m, {0.5, 1.443e-3});
    check_variance(m, {one_twelfth, 3.727e-4});
  }
}

TEST_CASE("C14 aleatoire - moyenne et variance - entiers", "[core][aleatoire][C14]") {
  SECTION("C14 ligne 3 : entier(6)") {
    const Moments m = measure(3, 2.5, [](RandomStream& f) { return f.uniform_int(6); });
    check_mean(m, {2.5, 8.539e-3});
    check_variance(m, {35.0 / 12.0, 1.247e-2});
  }
  SECTION("C14 ligne 4 : entier(1000)") {
    const Moments m = measure(4, 499.5, [](RandomStream& f) { return f.uniform_int(1000); });
    // NOLINTNEXTLINE(modernize-use-std-numbers) : tolérance de la table S, sans rapport avec log2e
    check_mean(m, {499.5, 1.443});
    check_variance(m, {83333.25, 372.7});
  }
  SECTION("C14 ligne 5 : entier(2^31 + 1) divisé par 2^31") {
    const Moments m = measure(5, 0.5, [](RandomStream& f) {
      return static_cast<double>(f.uniform_int(0x80000001U)) * 0x1p-31;
    });
    check_mean(m, {0.5, 1.443e-3});
    check_variance(m, {one_twelfth, 3.727e-4});
  }
}

TEST_CASE("C14 aleatoire - moyenne - bernoulli", "[core][aleatoire][C14]") {
  SECTION("C14 ligne 6 : bernoulli(0,01)") {
    const Moments m =
        measure(6, 0.01, [](RandomStream& f) { return f.bernoulli(0.01) ? 1.0 : 0.0; });
    check_mean(m, {0.01, 4.975e-4});
  }
  SECTION("C14 ligne 7 : bernoulli(0,3)") {
    const Moments m = measure(7, 0.3, [](RandomStream& f) { return f.bernoulli(0.3) ? 1.0 : 0.0; });
    check_mean(m, {0.3, 2.291e-3});
  }
}

TEST_CASE("C14 aleatoire - moyenne et variance - normales", "[core][aleatoire][C14]") {
  SECTION("C14 ligne 8 : normale(0, 1)") {
    const Moments m = measure(8, 0.0, [](RandomStream& f) { return f.normal(0.0, 1.0); });
    check_mean(m, {0.0, 5.000e-3});
    check_variance(m, {1.0, 7.071e-3});
  }
  SECTION("C14 ligne 9 : normale(10, 0,5)") {
    const Moments m = measure(9, 10.0, [](RandomStream& f) { return f.normal(10.0, 0.5); });
    check_mean(m, {10.0, 2.500e-3});
    check_variance(m, {0.25, 1.768e-3});
  }
}

TEST_CASE("C14 aleatoire - moyenne et variance - exponentielles", "[core][aleatoire][C14]") {
  SECTION("C14 ligne 10 : exponentielle(1)") {
    const Moments m = measure(10, 1.0, [](RandomStream& f) { return f.exponential(1.0); });
    check_mean(m, {1.0, 5.000e-3});
    check_variance(m, {1.0, 1.414e-2});
  }
  SECTION("C14 ligne 11 : exponentielle(4)") {
    const Moments m = measure(11, 0.25, [](RandomStream& f) { return f.exponential(4.0); });
    check_mean(m, {0.25, 1.250e-3});
    check_variance(m, {0.0625, 8.839e-4});
  }
}

TEST_CASE("C14 aleatoire - moyenne et variance - poisson", "[core][aleatoire][C14]") {
  SECTION("C14 ligne 12 : poisson(0,1)") {
    const Moments m = measure(12, 0.1, [](RandomStream& f) { return f.poisson(0.1); });
    check_mean(m, {0.1, 1.581e-3});
    check_variance(m, {0.1, 1.732e-3});
  }
  SECTION("C14 ligne 13 : poisson(3)") {
    const Moments m = measure(13, 3.0, [](RandomStream& f) { return f.poisson(3.0); });
    check_mean(m, {3.0, 8.660e-3});
    check_variance(m, {3.0, 2.291e-2});
  }
  SECTION("C14 ligne 14 : poisson(10)") {
    const Moments m = measure(14, 10.0, [](RandomStream& f) { return f.poisson(10.0); });
    check_mean(m, {10.0, 1.581e-2});
    check_variance(m, {10.0, 7.246e-2});
  }
}

TEST_CASE("C14 aleatoire - moyenne et variance a travers entites et pas",
          "[core][aleatoire][C14]") {
  SECTION("C14 uniforme") {
    const Moments m = measure_across(0.5, [](RandomStream& f) { return f.uniform(); });
    check_mean(m, {0.5, 1.443e-3});
    check_variance(m, {one_twelfth, 3.727e-4});
  }
  SECTION("C14 normale(0, 1)") {
    const Moments m = measure_across(0.0, [](RandomStream& f) { return f.normal(0.0, 1.0); });
    check_mean(m, {0.0, 5.000e-3});
    check_variance(m, {1.0, 7.071e-3});
  }
  SECTION("C14 poisson(3)") {
    const Moments m = measure_across(3.0, [](RandomStream& f) { return f.poisson(3.0); });
    check_mean(m, {3.0, 8.660e-3});
    check_variance(m, {3.0, 2.291e-2});
  }
}

// --- C15 : forme des lois (table K) -------------------------------------------------------------

namespace {

/// Khi-deux de 10^6 tirages rangés en classes par `classify` (rang de classe, ou un rang trop grand
/// pour une valeur hors du domaine, comptée comme anomalie).
template <class Classify>
double chi_squared(std::uint64_t row, const std::vector<double>& probabilities, Classify classify) {
  RandomStream stream = row_stream(row);
  std::vector<std::size_t> counts(probabilities.size(), 0);
  std::size_t anomalies = 0;
  for (std::size_t i = 0; i < one_million; ++i) {
    const std::size_t bin = classify(stream);
    if (bin < counts.size()) {
      ++counts[bin];
    } else {
      ++anomalies;
    }
  }
  REQUIRE(anomalies == 0U);
  double probability_sum = 0.0;
  double statistic = 0.0;
  for (std::size_t c = 0; c < counts.size(); ++c) {
    const double expected = static_cast<double>(one_million) * probabilities[c];
    REQUIRE(expected > 5.0);
    const double deviation = static_cast<double>(counts[c]) - expected;
    statistic += deviation * deviation / expected;
    probability_sum += probabilities[c];
  }
  REQUIRE(std::abs(probability_sum - 1.0) < 1e-12);
  return statistic;
}

std::vector<double> equal_bins(std::size_t count) {
  return std::vector<double>(count, 1.0 / static_cast<double>(count));
}

/// Loi de Poisson : probabilités de 0 à dernier, puis de « dernier + 1 ou plus ».
std::vector<double> poisson_bins(double mean, std::size_t last) {
  std::vector<double> probabilities;
  double p = std::exp(-mean);
  double sum = 0.0;
  for (std::size_t x = 0; x <= last; ++x) {
    if (x > 0) {
      p = p * mean / static_cast<double>(x);
    }
    probabilities.push_back(p);
    sum += p;
  }
  probabilities.push_back(1.0 - sum);
  return probabilities;
}

/// Plus grand écart entre la répartition empirique de 10^5 tirages et la répartition théorique.
template <class Draw, class Cdf>
double kolmogorov_smirnov(std::uint64_t row, Draw draw, Cdf cdf) {
  constexpr std::size_t count = 100000;
  RandomStream stream = row_stream(row);
  std::vector<double> x;
  x.reserve(count);
  std::size_t anomalies = 0;
  for (std::size_t i = 0; i < count; ++i) {
    x.push_back(draw(stream));
    if (!std::isfinite(x.back())) {
      ++anomalies;
    }
  }
  REQUIRE(anomalies == 0U);  // un NaN rendrait le tri indéfini
  std::sort(x.begin(), x.end());
  const auto n = static_cast<double>(count);
  double deviation = 0.0;
  for (std::size_t i = 0; i < count; ++i) {
    const double theoretical = cdf(x[i]);
    const double before = static_cast<double>(i) / n;
    const double after = static_cast<double>(i + 1) / n;
    deviation = std::max({deviation, theoretical - before, after - theoretical});
  }
  return deviation;
}

constexpr double ks_threshold = 8.52e-3;

}  // namespace

TEST_CASE("C15 aleatoire - khi-deux des entiers", "[core][aleatoire][C15]") {
  SECTION("C15 pas 20 : entier(6)") {
    const double k = chi_squared(20, equal_bins(6),
                                 [](RandomStream& f) { return std::size_t{f.uniform_int(6)}; });
    CHECK(k < 35.89);
  }
  SECTION("C15 pas 21 : entier(100)") {
    const double k = chi_squared(21, equal_bins(100),
                                 [](RandomStream& f) { return std::size_t{f.uniform_int(100)}; });
    CHECK(k > 45.8);
    CHECK(k < 180.79);
  }
}

TEST_CASE("C15 aleatoire - khi-deux de l uniforme", "[core][aleatoire][C15]") {
  const double k = chi_squared(22, equal_bins(256), [](RandomStream& f) {
    const double u = f.uniform();
    return u >= 0.0 && u < 1.0 ? static_cast<std::size_t>(u * 256.0) : std::size_t{256};
  });
  CHECK(k > 161.7);
  CHECK(k < 377.08);
}

TEST_CASE("C15 aleatoire - khi-deux de poisson", "[core][aleatoire][C15]") {
  SECTION("C15 pas 23 : poisson(3), classes 0 à 11 et 12 ou plus") {
    const double k = chi_squared(23, poisson_bins(3.0, 11), [](RandomStream& f) {
      return std::min(std::size_t{f.poisson(3.0)}, std::size_t{12});
    });
    CHECK(k < 50.83);
  }
  SECTION("C15 pas 24 : poisson(10), classes 0 à 24 et 25 ou plus") {
    const double k = chi_squared(24, poisson_bins(10.0, 24), [](RandomStream& f) {
      return std::min(std::size_t{f.poisson(10.0)}, std::size_t{25});
    });
    CHECK(k < 73.89);
  }
}

TEST_CASE("C15 aleatoire - Kolmogorov-Smirnov des lois continues", "[core][aleatoire][C15]") {
  SECTION("C15 pas 25 : uniforme") {
    const double d = kolmogorov_smirnov(
        25, [](RandomStream& f) { return f.uniform(); }, [](double x) { return x; });
    CHECK(d < ks_threshold);
  }
  SECTION("C15 pas 26 : normale(0, 1)") {
    const double d = kolmogorov_smirnov(
        26, [](RandomStream& f) { return f.normal(0.0, 1.0); },
        [](double x) { return 0.5 * std::erfc(-x / std::numbers::sqrt2); });
    CHECK(d < ks_threshold);
  }
  SECTION("C15 pas 27 : exponentielle(1)") {
    const double d = kolmogorov_smirnov(
        27, [](RandomStream& f) { return f.exponential(1.0); },
        [](double x) { return 1.0 - std::exp(-x); });
    CHECK(d < ks_threshold);
  }
}
