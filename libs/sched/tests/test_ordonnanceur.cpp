// SPDX-License-Identifier: MIT
// Avancement du temps (tranche T0.9) : nombre d'appels (C2), ordre à instant égal (C3), avancer en
// une ou plusieurs fois (C4), inscriptions (C5). Valeurs attendues : tables A, O et E de la fiche
// de tranche, section 1. Les propriétés comparent à une référence naïve, qui essaie tous les
// instants un par un.

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/aleatoire.hpp"
#include "alife/core/temps.hpp"
#include "alife/sched/lots.hpp"
#include "alife/sched/ordonnanceur.hpp"
#include "alife/sched/systeme.hpp"
#include "outils_sched.hpp"

namespace {

using namespace alife::sched::tests;
using alife::sched::Contexte;
using alife::sched::Decoupage;
using alife::sched::Inscription;
using alife::sched::Lot;
using alife::sched::Ordonnanceur;
using alife::sched::Systeme;

/// 2^63 - 1 : dernier instant, plus grande période.
constexpr std::int64_t dernier_instant = (std::numeric_limits<std::int64_t>::max)();

// --- Suite des appels ---------------------------------------------------------------------------

/// Un appel d'une phase d'un système.
struct Appel {
  std::int64_t instant{};
  std::size_t systeme{};  ///< rang d'inscription
  std::uint64_t numero{};
  char phase{};  ///< p, r ou a

  friend bool operator==(const Appel&, const Appel&) = default;
};

using Suite = std::vector<Appel>;

std::string texte(const Appel& appel) {
  return "instant " + std::to_string(appel.instant) + ", systeme " + std::to_string(appel.systeme) +
         ", pas " + std::to_string(appel.numero) + ", phase " + std::string(1, appel.phase);
}

/// Première différence entre deux suites, en clair ; vide si elles sont égales.
std::string difference(const Suite& obtenue, const Suite& attendue) {
  const std::size_t communs = (std::min)(obtenue.size(), attendue.size());
  for (std::size_t rang = 0; rang < communs; ++rang) {
    if (obtenue[rang] != attendue[rang]) {
      return "appel " + std::to_string(rang) + " : obtenu " + texte(obtenue[rang]) + " ; attendu " +
             texte(attendue[rang]);
    }
  }
  if (obtenue.size() != attendue.size()) {
    return std::to_string(obtenue.size()) + " appels au lieu de " + std::to_string(attendue.size());
  }
  return {};
}

/// Système qui note ses appels dans une suite commune.
class Temoin final : public Systeme {
 public:
  Temoin(std::size_t rang, Suite& suite) : rang_{rang}, suite_{&suite} {}

  void preparer(const Contexte& contexte) override { noter(contexte, 'p'); }
  void resoudre(const Contexte& contexte) override { noter(contexte, 'r'); }
  void appliquer(const Contexte& contexte) override { noter(contexte, 'a'); }

 private:
  void noter(const Contexte& contexte, char phase) {
    suite_->push_back(
        {contexte.maintenant().microsecondes(), rang_, contexte.numero().valeur, phase});
  }

  std::size_t rang_;
  Suite* suite_;
};

/// Horloge et priorité d'un système, dans l'ordre des inscriptions.
using Reglage = std::pair<int, int>;

/// Un ordonnanceur et ses témoins.
class Essai {
 public:
  explicit Essai(const std::vector<Reglage>& reglages) {
    for (const auto& [periode, priorite] : reglages) {
      temoins_.push_back(std::make_unique<Temoin>(temoins_.size(), suite_));
      ordonnanceur_.ajouter({.nom = "systeme " + std::to_string(temoins_.size()),
                             .periode = Pas{periode},
                             .priorite = priorite},
                            *temoins_.back());
    }
  }

  Ordonnanceur& ordonnanceur() { return ordonnanceur_; }
  [[nodiscard]] const Suite& suite() const { return suite_; }

