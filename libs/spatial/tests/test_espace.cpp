// SPDX-License-Identifier: MIT
// Espace et Topologie (tranche T0.8), critères C1 à C4 : côtés et refus, point dans le monde,
// repli, plus court chemin. Valeurs : tables E et R de la fiche, section 1. Formules : contrats de
// l'en-tête, recopiés dans outils_spatial.hpp et comparés bit à bit.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>

#include <catch2/catch_test_macros.hpp>
#include <rapidcheck/catch.h>

#include "alife/core/vecteur.hpp"
#include "alife/spatial/espace.hpp"
#include "outils_spatial.hpp"

namespace {

using namespace alife::spatial::tests;
using alife::core::Vec2;
using alife::spatial::Espace;
using alife::spatial::Topologie;

constexpr std::array<Topologie, 2> les_deux_formes{Topologie::Tore, Topologie::Murs};

const char* nom(Topologie forme) {
  return forme == Topologie::Tore ? "tore" : "murs";
}

/// Côté de 4 à 260 m, bornes comprises.
float tirer_cote() {
  return static_cast<float>(*rc::gen::resize(100, rc::gen::inRange(4000, 260001))) / 1000.0F;
}

/// Nombre fini de toute grandeur, de 1e-12 à 1e30 en valeur absolue, ou multiple du côté.
float tirer_coordonnee(float cote) {
  const int choix = *rc::gen::resize(100, rc::gen::inRange(0, 8));
  const int mantisse = *rc::gen::resize(100, rc::gen::inRange(-9999, 10000));
  if (choix == 0) {
    return cote * static_cast<float>(mantisse % 5);
  }
  const int exposant = *rc::gen::resize(100, rc::gen::inRange(-12, choix < 6 ? 1 : 27));
  return static_cast<float>(mantisse) * std::pow(10.0F, static_cast<float>(exposant));
}

/// Coordonnée dans [0, côté], ou [0, côté) en tore ; souvent près des bords et du milieu.
float tirer_dedans(float cote, Topologie forme) {
  const int choix = *rc::gen::resize(100, rc::gen::inRange(0, 12));
  const int part = *rc::gen::resize(100, rc::gen::inRange(0, 1000001));
  const std::array<float, 5> bords{0.0F, juste_sous(cote), cote / 2.0F, juste_sous(cote / 2.0F),
                                   forme == Topologie::Murs ? cote : 0.0F};
  if (choix < 5) {
    return bords[static_cast<std::size_t>(choix)];
  }
  return std::min(juste_sous(cote), cote * (static_cast<float>(part) / 1.0e6F));
}

}  // namespace

// --- C1 : construction --------------------------------------------------------------------------

TEST_CASE("C1 T08 - cotes et topologie rendus tels quels", "[spatial][espace][C1]") {
  for (const Topologie forme : les_deux_formes) {
    const Espace espace{{250.0F, 0.1F}, forme};
    INFO(nom(forme));
    CHECK(espace.taille() == Vec2<float>{250.0F, 0.1F});
    CHECK(espace.topologie() == forme);
  }
}

TEST_CASE("C1 T08 - cote invalide refuse sur chaque axe", "[spatial][espace][C1]") {
  for (const Topologie forme : les_deux_formes) {
    for (const float cote : {pas_un_nombre, infini, -infini, 0.0F, -0.0F, -10.0F}) {
      INFO(nom(forme) << ", cote " << cote);
      CHECK_THROWS_AS((Espace{{cote, 10.0F}, forme}), std::invalid_argument);
      CHECK_THROWS_AS((Espace{{10.0F, cote}, forme}), std::invalid_argument);
    }
  }
}

// --- C2 : point dans le monde -------------------------------------------------------------------

