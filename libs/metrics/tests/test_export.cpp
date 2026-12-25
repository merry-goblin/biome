// SPDX-License-Identifier: MIT
// Fichiers écrits par exporter (tranche T0.10) : textes exacts (C6), nombres en texte (C7), mêmes
// octets partout (C9), dossier et disque (C10). Valeurs attendues : tables X, N et E de la fiche de
// tranche, section 1. La relecture contre le schéma (C8) est dans test_relecture.cpp.

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <latch>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/evenements.hpp"
#include "alife/metrics/export.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "outils_metrics.hpp"

#if defined(__linux__)
#include <csignal>
#include <sys/resource.h>
#endif

namespace {

using namespace alife::metrics::tests;
using alife::metrics::Evenements;
using alife::metrics::exporter;
using alife::metrics::Registre;
using alife::metrics::Serie;

}  // namespace

// --- C6 : textes exacts -------------------------------------------------------------------------

TEST_CASE("C6 T10 - table X octet par octet", "[metrics][export][C6]") {
  const DossierTemporaire temporaire;
  SECTION("les cinq fichiers et aucun autre") {
    Registre registre{fenetres_table_x};
    remplir_table_x(registre);
    const std::filesystem::path dossier = temporaire.chemin() / "essai" / "42";  // parents à créer
    exporter(registre, dossier);
    CHECK(ecart_avec_table_x(dossier) == "");
  }
  SECTION("registre vide") {
    const Registre registre;
    exporter(registre, temporaire.chemin() / "vide");
    const Contenu attendu{{"schema.csv", std::string{premiere_ligne_du_schema}}};
    CHECK(difference(contenu_de(temporaire.chemin() / "vide"), attendu) == "");
  }
}

// --- C7 : nombres en texte ----------------------------------------------------------------------

TEST_CASE("C7 T10 - table N", "[metrics][export][C7]") {
  struct Ligne {
    double valeur;
    const char* texte;
  };
  using Limites = std::numeric_limits<double>;
  const std::vector<Ligne> table{
      {0.0, "0"},
      {-0.0, "0"},
      {1.0, "1"},
      {-1.5, "-1.5"},
      {0.1, "0.1"},
      {0.1 + 0.2, "0.30000000000000004"},
      {1.0 / 3.0, "0.3333333333333333"},
      {0.0001, "0.0001"},
      {0.00001, "1e-05"},
      {123456.0, "123456"},
      {999999.5, "999999.5"},
      {1000000.0, "1e+06"},
      {1234567.0, "1.234567e+06"},
      {240000000.0, "2.4e+08"},
      {9007199254740993.0, "9.007199254740992e+15"},
      {1e23, "1e+23"},
      {(Limites::max)(), "1.7976931348623157e+308"},
      {(Limites::min)(), "2.2250738585072014e-308"},
      {Limites::denorm_min(), "5e-324"},
      {infini, "inf"},
      {-infini, "-inf"},
      {nan_positif, "nan"},
      {nan_negatif(), "nan"},
  };
  Registre registre;
  Evenements& nombres = registre.ajouter_evenements(
      {.nom = "nombre",
       .description = "table N",
       .champs = {{.nom = "valeur", .unite = "1", .description = "valeur"}}});
  // Les mêmes, une par fenêtre : moyenne, minimum et maximum s'écrivent comme eux.
  Serie& serie = registre.ajouter_serie(
      {.nom = "nombre", .unite = "1", .description = "table N", .periode = Pas{1}});
  std::string evenements_attendus = "t_us,entite,valeur\n";
  std::string serie_attendue = "debut_us,fin_us,nombre,moyenne,minimum,maximum\n";
  std::int64_t instant = 0;
  for (const Ligne& ligne : table) {
    const std::string nombre = ligne.texte;
    nombres.noter(Instant{instant}, IdEntite{}, {ligne.valeur});
    serie.mesurer(Instant{instant}, ligne.valeur);
    const std::string debut = std::to_string(instant);
    ++instant;
    evenements_attendus += debut + ",0," + nombre + "\n";
    serie_attendue +=
        debut + "," + std::to_string(instant) + ",1," + nombre + "," + nombre + "," + nombre + "\n";
  }
  // Plus grande date et plus grand identifiant : des entiers, écrits en entier. La fin de la
  // dernière fenêtre est ramenée au dernier instant.
  const Instant dernier{(std::numeric_limits<std::int64_t>::max)()};
  nombres.noter(dernier, IdEntite{(std::numeric_limits<std::uint64_t>::max)()}, {0.0});
  serie.mesurer(dernier, 0.0);
  evenements_attendus += "9223372036854775807,18446744073709551615,0\n";
  serie_attendue += "9223372036854775807,9223372036854775807,1,0,0,0\n";

  const DossierTemporaire temporaire;
  exporter(registre, temporaire.chemin() / "nombres");
  Contenu obtenu = contenu_de(temporaire.chemin() / "nombres");
  obtenu.erase("schema.csv");
  const Contenu attendu{{"evenements_nombre.csv", evenements_attendus},
                        {"serie_nombre.csv", serie_attendue}};
  CHECK(difference(obtenu, attendu) == "");
}

