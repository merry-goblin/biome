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

#include "alife/core/aleatoire.hpp"
#include "alife/core/identifiant.hpp"
#include "outils_aleatoire.hpp"

namespace {

using alife::core::Aleatoire;
using alife::core::FluxAleatoire;
using alife::core::IdEntite;
using alife::core::NumeroPas;
using alife::core::Usage;
using alife::core::tests::ouvrir;

constexpr std::size_t un_million = 1000000;

/// Flux des tables S et K : graine 20261222, entité 1, usage Essai, pas = numéro de la ligne.
FluxAleatoire flux_de_la_ligne(std::uint64_t ligne) {
  return ouvrir({20261222, 1, Usage::Essai, ligne, 0});
}

/// Somme et somme des carrés des écarts à une valeur de référence, en double.
class Moments {
 public:
  explicit Moments(double centre) : centre_{centre} {}

  void ajouter(double x) {
    const double ecart = x - centre_;
    somme_ += ecart;
    somme_des_carres_ += ecart * ecart;
    nombre_ += 1.0;
  }

  double nombre() const { return nombre_; }
  double moyenne() const { return centre_ + somme_ / nombre_; }

  /// Variance empirique, diviseur N - 1.
  double variance() const {
    return (somme_des_carres_ - somme_ * somme_ / nombre_) / (nombre_ - 1.0);
  }

 private:
  double centre_;
  double somme_{};
  double somme_des_carres_{};
  double nombre_{};
};

/// Une valeur attendue et sa tolérance (5 écarts-types).
struct Attendu {
  double valeur;
  double tolerance;
};

/// Un NaN rend la comparaison fausse, donc fait échouer le test.
void verifier_moyenne(const Moments& moments, Attendu attendu) {
  REQUIRE(moments.nombre() == 1.0e6);
  const double moyenne = moments.moyenne();
  CAPTURE(moyenne, attendu.valeur, attendu.tolerance);
  CHECK(std::abs(moyenne - attendu.valeur) <= attendu.tolerance);
}

void verifier_variance(const Moments& moments, Attendu attendu) {
  const double variance = moments.variance();
  CAPTURE(variance, attendu.valeur, attendu.tolerance);
  CHECK(std::abs(variance - attendu.valeur) <= attendu.tolerance);
}

/// 10^6 tirages successifs du flux de la ligne.
template <class Tirer>
Moments mesurer(std::uint64_t ligne, double centre, Tirer tirer) {
  FluxAleatoire flux = flux_de_la_ligne(ligne);
  Moments moments{centre};
  for (std::size_t i = 0; i < un_million; ++i) {
    moments.ajouter(static_cast<double>(tirer(flux)));
  }
  return moments;
}

/// Second parcours : premier tirage de chacun des flux des entités 1 à 1 000 et des pas 0 à 999.
template <class Tirer>
Moments mesurer_a_travers(double centre, Tirer tirer) {
  const Aleatoire aleatoire{20261223};
  Moments moments{centre};
  for (std::uint64_t entite = 1; entite <= 1000; ++entite) {
    for (std::uint64_t pas = 0; pas < 1000; ++pas) {
      FluxAleatoire flux = aleatoire.flux(IdEntite{entite}, Usage::Essai, NumeroPas{pas});
      moments.ajouter(static_cast<double>(tirer(flux)));
    }
  }
  return moments;
}

constexpr double un_douzieme = 1.0 / 12.0;

}  // namespace

// --- C14 : moyenne et variance (table S) --------------------------------------------------------

TEST_CASE("C14 aleatoire - moyenne et variance - uniformes", "[core][aleatoire][C14]") {
  SECTION("C14 ligne 1 : uniforme") {
    const Moments m = mesurer(1, 0.5, [](FluxAleatoire& f) { return f.uniforme(); });
    verifier_moyenne(m, {0.5, 1.443e-3});
    verifier_variance(m, {un_douzieme, 3.727e-4});
  }
  SECTION("C14 ligne 2 : uniformef") {
    const Moments m = mesurer(2, 0.5, [](FluxAleatoire& f) { return f.uniformef(); });
    verifier_moyenne(m, {0.5, 1.443e-3});
    verifier_variance(m, {un_douzieme, 3.727e-4});
  }
}