TEST_CASE("C2 T08 - point dans le monde ou dehors", "[spatial][espace][C2]") {
  constexpr float lx = 250.0F;
  constexpr float ly = 40.0F;
  const Espace tore{{lx, ly}, Topologie::Tore};
  const Espace murs{{lx, ly}, Topologie::Murs};

  for (const Espace& espace : {tore, murs}) {
    INFO(nom(espace.topologie()));
    CHECK(espace.contient({0.0F, 0.0F}));
    CHECK(espace.contient({12.5F, 39.0F}));
    CHECK(espace.contient({juste_sous(lx), juste_sous(ly)}));
    for (const float dehors : {juste_sous(0.0F), -1.0F, 251.0F, pas_un_nombre, infini, -infini}) {
      INFO("coordonnee " << dehors);
      CHECK_FALSE(espace.contient({dehors, 1.0F}));
      CHECK_FALSE(espace.contient({1.0F, dehors}));
      CHECK_FALSE(espace.contient({dehors, dehors}));
    }
    CHECK_FALSE(espace.contient({juste_au_dessus(lx), 1.0F}));
    CHECK_FALSE(espace.contient({1.0F, juste_au_dessus(ly)}));
  }

  // Le côté lui-même : dehors en tore (c'est 0), dedans avec des murs (c'est le mur).
  CHECK_FALSE(tore.contient({lx, 1.0F}));
  CHECK_FALSE(tore.contient({1.0F, ly}));
  CHECK(murs.contient({lx, 1.0F}));
  CHECK(murs.contient({1.0F, ly}));
  CHECK(murs.contient({lx, ly}));
}

// --- C3 : replier -------------------------------------------------------------------------------

TEST_CASE("C3 T08 - replier table R", "[spatial][espace][C3]") {
  struct Ligne {
    float x;
    float attendu;
  };
  constexpr std::array<Ligne, 12> table{{{-1.0e-9F, 0.0F},
                                         {-0.0F, 0.0F},
                                         {250.0F, 0.0F},
                                         {-250.0F, 0.0F},
                                         {0x1.f3fffep+7F, 0x1.f3fffep+7F},
                                         {-0.25F, 249.75F},
                                         {-7.6e-6F, 0.0F},
                                         {-7.7e-6F, 0x1.f3fffep+7F},
                                         {1.0e6F, 0.0F},
                                         {1.0e30F, 40.0F},
                                         {-1.0e30F, 210.0F},
                                         {12.5F, 12.5F}}};
  const Espace tore_x{{250.0F, 40.0F}, Topologie::Tore};
  const Espace tore_y{{40.0F, 250.0F}, Topologie::Tore};
  const Espace murs{{250.0F, 40.0F}, Topologie::Murs};
  for (const auto& [x, attendu] : table) {
    INFO("x = " << texte(x) << ", attendu " << texte(attendu));
    const Vec2<float> sur_x = tore_x.replier({x, 3.0F});
    const Vec2<float> sur_y = tore_y.replier({3.0F, x});
    CAPTURE(sur_x, sur_y);
    CHECK(memes_bits(sur_x, {attendu, 3.0F}));
    CHECK(memes_bits(sur_y, {3.0F, attendu}));
    CHECK(memes_bits(murs.replier({x, x}), {x, x}));
  }
}

TEST_CASE("C3 T08 - replier refuse une coordonnee non finie", "[spatial][espace][C3]") {
  for (const Topologie forme : les_deux_formes) {
    const Espace espace{{250.0F, 40.0F}, forme};
    for (const float x : {pas_un_nombre, infini, -infini}) {
      INFO(nom(forme) << ", coordonnee " << x);
      CHECK_THROWS_AS(espace.replier({x, 1.0F}), std::invalid_argument);
      CHECK_THROWS_AS(espace.replier({1.0F, x}), std::invalid_argument);
    }
  }
}