// --- C9 : mêmes octets --------------------------------------------------------------------------

namespace {

/// Écriture des nombres à la française : virgule décimale, espace entre les milliers.
class PonctuationFrancaise final : public std::numpunct<char> {
 public:
  /// Jamais détruite par une « locale » (argument 1) : elle appartient au test.
  PonctuationFrancaise() : std::numpunct<char>{1} {}
  ~PonctuationFrancaise() override = default;

 protected:
  char do_decimal_point() const override { return ','; }
  char do_thousands_sep() const override { return ' '; }
  std::string do_grouping() const override { return "\3"; }
};

/// Change la « locale » globale du programme ; remet l'ancienne à la fin, même après une erreur.
class LocaleGlobale {
 public:
  explicit LocaleGlobale(const std::locale& nouvelle) : ancienne_{std::locale::global(nouvelle)} {}
  LocaleGlobale(const LocaleGlobale&) = delete;
  LocaleGlobale& operator=(const LocaleGlobale&) = delete;
  LocaleGlobale(LocaleGlobale&&) = delete;
  LocaleGlobale& operator=(LocaleGlobale&&) = delete;
  ~LocaleGlobale() { std::locale::global(ancienne_); }

 private:
  std::locale ancienne_;
};

/// 1234,5 écrit par un flux ordinaire, donc selon la « locale » globale.
std::string temoin_de_locale() {
  std::ostringstream flux;
  flux << 1234.5;
  return flux.str();
}

/// Premier octet qui n'est ni LF ni de l'ASCII imprimable, ou dernière ligne sans LF ; vide sinon.
std::string octet_interdit(const std::filesystem::path& dossier) {
  for (const auto& [nom, octets] : contenu_de(dossier)) {
    for (const char octet : octets) {
      if (octet != '\n' && (octet < ' ' || octet > '~')) {
        return nom + " : octet " + std::to_string(static_cast<unsigned char>(octet));
      }
    }
    if (octets.empty() || octets.back() != '\n') {
      return nom + " : derniere ligne sans fin";
    }
  }
  return {};
}

}  // namespace

TEST_CASE("C9 T10 - memes octets a chaque export", "[metrics][export][C9]") {
  const DossierTemporaire temporaire;
  const std::filesystem::path& racine = temporaire.chemin();
  Registre registre{fenetres_table_x};
  remplir_table_x(registre);

  exporter(registre, racine / "premier");
  exporter(registre, racine / "second");
  CHECK(ecart_avec_table_x(racine / "premier") == "");
  CHECK(ecart_avec_table_x(racine / "second") == "");
  CHECK(octet_interdit(racine / "premier") == "");

  const PonctuationFrancaise ponctuation;
  std::string avant;
  std::string apres;
  Erreur erreur = Erreur::Aucune;
  {
    const LocaleGlobale francaise{std::locale{std::locale::classic(), &ponctuation}};
    avant = temoin_de_locale();
    erreur = erreur_de([&] { exporter(registre, racine / "troisieme"); });
    apres = temoin_de_locale();
  }
  CHECK(avant == "1 234,5");  // le réglage du test agit bien
  CHECK(apres == "1 234,5");  // et l'export n'y a pas touché
  CHECK(erreur == Erreur::Aucune);
  CHECK(ecart_avec_table_x(racine / "troisieme") == "");
}

