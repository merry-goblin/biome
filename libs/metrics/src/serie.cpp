// SPDX-License-Identifier: MIT
#include "alife/metrics/serie.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "alife/core/temps.hpp"
#include "regles.hpp"

// Contrat : alife/metrics/serie.hpp, et fiche T0.10, section 1 (tables F, V et E).
// Fusion des fenêtres deux à deux : fiche « conception/08 Références/Écrire des fichiers avec la
// bibliothèque standard.md », section 5.
//
// Les durées sont des entiers non signés de 64 bits : celle d'une fenêtre peut dépasser 2^63 - 1,
// dernier instant possible, mais jamais atteindre 2^64 (raisonnement : Serie::mesurer).

namespace alife::metrics {

namespace {

constexpr std::int64_t dernier_instant = (std::numeric_limits<std::int64_t>::max)();

[[noreturn]] void refuser(const std::string& raison) {
  throw std::invalid_argument("alife::metrics, série : " + raison);
}

/// Début de la fenêtre de cette durée qui contient cet instant.
core::Instant debut_de(core::Instant instant, std::uint64_t duree) {
  const auto microsecondes = static_cast<std::uint64_t>(instant.microsecondes());
  return core::Instant{static_cast<std::int64_t>(microsecondes / duree * duree)};
}

/// Fin de la fenêtre de cette durée qui commence à cet instant, ramenée au dernier instant. La
/// somme ne déborde pas : `debut` est nul, ou au moins égal à la durée et inférieur à 2^63.
core::Instant fin_de(core::Instant debut, std::uint64_t duree) {
  const std::uint64_t fin = static_cast<std::uint64_t>(debut.microsecondes()) + duree;
  return core::Instant{
      static_cast<std::int64_t>((std::min)(fin, static_cast<std::uint64_t>(dernier_instant)))};
}

/// Ajoute à une fenêtre les mesures d'une autre, qui les suivent. NaN se propage par une règle
/// écrite : std::min et std::max ne le gardent que selon l'ordre de leurs arguments. Le minimum
/// d'une fenêtre est NaN si et seulement si elle a reçu NaN, et son maximum de même.
void reunir(Fenetre& fenetre, const Fenetre& suivante) {
  fenetre.nombre += suivante.nombre;
  fenetre.somme += suivante.somme;
  if (std::isnan(fenetre.minimum) || std::isnan(suivante.minimum)) {
    fenetre.minimum = std::numeric_limits<double>::quiet_NaN();
    fenetre.maximum = std::numeric_limits<double>::quiet_NaN();
  } else {
    fenetre.minimum = (std::min)(fenetre.minimum, suivante.minimum);
    fenetre.maximum = (std::max)(fenetre.maximum, suivante.maximum);
  }
}

/// Donne aux fenêtres cette durée, double de la leur, et réunit celles qui n'en font alors plus
/// qu'une. Sur place, sans réserver de mémoire : on n'écrit jamais au-delà de ce qu'on a lu.
void elargir(std::vector<Fenetre>& fenetres, std::uint64_t duree) {
  std::size_t gardees = 0;
  for (std::size_t rang = 0; rang < fenetres.size(); ++rang) {
    Fenetre fenetre = fenetres[rang];
    fenetre.debut = debut_de(fenetre.debut, duree);
    fenetre.fin = fin_de(fenetre.debut, duree);
    if (gardees > 0 && fenetres[gardees - 1].debut == fenetre.debut) {
      reunir(fenetres[gardees - 1], fenetre);
    } else {
      fenetres[gardees] = fenetre;
      ++gardees;
    }
  }
  fenetres.resize(gardees);
}

}  // namespace

// --- Fenetre ------------------------------------------------------------------------------------

double Fenetre::moyenne() const noexcept {
  const double quotient = somme / static_cast<double>(nombre);
  // Un quotient NaN échoue aux deux comparaisons, et reste NaN.
  if (quotient < minimum) {
    return minimum;
  }
  if (quotient > maximum) {
    return maximum;
  }
  return quotient;
}

// --- Serie --------------------------------------------------------------------------------------

Serie::Serie(DefinitionSerie definition_serie, std::size_t fenetres_max)
    : definition_{std::move(definition_serie)},
      fenetres_max_{fenetres_max},
      duree_{static_cast<std::uint64_t>(definition_.periode.microsecondes())} {
  verifier_nom("nom de série", definition_.nom);
  const std::string qui = "série « " + definition_.nom + " » : ";
  verifier_texte(qui + "unité", definition_.unite);
  verifier_texte(qui + "description", definition_.description);
  if (fenetres_max_ == 0) {
    refuser("« " + definition_.nom + " » : il faut au moins une fenêtre");
  }
}

const DefinitionSerie& Serie::definition() const noexcept {
  return definition_;
}

void Serie::mesurer(core::Instant instant, double valeur) {
  if (instant.microsecondes() % definition_.periode.microsecondes() != 0) {
    refuser("« " + definition_.nom + " » : l'instant " + std::to_string(instant.microsecondes()) +
            " µs n'est pas un multiple de la période (" +
            std::to_string(definition_.periode.microsecondes()) + " µs)");
  }
  if (derniere_ && instant <= derniere_->instant) {
    refuser("« " + definition_.nom + " » : l'instant " + std::to_string(instant.microsecondes()) +
            " µs n'est pas après celui de la mesure précédente (" +
            std::to_string(derniere_->instant.microsecondes()) + " µs)");
  }

  // On ne double que si la mesure tombe après la dernière fenêtre : la durée est alors au plus
  // égale à l'instant, donc inférieure à 2^63, et son double tient dans 64 bits. La boucle finit :
  // une fenêtre plus longue que l'instant commence à 0 et contient tout.
  core::Instant debut = debut_de(instant, duree_);
  while (fenetres_.size() == fenetres_max_ && fenetres_.back().debut != debut) {
    duree_ *= 2;
    elargir(fenetres_, duree_);
    debut = debut_de(instant, duree_);
  }

  const double recue = valeur_recue(valeur);
  const Fenetre mesure{.debut = debut,
                       .fin = fin_de(debut, duree_),
                       .nombre = 1,
                       .somme = recue,
                       .minimum = recue,
                       .maximum = recue};
  if (!fenetres_.empty() && fenetres_.back().debut == debut) {
    reunir(fenetres_.back(), mesure);
  } else {
    fenetres_.push_back(mesure);
  }
  derniere_ = Mesure{instant, recue};
}

std::span<const Fenetre> Serie::fenetres() const noexcept {
  return fenetres_;
}

std::optional<Mesure> Serie::derniere() const noexcept {
  return derniere_;
}

}  // namespace alife::metrics