 private:
  Suite suite_{};
  std::vector<std::unique_ptr<Temoin>> temoins_{};
  Ordonnanceur ordonnanceur_{1};
};

/// Référence naïve : tous les instants avant `fin`, un par un ; à chacun, toutes les priorités du
/// domaine, puis tous les systèmes dans l'ordre des inscriptions.
Suite suite_naive(const std::vector<Reglage>& reglages, int fin) {
  Suite suite;
  for (int instant = 0; instant < fin; ++instant) {
    for (int priorite = -2; priorite <= 2; ++priorite) {
      for (std::size_t rang = 0; rang < reglages.size(); ++rang) {
        const auto& [periode, sa_priorite] = reglages[rang];
        if (sa_priorite == priorite && instant % periode == 0) {
          for (const char phase : {'p', 'r', 'a'}) {
            suite.push_back({instant, rang, static_cast<std::uint64_t>(instant / periode), phase});
          }
        }
      }
    }
  }
  return suite;
}

/// Zéro à six systèmes, périodes de 1 à 12, priorités de -2 à 2 : beaucoup de priorités égales.
std::vector<Reglage> tirer_reglages() {
  const auto nombre =
      *rc::gen::resize(100, rc::gen::inRange<std::size_t>(0, 7)).as("nombre de systèmes");
  return *rc::gen::container<std::vector<Reglage>>(
              nombre,
              rc::gen::resize(100, rc::gen::pair(rc::gen::inRange(1, 13), rc::gen::inRange(-2, 3))))
              .as("périodes et priorités");
}

int tirer_fin() {
  return *rc::gen::resize(100, rc::gen::inRange(0, 81)).as("fin");
}

}  // namespace

// --- C2 : nombre d'appels -----------------------------------------------------------------------