TEST_CASE("C14 aleatoire - moyenne et variance - entiers", "[core][aleatoire][C14]") {
  SECTION("C14 ligne 3 : entier(6)") {
    const Moments m = mesurer(3, 2.5, [](FluxAleatoire& f) { return f.entier(6); });
    verifier_moyenne(m, {2.5, 8.539e-3});
    verifier_variance(m, {35.0 / 12.0, 1.247e-2});
  }
  SECTION("C14 ligne 4 : entier(1000)") {
    const Moments m = mesurer(4, 499.5, [](FluxAleatoire& f) { return f.entier(1000); });
    // NOLINTNEXTLINE(modernize-use-std-numbers) : tolérance de la table S, sans rapport avec log2e
    verifier_moyenne(m, {499.5, 1.443});
    verifier_variance(m, {83333.25, 372.7});
  }
  SECTION("C14 ligne 5 : entier(2^31 + 1) divisé par 2^31") {
    const Moments m = mesurer(5, 0.5, [](FluxAleatoire& f) {
      return static_cast<double>(f.entier(0x80000001U)) * 0x1p-31;
    });
    verifier_moyenne(m, {0.5, 1.443e-3});
    verifier_variance(m, {un_douzieme, 3.727e-4});
  }
}

TEST_CASE("C14 aleatoire - moyenne - bernoulli", "[core][aleatoire][C14]") {
  SECTION("C14 ligne 6 : bernoulli(0,01)") {
    const Moments m =
        mesurer(6, 0.01, [](FluxAleatoire& f) { return f.bernoulli(0.01) ? 1.0 : 0.0; });
    verifier_moyenne(m, {0.01, 4.975e-4});
  }
  SECTION("C14 ligne 7 : bernoulli(0,3)") {
    const Moments m =
        mesurer(7, 0.3, [](FluxAleatoire& f) { return f.bernoulli(0.3) ? 1.0 : 0.0; });
    verifier_moyenne(m, {0.3, 2.291e-3});
  }
}

TEST_CASE("C14 aleatoire - moyenne et variance - normales", "[core][aleatoire][C14]") {
  SECTION("C14 ligne 8 : normale(0, 1)") {
    const Moments m = mesurer(8, 0.0, [](FluxAleatoire& f) { return f.normale(0.0, 1.0); });
    verifier_moyenne(m, {0.0, 5.000e-3});
    verifier_variance(m, {1.0, 7.071e-3});
  }
  SECTION("C14 ligne 9 : normale(10, 0,5)") {
    const Moments m = mesurer(9, 10.0, [](FluxAleatoire& f) { return f.normale(10.0, 0.5); });
    verifier_moyenne(m, {10.0, 2.500e-3});
    verifier_variance(m, {0.25, 1.768e-3});
  }
}

TEST_CASE("C14 aleatoire - moyenne et variance - exponentielles", "[core][aleatoire][C14]") {
  SECTION("C14 ligne 10 : exponentielle(1)") {
    const Moments m = mesurer(10, 1.0, [](FluxAleatoire& f) { return f.exponentielle(1.0); });
    verifier_moyenne(m, {1.0, 5.000e-3});
    verifier_variance(m, {1.0, 1.414e-2});
  }
  SECTION("C14 ligne 11 : exponentielle(4)") {
    const Moments m = mesurer(11, 0.25, [](FluxAleatoire& f) { return f.exponentielle(4.0); });
    verifier_moyenne(m, {0.25, 1.250e-3});
    verifier_variance(m, {0.0625, 8.839e-4});
  }
}

