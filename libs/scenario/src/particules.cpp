// SPDX-License-Identifier: MIT
#include "particules.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "alife/command/commandes.hpp"
#include "alife/core/identifiant.hpp"
#include "alife/core/quantite.hpp"
#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/spatial/espace.hpp"
#include "alife/world/particules.hpp"
#include "section.hpp"

// Bornes : « scenarios/README.md ». Celles des quatre réglages sont aussi dans world (Parametres),
// qui les fait respecter ; les tests C4 vérifient que ce sont les mêmes.

namespace alife::scenario {

namespace {

constexpr Domaine de_zero_a_un_million{0.0, 1e6, "doit aller de 0 à 1 000 000"};
constexpr Domaine cote_permis{1e-3, 1e6, "chaque côté doit aller de 0,001 à 1 000 000 m"};
constexpr Domaine vitesse_permise{-1e6, 1e6,
                                  "chaque vitesse doit aller de -1 000 000 à 1 000 000 m/s"};
constexpr Domaine energie_permise{0.0, 1e100, "doit aller de 0 à 1e100"};
constexpr DomaineEntier effectif_permis{0, 1'000'000, "doit aller de 0 à 1 000 000"};
constexpr DomaineEntier numero_permis{1, (std::numeric_limits<std::int64_t>::max)(),
                                      "doit être au moins 1 : les particules sont numérotées à "
                                      "partir de 1"};

/// Un réglage du monde : une clé de `monde`, et une valeur de `evenements.parametre`.
struct Reglage {
  std::string_view cle{};
  world::Parametre parametre{};
  double world::Parametres::*champ{};
  Domaine domaine{};
};

constexpr std::array<Reglage, 4> reglages{{
    {"vitesse_max_m_s", world::Parametre::VitesseMax, &world::Parametres::vitesse_max,
     de_zero_a_un_million},
    {"agitation", world::Parametre::Agitation, &world::Parametres::agitation, de_zero_a_un},
    {"portee_echange_m", world::Parametre::PorteeEchange, &world::Parametres::portee_echange,
     de_zero_a_un_million},
    {"part_echangee", world::Parametre::PartEchangee, &world::Parametres::part_echangee,
     de_zero_a_un},
}};

std::optional<spatial::Espace> lire_espace(Section& monde) {
  constexpr std::array<std::string_view, 2> topologies{"tore", "murs"};
  const auto taille = monde.paire("taille_m", cote_permis, "[largeur, hauteur]");
  const auto topologie = monde.choix("topologie", topologies, 0);
  if (!taille || !topologie) {
    return std::nullopt;
  }
  return spatial::Espace{{static_cast<float>((*taille)[0]), static_cast<float>((*taille)[1])},
                         *topologie == 0 ? spatial::Topologie::Tore : spatial::Topologie::Murs};
}

/// La période, ou rien si elle est refusée ; `defaut` si elle n'est pas écrite.
std::optional<core::Pas> lire_periode(Section& monde, std::string_view cle, core::Pas defaut) {
  const std::optional<std::int64_t> duree =
      monde.microsecondes(cle, duree_permise, defaut.microsecondes());
  return duree ? std::optional{core::Pas{*duree}} : std::nullopt;
}

/// Lit la section, si elle est écrite, dans `depart`. `energie_totale` est vide si elle est
/// refusée.
void lire_population(Section& racine, std::optional<double> energie_totale, world::Depart& depart) {
  std::optional<Section> population = racine.section("population_initiale", false);
  if (!population) {
    return;
  }
  const std::optional<std::int64_t> nombre = population->entier("nombre", effectif_permis);
  const std::optional<double> chacune = population->reel("energie_max_j", energie_permise);
  population->refuser_inconnues();
  if (!nombre || !chacune) {
    return;
  }
  // Le même calcul que world, arrondi compris : 3 particules de 0,1 J dépassent 0,3 J.
  if (energie_totale && static_cast<double>(*nombre) * *chacune > *energie_totale) {
    population->refuser(
        "energie_max_j",
        "nombre × energie_max_j ne doit pas dépasser monde.energie_totale_j, soit " +
            std::to_string(*nombre) + " × " + ecrire_reel(*chacune) + " pour " +
            ecrire_reel(*energie_totale) + " J");
    return;
  }
  depart.nombre_particules = static_cast<std::size_t>(*nombre);
  depart.energie_max_initiale = core::Energie{*chacune};
}

// --- Commandes ----------------------------------------------------------------------------------

/// La coordonnée telle que la gardera le monde. Avant de l'arrondir en float, écarter ce qui est
/// très loin de tout monde permis : hors du domaine d'un float, la conversion est indéfinie en C++.
std::optional<float> coordonnee(double metres) {
  constexpr double tres_loin = 1e9;
  return std::abs(metres) < tres_loin ? std::optional{static_cast<float>(metres)} : std::nullopt;
}

/// Vide si la position est refusée. Sans espace connu, tout nombre fini convient.
std::optional<core::Vec2<float>> lire_position(Section& evenement,
                                               const std::optional<spatial::Espace>& espace) {
  const auto lue = evenement.paire("position_m", nombre_fini, "[x, y]");
  if (!lue || !espace) {
    return std::nullopt;
  }
  const std::optional<float> x = coordonnee((*lue)[0]);
  const std::optional<float> y = coordonnee((*lue)[1]);
  // Un axe à la fois, l'autre à 0, toujours permis : la faute cite la coordonnée en cause.
  const bool x_dedans = x && espace->contient({*x, 0.0F});
  const bool y_dedans = y && espace->contient({0.0F, *y});
  if (x_dedans && y_dedans) {
    return core::Vec2<float>{*x, *y};
  }
  const core::Vec2<float> taille = espace->taille();
  const bool tore = espace->topologie() == spatial::Topologie::Tore;
  evenement.refuser_element("position_m", x_dedans ? 1 : 0,
                            std::string{x_dedans ? "y" : "x"} +
                                " est hors du monde, qui va de 0 à " +
                                ecrire_reel(x_dedans ? taille.y : taille.x) + " m" +
                                (tore ? ", ce côté non compris (tore)" : ", côtés compris (murs)"));
  return std::nullopt;
}

std::optional<command::Commande> lire_ajout(Section& evenement,
                                            const std::optional<spatial::Espace>& espace) {
  const auto position = lire_position(evenement, espace);
  const auto vitesse =
      evenement.paire("vitesse_m_s", vitesse_permise, "[x, y]", std::array{0.0, 0.0});
  const std::optional<double> energie = evenement.reel("energie_j", energie_permise);
  if (!position || !vitesse || !energie) {
    return std::nullopt;
  }
  return command::AjouterParticule{
      *position,
      {static_cast<float>((*vitesse)[0]), static_cast<float>((*vitesse)[1])},
      core::Energie{*energie}};
}

std::optional<command::Commande> lire_retrait(Section& evenement) {
  const std::optional<std::int64_t> numero = evenement.entier("particule", numero_permis);
  if (!numero) {
    return std::nullopt;
  }
  return command::RetirerParticule{core::IdEntite{static_cast<std::uint64_t>(*numero)}};
}

std::optional<command::Commande> lire_modification(Section& evenement) {
  std::vector<std::string_view> cles;
  cles.reserve(reglages.size());
  for (const Reglage& reglage : reglages) {
    cles.push_back(reglage.cle);
  }
  const std::optional<std::size_t> rang = evenement.choix("parametre", cles);
  // Les bornes de la valeur dépendent du paramètre : s'il est refusé, il reste qu'elle est finie.
  const std::optional<double> valeur =
      evenement.reel("valeur", rang ? reglages.at(*rang).domaine : nombre_fini);
  if (!rang || !valeur) {
    return std::nullopt;
  }
  return command::ModifierParametre{reglages.at(*rang).parametre, *valeur};
}

}  // namespace

DepartLu lire_depart(Section& monde, Section& racine) {
  const std::optional<spatial::Espace> espace = lire_espace(monde);
  const spatial::Espace a_defaut{{1.0F, 1.0F}, spatial::Topologie::Tore};
  DepartLu lu{.depart = {.espace = espace.value_or(a_defaut)}, .espace = espace};

  const std::optional<double> energie_totale = monde.reel("energie_totale_j", energie_permise);
  lu.depart.energie_totale = core::Energie{energie_totale.value_or(0.0)};
  for (const Reglage& reglage : reglages) {
    double& valeur = lu.depart.parametres.*(reglage.champ);
    valeur = monde.reel(reglage.cle, reglage.domaine, valeur).value_or(valeur);
  }
  lu.periode_mouvement = lire_periode(monde, "periode_mouvement_s", lu.depart.periode_mouvement);
  lu.depart.periode_mouvement = lu.periode_mouvement.value_or(lu.depart.periode_mouvement);
  lu.depart.periode_echange = lire_periode(monde, "periode_echange_s", lu.depart.periode_echange)
                                  .value_or(lu.depart.periode_echange);
  monde.refuser_inconnues();

  lire_population(racine, energie_totale, lu.depart);
  return lu;
}

std::optional<command::Commande> lire_commande(Section& evenement,
                                               const std::optional<spatial::Espace>& espace) {
  constexpr std::array<std::string_view, 3> types{"ajouter_particule", "retirer_particule",
                                                  "modifier_parametre"};
  const std::optional<std::size_t> type = evenement.choix("type", types);
  if (!type) {
    return std::nullopt;  // rien ne dit quelles autres clés sont permises
  }
  std::optional<command::Commande> commande;
  switch (*type) {  // dans l'ordre de `types`
    case 0:
      commande = lire_ajout(evenement, espace);
      break;
    case 1:
      commande = lire_retrait(evenement);
      break;
    default:
      commande = lire_modification(evenement);
      break;
  }
  evenement.refuser_inconnues(types.at(*type));
  return commande;
}

std::vector<metrics::DefinitionSerie> series_mesurees(const DepartLu& lu) {
  // Un monde vide, de mêmes périodes : il déclare ses séries à sa construction.
  const world::Depart vide{.espace = lu.depart.espace,
                           .periode_mouvement = lu.depart.periode_mouvement,
                           .periode_echange = lu.depart.periode_echange};
  metrics::Registre registre;
  const world::MondeParticules monde{vide, 1, &registre};
  std::vector<metrics::DefinitionSerie> series;
  for (const metrics::Serie& serie : registre.series()) {
    series.push_back(serie.definition());
  }
  return series;
}

}  // namespace alife::scenario