TEST_CASE("C2 T09 - nombre d appels et numeros de la table A", "[sched][ordonnanceur][C2]") {
  struct Ligne {
    std::int64_t fin;
    std::array<std::uint64_t, 3> appels;
  };
  constexpr std::array<std::int64_t, 3> periodes{250, 10'000, 1'000'000};
  const std::vector<Ligne> table{
      {0, {0, 0, 0}}, {1, {1, 1, 1}}, {1'000'000, {4'000, 100, 1}}, {1'000'001, {4'001, 101, 2}}};
  for (const Ligne& ligne : table) {
    INFO("fin " << ligne.fin);
    std::array<std::uint64_t, 3> appels{};
    int ecarts = 0;  // numéro, instant ou période qui n'est pas celui attendu
    std::vector<std::unique_ptr<SystemeDEssai>> systemes;
    Ordonnanceur ordonnanceur{1};
    for (std::size_t rang = 0; rang < periodes.size(); ++rang) {
      systemes.push_back(std::make_unique<SystemeDEssai>(
          SystemeDEssai::Phases{.dans_preparer = [&, rang](const Contexte& contexte) {
            const std::uint64_t numero = appels[rang]++;
            const auto debut = static_cast<std::int64_t>(numero) * periodes[rang];
            const bool juste = contexte.numero() == NumeroPas{numero} &&
                               contexte.maintenant() == Instant{debut} &&
                               contexte.periode() == Pas{periodes[rang]};
            ecarts += juste ? 0 : 1;
          }}));
      ordonnanceur.ajouter(
          {.nom = "horloge " + std::to_string(rang), .periode = Pas{periodes[rang]}},
          *systemes.back());
    }
    ordonnanceur.avancer_jusqua(Instant{ligne.fin});
    CHECK(appels == ligne.appels);
    CHECK(ecarts == 0);
  }
}

TEST_CASE("C2 T09 - instant de l ordonnanceur pendant un avancement", "[sched][ordonnanceur][C2]") {
  for (const std::size_t nb_threads : {1U, 8U}) {
    INFO(nb_threads << " threads");
    std::array<int, 2> phases{};  // par système
    int ecarts = 0;               // phases ou lots où les deux instants diffèrent
    const Ordonnanceur* courant = nullptr;
    const auto comparer = [&](std::size_t rang, bool boucle) {
      return [&, rang, boucle](const Contexte& contexte) {
        ++phases[rang];
        ecarts += courant->maintenant() == contexte.maintenant() ? 0 : 1;
        if (boucle) {  // le même instant, lu par huit lots
          std::array<Instant, 8> lus{};
          contexte.pour_chaque_lot(Decoupage{lus.size(), 1}, [&](const Lot& lot) {
            lus[lot.numero] = courant->maintenant();
          });
          ecarts += std::count(lus.begin(), lus.end(), contexte.maintenant()) == 8 ? 0 : 1;
        }
      };
    };
    SystemeDEssai rapide{{comparer(0, true), comparer(0, false), comparer(0, true)}};
    SystemeDEssai lent{{comparer(1, false), comparer(1, false), comparer(1, false)}};
    Ordonnanceur ordonnanceur{nb_threads};
    courant = &ordonnanceur;
    ordonnanceur.ajouter({.nom = "rapide", .periode = Pas{10}}, rapide);
    ordonnanceur.ajouter({.nom = "lent", .periode = Pas{15}}, lent);
    for (const std::int64_t fin : {25, 47}) {  // ni l'une ni l'autre n'est le début d'un pas
      ordonnanceur.avancer_jusqua(Instant{fin});
      CHECK(ordonnanceur.maintenant() == Instant{fin});
    }
    CHECK(phases == std::array<int, 2>{15, 12});  // instants 0, 10, 20, 30, 40 ; 0, 15, 30, 45
    CHECK(ecarts == 0);
  }
}

// --- C3 : ordre à instant égal ------------------------------------------------------------------

TEST_CASE("C3 T09 - ordre et phases de la table O", "[sched][ordonnanceur][C3]") {
  struct Ligne {
    char lettre;
    int periode;
    int priorite;
  };
  constexpr std::array<Ligne, 5> table{
      {{'A', 2, 5}, {'B', 3, 1}, {'C', 2, 5}, {'D', 6, -1}, {'E', 1, 3}}};
  std::array<std::string, 7> obtenu{};
  std::int64_t ecrit_par_b = -1;  // instant du dernier passage de B, écrit dans appliquer
  std::vector<std::int64_t> lu_par_e;

  std::vector<std::unique_ptr<SystemeDEssai>> systemes;
  Ordonnanceur ordonnanceur{1};
  for (const Ligne& ligne : table) {
    const auto noter = [&, lettre = ligne.lettre](const Contexte& contexte, char phase) {
      const std::int64_t instant = contexte.maintenant().microsecondes();
      obtenu.at(static_cast<std::size_t>(instant)) += {lettre, phase};
      if (lettre == 'B' && phase == 'a') {
        ecrit_par_b = instant;
      }
      if (lettre == 'E' && phase == 'p') {
        lu_par_e.push_back(ecrit_par_b);
      }
    };
    systemes.push_back(std::make_unique<SystemeDEssai>(SystemeDEssai::Phases{
        .dans_preparer = [noter](const Contexte& contexte) { noter(contexte, 'p'); },
        .dans_resoudre = [noter](const Contexte& contexte) { noter(contexte, 'r'); },
        .dans_appliquer = [noter](const Contexte& contexte) { noter(contexte, 'a'); }}));
    ordonnanceur.ajouter({.nom = std::string(1, ligne.lettre),
                          .periode = Pas{ligne.periode},
                          .priorite = ligne.priorite},
                         *systemes.back());
  }
  ordonnanceur.avancer_jusqua(Instant{7});

  constexpr std::array<const char*, 7> attendu{"DBEAC", "E", "EAC", "BE", "EAC", "E", "DBEAC"};
  for (std::size_t instant = 0; instant < attendu.size(); ++instant) {
    INFO("instant " << instant);
    std::string phases;  // les trois phases d'un système, puis le système suivant
    for (const char lettre : std::string{attendu[instant]}) {
      phases += {lettre, 'p', lettre, 'r', lettre, 'a'};
    }
    CHECK(obtenu[instant] == phases);
  }
  CHECK(lu_par_e == std::vector<std::int64_t>{0, 0, 0, 3, 3, 3, 6});
}

TEST_CASE("C3 T09 - quarante systemes de deux priorites", "[sched][ordonnanceur][C3]") {
  // Assez de priorités égales pour qu'un tri qui ne garde pas l'ordre des inscriptions se voie.
  std::vector<Reglage> reglages(40);
  int rang = 0;
  for (auto& [periode, priorite] : reglages) {
    periode = 1 + rang % 3;
    priorite = rang % 2;
    ++rang;
  }
  Essai essai{reglages};
  essai.ordonnanceur().avancer_jusqua(Instant{7});
  CHECK(difference(essai.suite(), suite_naive(reglages, 7)) == "");
}

TEST_CASE("C3 T09 - propriete - suite des appels", "[sched][ordonnanceur][C3]") {
  rc::prop("C3 même suite que la référence naïve, instant par instant", [] {
    const std::vector<Reglage> reglages = tirer_reglages();
    const int fin = tirer_fin();
    Essai essai{reglages};
    essai.ordonnanceur().avancer_jusqua(Instant{fin});
    RC_ASSERT(difference(essai.suite(), suite_naive(reglages, fin)) == "");
  });
}

// --- C4 : avancer -------------------------------------------------------------------------------

TEST_CASE("C4 T09 - pas de fin exclu puis fait et recul refuse", "[sched][ordonnanceur][C4]") {
  Essai essai{{{10, 0}}};
  Ordonnanceur& ordonnanceur = essai.ordonnanceur();
  CHECK(ordonnanceur.maintenant() == Instant{0});
  const auto pas_faits = [&] { return essai.suite().size() / 3; };

  ordonnanceur.avancer_jusqua(Instant{0});
  CHECK(pas_faits() == 0);
  ordonnanceur.avancer_jusqua(Instant{10});  // le pas qui commence à 10 n'est pas fait
  CHECK(pas_faits() == 1);
  CHECK(ordonnanceur.maintenant() == Instant{10});
  ordonnanceur.avancer_jusqua(Instant{10});  // même instant : rien
  CHECK(pas_faits() == 1);
  ordonnanceur.avancer_jusqua(Instant{11});
  CHECK(pas_faits() == 2);
  ordonnanceur.avancer_jusqua(Instant{11});
  CHECK(pas_faits() == 2);

  for (const std::int64_t passe : {std::int64_t{0}, std::int64_t{10}}) {
    CHECK(erreur_de([&] { ordonnanceur.avancer_jusqua(Instant{passe}); }) ==
          Erreur::ArgumentInvalide);
    CHECK(ordonnanceur.maintenant() == Instant{11});
  }
  ordonnanceur.avancer_jusqua(Instant{21});  // on peut continuer, sans pas refait ni sauté
  CHECK(ordonnanceur.maintenant() == Instant{21});
  CHECK(difference(essai.suite(), suite_naive({{10, 0}}, 21)) == "");
}

TEST_CASE("C4 T09 - sans systeme et jusqu au dernier instant", "[sched][ordonnanceur][C4]") {
  SECTION("aucun systeme") {
    Ordonnanceur ordonnanceur{1};
    for (const std::int64_t fin : {std::int64_t{0}, std::int64_t{12'345}, dernier_instant}) {
      ordonnanceur.avancer_jusqua(Instant{fin});
      CHECK(ordonnanceur.maintenant() == Instant{fin});
    }
  }
  SECTION("periodes immenses") {
    constexpr std::int64_t moitie = std::int64_t{1} << 62;
    Suite suite;
    Temoin moyen{0, suite};
    Temoin grand{1, suite};
    Ordonnanceur ordonnanceur{1};
    ordonnanceur.ajouter({.nom = "moyen", .periode = Pas{moitie}}, moyen);
    ordonnanceur.ajouter({.nom = "grand", .periode = Pas{dernier_instant}}, grand);
    ordonnanceur.avancer_jusqua(Instant{dernier_instant});
    CHECK(ordonnanceur.maintenant() == Instant{dernier_instant});
    CHECK(difference(suite, {{0, 0, 0, 'p'},
                             {0, 0, 0, 'r'},
                             {0, 0, 0, 'a'},
                             {0, 1, 0, 'p'},
                             {0, 1, 0, 'r'},
                             {0, 1, 0, 'a'},
                             {moitie, 0, 1, 'p'},
                             {moitie, 0, 1, 'r'},
                             {moitie, 0, 1, 'a'}}) == "");
  }
}

TEST_CASE("C4 T09 - propriete - avancer en plusieurs fois", "[sched][ordonnanceur][C4]") {
  rc::prop("C4 coupures quelconques : même suite qu'en une fois, et instant atteint rendu", [] {
    const std::vector<Reglage> reglages = tirer_reglages();
    const int fin = tirer_fin();
    const auto nombre =
        *rc::gen::resize(100, rc::gen::inRange<std::size_t>(0, 9)).as("nombre de coupures");
    std::vector<int> coupures = *rc::gen::container<std::vector<int>>(
                                     nombre, rc::gen::resize(100, rc::gen::inRange(0, fin + 1)))
                                     .as("coupures");
    std::sort(coupures.begin(), coupures.end());
    coupures.push_back(fin);

    Essai en_une_fois{reglages};
    en_une_fois.ordonnanceur().avancer_jusqua(Instant{fin});
    Essai en_plusieurs{reglages};
    for (const int coupure : coupures) {
      en_plusieurs.ordonnanceur().avancer_jusqua(Instant{coupure});
      RC_ASSERT(en_plusieurs.ordonnanceur().maintenant().microsecondes() == coupure);
    }
    RC_ASSERT(difference(en_plusieurs.suite(), en_une_fois.suite()) == "");
  });
}

// --- C5 : inscriptions --------------------------------------------------------------------------

namespace {

/// Trois systèmes inscrits, puis un quatrième. Chaque système écrit sa lettre dans le journal : z,
/// y, w pour les trois premiers, x pour le nouveau, ! pour celui d'une inscription refusée. Les
/// noms d'animaux ne risquent pas de se trouver par hasard dans un message d'erreur.
class Troupeau {
 public:
  Troupeau() {
    ordonnanceur_.ajouter(
        {.nom = "zebre", .periode = Pas{10}, .usages = {Usage::PlacementInitial, Usage::Mouvement}},
        zebre_);
    ordonnanceur_.ajouter({.nom = "yack", .periode = Pas{10}, .usages = {Usage::BruitNeuronal}},
                          yack_);
    ordonnanceur_.ajouter({.nom = "wapiti", .periode = Pas{10}}, wapiti_);
  }

  /// Ce que lève cette inscription, sur un système qui ne doit jamais tourner ou, si
  /// `deja_inscrit`, sur l'objet du premier inscrit.
  Erreur refuser(const Inscription& inscription, bool deja_inscrit, std::string& message) {
    SystemeDEssai& systeme = deja_inscrit ? zebre_ : refuse_;
    return erreur_de([&] { ordonnanceur_.ajouter(inscription, systeme); }, &message);
  }

  /// Inscrit le nouveau système, puis fait le pas 0 de tous ; rend le journal.
  std::string accepter(const Inscription& inscription) {
    ordonnanceur_.ajouter(inscription, xerus_);
    ordonnanceur_.avancer_jusqua(Instant{1});
    return journal_;
  }

 private:
  SystemeDEssai::Phases ecrire(char lettre) {
    return {.dans_appliquer = [this, lettre](const Contexte&) { journal_ += lettre; }};
  }

  std::string journal_{};
  SystemeDEssai zebre_{ecrire('z')};
  SystemeDEssai yack_{ecrire('y')};
  SystemeDEssai wapiti_{ecrire('w')};
  SystemeDEssai xerus_{ecrire('x')};
  SystemeDEssai refuse_{ecrire('!')};
  Ordonnanceur ordonnanceur_{1};
};

}  // namespace

TEST_CASE("C5 T09 - inscription refusee puis corrigee", "[sched][ordonnanceur][C5]") {
  struct Refus {
    const char* cas;
    Inscription refusee;
    Inscription corrigee;
    std::vector<std::string> noms_cites;
    bool objet_deja_inscrit{};
  };
  const Pas dix{10};
  const std::vector<Refus> table{
      {"nom vide", {.nom = "", .periode = dix}, {.nom = "xerus", .periode = dix}, {}},
      {"nom du premier inscrit",
       {.nom = "zebre", .periode = dix},
       {.nom = "xerus", .periode = dix},
       {}},
      {"periode fine qui ne divise pas la periode",
       {.nom = "xerus", .periode = dix, .periode_fine = Pas{3}},
       {.nom = "xerus", .periode = dix, .periode_fine = Pas{5}},
       {}},
      {"periode fine plus longue que la periode",
       {.nom = "xerus", .periode = dix, .periode_fine = Pas{20}},
       {.nom = "xerus", .periode = Pas{20}, .periode_fine = dix},
       {}},
      // L'usage libre, donné avant l'usage en conflit, doit le rester après le refus.
      {"usage du premier inscrit",
       {.nom = "xerus", .periode = dix, .usages = {Usage::Climat, Usage::Mouvement}},
       {.nom = "xerus", .periode = dix, .usages = {Usage::Climat, Usage::Essai}},
       {"zebre", "xerus"}},
      {"usage deux fois dans l inscription",
       {.nom = "xerus", .periode = dix, .usages = {Usage::Climat, Usage::Essai, Usage::Climat}},
       {.nom = "xerus", .periode = dix, .usages = {Usage::Climat, Usage::Essai}},
       {}},
      // Accepté, le zèbre tournerait deux fois par pas.
      {"objet du premier inscrit sous un autre nom",
       {.nom = "xerus", .periode = dix},
       {.nom = "xerus", .periode = dix},
       {},
       true},
  };
  for (const Refus& refus : table) {
    INFO(refus.cas);
    Troupeau troupeau;
    std::string message;
    CHECK(troupeau.refuser(refus.refusee, refus.objet_deja_inscrit, message) ==
          Erreur::ArgumentInvalide);
    INFO("message : " << message);
    for (const std::string& nom : refus.noms_cites) {
      CHECK(message.find(nom) != std::string::npos);
    }
    CHECK(troupeau.accepter(refus.corrigee) == "zywx");
  }
}

TEST_CASE("C5 T09 - inscription refusee une fois le temps avance", "[sched][ordonnanceur][C5]") {
  Suite suite;
  Temoin premier{0, suite};
  Temoin second{1, suite};
  Ordonnanceur ordonnanceur{1};
  ordonnanceur.ajouter({.nom = "premier", .periode = Pas{10}}, premier);
  ordonnanceur.avancer_jusqua(Instant{1});
  const auto inscrire = [&](const Inscription& inscription, Systeme& systeme) {
    return erreur_de([&] { ordonnanceur.ajouter(inscription, systeme); });
  };
  CHECK(inscrire({.nom = "second", .periode = Pas{10}}, second) == Erreur::Logique);
  // Inscription fautive en plus : le moment l'emporte sur les arguments.
  CHECK(inscrire({.nom = "", .periode = Pas{10}}, second) == Erreur::Logique);
  CHECK(inscrire({.nom = "premier", .periode = Pas{10}}, second) == Erreur::Logique);
  CHECK(inscrire({.nom = "second", .periode = Pas{10}, .periode_fine = Pas{3}}, second) ==
        Erreur::Logique);
  CHECK(inscrire({.nom = "second", .periode = Pas{10}}, premier) == Erreur::Logique);
  ordonnanceur.avancer_jusqua(Instant{11});
  CHECK(difference(suite, suite_naive({{10, 0}}, 11)) == "");
}

TEST_CASE("C5 T09 - inscriptions acceptees", "[sched][ordonnanceur][C5]") {
  class SystemeVide final : public Systeme {};  // aucune phase redéfinie

  std::string journal;
  const auto ecrire = [&](char lettre) {
    return SystemeDEssai::Phases{.dans_preparer = [&, lettre](const Contexte& contexte) {
      journal += lettre;
      journal += std::to_string(contexte.nombre_sous_pas());
    }};
  };
  SystemeDEssai a{ecrire('a')};
  SystemeDEssai b{ecrire('b')};
  SystemeDEssai c{ecrire('c')};
  SystemeDEssai d{ecrire('d')};
  SystemeVide vide;
  Ordonnanceur ordonnanceur{1};
  // Priorités extrêmes : leur différence ne tient pas dans un int.
  ordonnanceur.ajouter(
      {.nom = "a", .periode = Pas{10}, .priorite = (std::numeric_limits<int>::max)()}, a);
  ordonnanceur.ajouter({.nom = "b", .periode = Pas{10}, .priorite = -1, .periode_fine = Pas{10}},
                       b);
  ordonnanceur.avancer_jusqua(Instant{0});  // le temps n'a pas encore avancé
  ordonnanceur.ajouter(
      {.nom = "c", .periode = Pas{10}, .priorite = (std::numeric_limits<int>::min)()}, c);
  ordonnanceur.ajouter({.nom = "vide", .periode = Pas{1}}, vide);
  ordonnanceur.ajouter({.nom = "d", .periode = Pas{10}}, d);
  ordonnanceur.avancer_jusqua(Instant{1});
  CHECK(journal == "c1b1d1a1");
}

TEST_CASE("C5 T09 - nombre de threads refuse", "[sched][ordonnanceur][C5]") {
  for (const std::size_t nombre : {std::size_t{0}, std::size_t{257}}) {
    INFO(nombre << " threads");
    CHECK(erreur_de([&] { const Ordonnanceur ordonnanceur{nombre}; }) == Erreur::ArgumentInvalide);
  }
}

// Passe dès la porte.
TEST_CASE("C5 T09 - nombre de threads accepte", "[sched][ordonnanceur][C5]") {
  STATIC_REQUIRE(Ordonnanceur::nb_threads_max == 256);
  for (const std::size_t nombre : {std::size_t{1}, std::size_t{256}}) {
    INFO(nombre << " threads");
    CHECK(erreur_de([&] { const Ordonnanceur ordonnanceur{nombre}; }) == Erreur::Aucune);
  }
}