TEST_CASE("C14 aleatoire - moyenne et variance - poisson", "[core][aleatoire][C14]") {
  SECTION("C14 ligne 12 : poisson(0,1)") {
    const Moments m = mesurer(12, 0.1, [](FluxAleatoire& f) { return f.poisson(0.1); });
    verifier_moyenne(m, {0.1, 1.581e-3});
    verifier_variance(m, {0.1, 1.732e-3});
  }
  SECTION("C14 ligne 13 : poisson(3)") {
    const Moments m = mesurer(13, 3.0, [](FluxAleatoire& f) { return f.poisson(3.0); });
    verifier_moyenne(m, {3.0, 8.660e-3});
    verifier_variance(m, {3.0, 2.291e-2});
  }
  SECTION("C14 ligne 14 : poisson(10)") {
    const Moments m = mesurer(14, 10.0, [](FluxAleatoire& f) { return f.poisson(10.0); });
    verifier_moyenne(m, {10.0, 1.581e-2});
    verifier_variance(m, {10.0, 7.246e-2});
  }
}

TEST_CASE("C14 aleatoire - moyenne et variance a travers entites et pas",
          "[core][aleatoire][C14]") {
  SECTION("C14 uniforme") {
    const Moments m = mesurer_a_travers(0.5, [](FluxAleatoire& f) { return f.uniforme(); });
    verifier_moyenne(m, {0.5, 1.443e-3});
    verifier_variance(m, {un_douzieme, 3.727e-4});
  }
  SECTION("C14 normale(0, 1)") {
    const Moments m = mesurer_a_travers(0.0, [](FluxAleatoire& f) { return f.normale(0.0, 1.0); });
    verifier_moyenne(m, {0.0, 5.000e-3});
    verifier_variance(m, {1.0, 7.071e-3});
  }
  SECTION("C14 poisson(3)") {
    const Moments m = mesurer_a_travers(3.0, [](FluxAleatoire& f) { return f.poisson(3.0); });
    verifier_moyenne(m, {3.0, 8.660e-3});
    verifier_variance(m, {3.0, 2.291e-2});
  }
}

// --- C15 : forme des lois (table K) -------------------------------------------------------------

namespace {

/// Khi-deux de 10^6 tirages rangés en classes par `classer` (rang de classe, ou un rang trop grand
/// pour une valeur hors du domaine, comptée comme anomalie).
template <class Classer>
double khi_deux(std::uint64_t ligne, const std::vector<double>& probabilites, Classer classer) {
  FluxAleatoire flux = flux_de_la_ligne(ligne);
  std::vector<std::size_t> effectifs(probabilites.size(), 0);
  std::size_t anomalies = 0;
  for (std::size_t i = 0; i < un_million; ++i) {
    const std::size_t classe = classer(flux);
    if (classe < effectifs.size()) {
      ++effectifs[classe];
    } else {
      ++anomalies;
    }
  }
  REQUIRE(anomalies == 0U);
  double somme_des_probabilites = 0.0;
  double statistique = 0.0;
  for (std::size_t c = 0; c < effectifs.size(); ++c) {
    const double attendu = static_cast<double>(un_million) * probabilites[c];
    REQUIRE(attendu > 5.0);
    const double ecart = static_cast<double>(effectifs[c]) - attendu;
    statistique += ecart * ecart / attendu;
    somme_des_probabilites += probabilites[c];
  }
  REQUIRE(std::abs(somme_des_probabilites - 1.0) < 1e-12);
  return statistique;
}

std::vector<double> classes_egales(std::size_t nombre) {
  return std::vector<double>(nombre, 1.0 / static_cast<double>(nombre));
}

/// Loi de Poisson : probabilités de 0 à dernier, puis de « dernier + 1 ou plus ».
std::vector<double> classes_de_poisson(double moyenne, std::size_t dernier) {
  std::vector<double> probabilites;
  double p = std::exp(-moyenne);
  double somme = 0.0;
  for (std::size_t x = 0; x <= dernier; ++x) {
    if (x > 0) {
      p = p * moyenne / static_cast<double>(x);
    }
    probabilites.push_back(p);
    somme += p;
  }
  probabilites.push_back(1.0 - somme);
  return probabilites;
}

/// Plus grand écart entre la répartition empirique de 10^5 tirages et la répartition théorique.
template <class Tirer, class Repartition>
double kolmogorov_smirnov(std::uint64_t ligne, Tirer tirer, Repartition repartition) {
  constexpr std::size_t nombre = 100000;
  FluxAleatoire flux = flux_de_la_ligne(ligne);
  std::vector<double> x;
  x.reserve(nombre);
  std::size_t anomalies = 0;
  for (std::size_t i = 0; i < nombre; ++i) {
    x.push_back(tirer(flux));
    if (!std::isfinite(x.back())) {
      ++anomalies;
    }
  }
  REQUIRE(anomalies == 0U);  // un NaN rendrait le tri indéfini
  std::sort(x.begin(), x.end());
  const auto n = static_cast<double>(nombre);
  double ecart = 0.0;
  for (std::size_t i = 0; i < nombre; ++i) {
    const double theorique = repartition(x[i]);
    const double avant = static_cast<double>(i) / n;
    const double apres = static_cast<double>(i + 1) / n;
    ecart = std::max({ecart, theorique - avant, apres - theorique});
  }
  return ecart;
}

constexpr double seuil_ks = 8.52e-3;

}  // namespace