TEST_CASE("C3 T08 - replier en tore egale sa formule", "[spatial][espace][C3]") {
  rc::prop("C3 dans le monde, egal a la formule, sans effet la seconde fois", [] {
    const Vec2<float> cotes{tirer_cote(), tirer_cote()};
    const Espace espace{cotes, Topologie::Tore};
    const Vec2<float> point{tirer_coordonnee(cotes.x), tirer_coordonnee(cotes.y)};
    const Vec2<float> dedans{tirer_dedans(cotes.x, Topologie::Tore),
                             tirer_dedans(cotes.y, Topologie::Tore)};
    const Vec2<float> replie = espace.replier(point);
    RC_LOG() << "cotes " << texte(cotes) << ", point " << texte(point) << ", replie "
             << texte(replie) << ", point du monde " << texte(dedans) << '\n';
    RC_ASSERT(replie.x >= 0.0F && replie.x < cotes.x);
    RC_ASSERT(replie.y >= 0.0F && replie.y < cotes.y);
    RC_ASSERT(memes_bits(replie, replier_formule(point, cotes, Topologie::Tore)));
    RC_ASSERT(memes_bits(espace.replier(replie), replie));
    RC_ASSERT(memes_bits(espace.replier(dedans), dedans));
  });
}

// --- C4 : plus court chemin ---------------------------------------------------------------------

TEST_CASE("C4 T08 - ecart table R", "[spatial][espace][C4]") {
  struct Ligne {
    Vec2<float> depart;
    Vec2<float> arrivee;
    Vec2<float> aller;
    Vec2<float> retour;
  };
  constexpr std::array<Ligne, 4> table{{
      {{10.0F, 10.0F}, {90.0F, 35.0F}, {-20.0F, -15.0F}, {20.0F, 15.0F}},
      {{0.0F, 0.0F}, {50.0F, 20.0F}, {-50.0F, -20.0F}, {-50.0F, -20.0F}},
      {{25.0F, 5.0F}, {75.0F, 25.0F}, {-50.0F, -20.0F}, {-50.0F, -20.0F}},
      {{0.0F, 0.0F}, {49.75F, 20.25F}, {49.75F, -19.75F}, {-49.75F, 19.75F}},
  }};
  const Espace tore{{100.0F, 40.0F}, Topologie::Tore};
  const Espace murs{{100.0F, 40.0F}, Topologie::Murs};
  for (const Ligne& ligne : table) {
    INFO(texte(ligne.depart) << " vers " << texte(ligne.arrivee));
    CHECK(tore.ecart(ligne.depart, ligne.arrivee) == ligne.aller);
    CHECK(tore.ecart(ligne.arrivee, ligne.depart) == ligne.retour);
    CHECK(murs.ecart(ligne.depart, ligne.arrivee) == ligne.arrivee - ligne.depart);
  }
}

TEST_CASE("C4 T08 - ecart egale sa formule", "[spatial][espace][C4]") {
  rc::prop("C4 formule, bornes, meme distance dans les deux sens", [] {
    const Topologie forme = *rc::gen::element(Topologie::Tore, Topologie::Murs);
    const Vec2<float> cotes{tirer_cote(), tirer_cote()};
    const Vec2<float> a{tirer_dedans(cotes.x, forme), tirer_dedans(cotes.y, forme)};
    const Vec2<float> b{tirer_dedans(cotes.x, forme), tirer_dedans(cotes.y, forme)};
    const Espace espace{cotes, forme};
    const Vec2<float> aller = espace.ecart(a, b);
    const Vec2<float> retour = espace.ecart(b, a);
    RC_LOG() << nom(forme) << ", cotes " << texte(cotes) << ", de " << texte(a) << " a " << texte(b)
             << " : " << texte(aller) << ", retour " << texte(retour) << '\n';
    RC_ASSERT(memes_bits(aller, ecart_formule(a, b, cotes, forme)));
    RC_ASSERT(memes_bits(alife::core::norme(aller), alife::core::norme(retour)));
    if (forme == Topologie::Tore) {
      RC_ASSERT(aller.x >= -cotes.x / 2.0F && aller.x < cotes.x / 2.0F);
      RC_ASSERT(aller.y >= -cotes.y / 2.0F && aller.y < cotes.y / 2.0F);
    }
  });
}