TEST_CASE("C9 T10 - quatre registres dans quatre threads", "[metrics][export][C9]") {
  constexpr std::size_t nb_threads = 4;
  constexpr int tours = 5;
  const DossierTemporaire temporaire;
  std::array<std::string, nb_threads> ecarts{};
  std::array<int, nb_threads> exports{};
  {
    std::latch depart{static_cast<std::ptrdiff_t>(nb_threads)};
    std::vector<std::jthread> threads;
    for (std::size_t numero = 0; numero < nb_threads; ++numero) {
      threads.emplace_back([&, numero] {
        depart.arrive_and_wait();
        // Une erreur qui sortirait d'ici arrêterait tout le programme.
        try {
          for (int tour = 0; tour < tours && ecarts[numero].empty(); ++tour) {
            const std::filesystem::path dossier =
                temporaire.chemin() / std::to_string(numero) / std::to_string(tour);
            Registre registre{fenetres_table_x};
            remplir_table_x(registre);
            exporter(registre, dossier);
            ecarts[numero] = ecart_avec_table_x(dossier);
            ++exports[numero];
          }
        } catch (const std::exception& erreur) {
          ecarts[numero] = std::string{"erreur : "} + erreur.what();
        }
      });
    }
  }
  for (std::size_t numero = 0; numero < nb_threads; ++numero) {
    INFO("thread " << numero);
    CHECK(ecarts[numero] == "");
    CHECK(exports[numero] == tours);
  }
}

// --- C10 : dossier et disque --------------------------------------------------------------------

TEST_CASE("C10 T10 - dossiers refuses ou acceptes", "[metrics][export][C10]") {
  const DossierTemporaire temporaire;
  const std::filesystem::path& racine = temporaire.chemin();
  Registre registre{fenetres_table_x};
  remplir_table_x(registre);
  const auto exporter_vers = [&](const std::filesystem::path& dossier) {
    return refus_de([&] { exporter(registre, dossier); });
  };

  SECTION("dossier occupe par un fichier etranger") {
    std::filesystem::create_directory(racine / "occupe");
    ecrire(racine / "occupe" / "notes.txt", "a garder");
    const Refus refus = exporter_vers(racine / "occupe");
    CHECK(refus.type == Erreur::Fichier);
    CHECK((refus.code == std::errc::directory_not_empty));
    CHECK((refus.en_cause == racine / "occupe"));
    CHECK(difference(contenu_de(racine / "occupe"), {{"notes.txt", "a garder"}}) == "");
    // Un dossier qui n'a qu'un sous-dossier est occupé lui aussi.
    CHECK((exporter_vers(racine).code == std::errc::directory_not_empty));
    CHECK(difference(contenu_de(racine), {{"occupe", "un dossier"}}) == "");
  }
  SECTION("dossier d un export precedent") {
    CHECK(exporter_vers(racine / "export").type == Erreur::Aucune);
    const Registre vide;  // écrirait un autre schema.csv
    const Refus refus = refus_de([&] { exporter(vide, racine / "export"); });
    CHECK(refus.type == Erreur::Fichier);
    CHECK((refus.code == std::errc::directory_not_empty));
    CHECK((refus.en_cause == racine / "export"));
    CHECK(ecart_avec_table_x(racine / "export") == "");
  }
  SECTION("fichier a la place du dossier ou de son parent") {
    ecrire(racine / "vide", "");
    ecrire(racine / "plein", "a garder");
    for (const std::filesystem::path& dossier :
         {racine / "vide", racine / "plein", racine / "plein" / "42"}) {
      INFO(dossier.filename().string());
      const Refus refus = exporter_vers(dossier);
      CHECK(refus.type == Erreur::Fichier);
      CHECK_FALSE((refus.code == std::errc::directory_not_empty));
      CHECK((refus.en_cause == dossier));
    }
    CHECK(difference(contenu_de(racine), {{"vide", ""}, {"plein", "a garder"}}) == "");
  }
  // Après l'erreur, le même registre s'exporte ailleurs : ici, dans un dossier existant et vide.
  std::filesystem::create_directory(racine / "ailleurs");
  CHECK(exporter_vers(racine / "ailleurs").type == Erreur::Aucune);
  CHECK(ecart_avec_table_x(racine / "ailleurs") == "");
}