TEST_CASE("C15 aleatoire - khi-deux des entiers", "[core][aleatoire][C15]") {
  SECTION("C15 pas 20 : entier(6)") {
    const double k =
        khi_deux(20, classes_egales(6), [](FluxAleatoire& f) { return std::size_t{f.entier(6)}; });
    CHECK(k < 35.89);
  }
  SECTION("C15 pas 21 : entier(100)") {
    const double k = khi_deux(21, classes_egales(100),
                              [](FluxAleatoire& f) { return std::size_t{f.entier(100)}; });
    CHECK(k > 45.8);
    CHECK(k < 180.79);
  }
}

TEST_CASE("C15 aleatoire - khi-deux de l uniforme", "[core][aleatoire][C15]") {
  const double k = khi_deux(22, classes_egales(256), [](FluxAleatoire& f) {
    const double u = f.uniforme();
    return u >= 0.0 && u < 1.0 ? static_cast<std::size_t>(u * 256.0) : std::size_t{256};
  });
  CHECK(k > 161.7);
  CHECK(k < 377.08);
}

TEST_CASE("C15 aleatoire - khi-deux de poisson", "[core][aleatoire][C15]") {
  SECTION("C15 pas 23 : poisson(3), classes 0 à 11 et 12 ou plus") {
    const double k = khi_deux(23, classes_de_poisson(3.0, 11), [](FluxAleatoire& f) {
      return std::min(std::size_t{f.poisson(3.0)}, std::size_t{12});
    });
    CHECK(k < 50.83);
  }
  SECTION("C15 pas 24 : poisson(10), classes 0 à 24 et 25 ou plus") {
    const double k = khi_deux(24, classes_de_poisson(10.0, 24), [](FluxAleatoire& f) {
      return std::min(std::size_t{f.poisson(10.0)}, std::size_t{25});
    });
    CHECK(k < 73.89);
  }
}

TEST_CASE("C15 aleatoire - Kolmogorov-Smirnov des lois continues", "[core][aleatoire][C15]") {
  SECTION("C15 pas 25 : uniforme") {
    const double d = kolmogorov_smirnov(
        25, [](FluxAleatoire& f) { return f.uniforme(); }, [](double x) { return x; });
    CHECK(d < seuil_ks);
  }
  SECTION("C15 pas 26 : normale(0, 1)") {
    const double d = kolmogorov_smirnov(
        26, [](FluxAleatoire& f) { return f.normale(0.0, 1.0); },
        [](double x) { return 0.5 * std::erfc(-x / std::numbers::sqrt2); });
    CHECK(d < seuil_ks);
  }
  SECTION("C15 pas 27 : exponentielle(1)") {
    const double d = kolmogorov_smirnov(
        27, [](FluxAleatoire& f) { return f.exponentielle(1.0); },
        [](double x) { return 1.0 - std::exp(-x); });
    CHECK(d < seuil_ks);
  }
}