#if defined(__linux__)
namespace {

/// Limite la taille des fichiers que ce programme peut écrire, comme un disque plein. Aucune
/// assertion pendant ce temps : elle pourrait écrire elle aussi.
class LimiteDeTaille {
 public:
  explicit LimiteDeTaille(rlim_t octets) : ancien_signal_{std::signal(SIGXFSZ, SIG_IGN)} {
    getrlimit(RLIMIT_FSIZE, &ancienne_);
    const rlimit nouvelle{octets, ancienne_.rlim_max};
    setrlimit(RLIMIT_FSIZE, &nouvelle);
  }
  LimiteDeTaille(const LimiteDeTaille&) = delete;
  LimiteDeTaille& operator=(const LimiteDeTaille&) = delete;
  LimiteDeTaille(LimiteDeTaille&&) = delete;
  LimiteDeTaille& operator=(LimiteDeTaille&&) = delete;
  ~LimiteDeTaille() {
    setrlimit(RLIMIT_FSIZE, &ancienne_);
    static_cast<void>(std::signal(SIGXFSZ, ancien_signal_));
  }

 private:
  void (*ancien_signal_)(int);
  rlimit ancienne_{};
};

}  // namespace

TEST_CASE("C10 T10 - disque plein", "[metrics][export][C10]") {
  const DossierTemporaire temporaire;
  Registre registre{fenetres_table_x};
  remplir_table_x(registre);
  // Avec 0 octet, aucun fichier ne s'écrit. Avec 100, tous sauf schema.csv.
  for (const rlim_t octets : {rlim_t{0}, rlim_t{100}}) {
    INFO(octets << " octets au plus par fichier");
    const std::filesystem::path dossier = temporaire.chemin() / std::to_string(octets);
    Refus refus;
    {
      const LimiteDeTaille limite{octets};
      refus = refus_de([&] { exporter(registre, dossier); });
    }
    CHECK(refus.type == Erreur::Fichier);
    CHECK((refus.en_cause.parent_path() == dossier));
    REQUIRE(std::filesystem::is_directory(dossier));
    CHECK_FALSE(contenu_de(dossier).contains("schema.csv"));
  }
  const std::filesystem::path ailleurs = temporaire.chemin() / "ailleurs";
  CHECK(erreur_de([&] { exporter(registre, ailleurs); }) == Erreur::Aucune);
  CHECK(ecart_avec_table_x(ailleurs) == "");

  // Un fichier de mesures dépasse, seul dans son registre, alors que schema.csv tiendrait. Deux
  // tailles, car le texte attend dans un tampon : l'erreur peut n'apparaître qu'à la fermeture (500
  // lignes) ou dès l'écriture (20 000).
  const auto verifier = [&](const Registre& plein, const std::string& nom) {
    const DossierTemporaire a_part;
    const std::filesystem::path dossier = a_part.chemin() / "limite";
    Refus refus;
    {
      const LimiteDeTaille limite{1000};
      refus = refus_de([&] { exporter(plein, dossier); });
    }
    CHECK(refus.type == Erreur::Fichier);
    CHECK((refus.en_cause == dossier / nom));
    REQUIRE(std::filesystem::is_directory(dossier));
    CHECK_FALSE(contenu_de(dossier).contains("schema.csv"));
    // Sans limite, tout s'écrit, et schema.csv tient bien en 1 000 octets.
    const std::filesystem::path complet = a_part.chemin() / "complet";
    CHECK(erreur_de([&] { exporter(plein, complet); }) == Erreur::Aucune);
    CHECK(lire(complet / nom).size() > 1000);
    CHECK(lire(complet / "schema.csv").starts_with(premiere_ligne_du_schema));
    CHECK(lire(complet / "schema.csv").size() < 1000);
  };
  for (const std::int64_t lignes : {500, 20'000}) {
    INFO(lignes << " lignes");
    Registre une_serie{20'000};
    Serie& longue = une_serie.ajouter_serie(
        {.nom = "longue", .unite = "1", .description = "essai", .periode = Pas{1}});
    Registre un_type;
    Evenements& nombreux =
        un_type.ajouter_evenements({.nom = "nombreux", .description = "sans champ"});
    for (std::int64_t instant = 0; instant < lignes; ++instant) {
      longue.mesurer(Instant{instant}, 0.5);
      nombreux.noter(Instant{instant}, IdEntite{1}, {});
    }
    verifier(une_serie, "serie_longue.csv");
    verifier(un_type, "evenements_nombreux.csv");
  }
}
#endif
