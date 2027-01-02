// SPDX-License-Identifier: MIT
#pragma once

#include <string>

#include "alife/core/calendar.hpp"
#include "alife/core/time.hpp"

// Les deux lignes du panneau qui disent où en est le monde (tranche T1.3). Le panneau tient dans 25
// caractères par ligne : au-delà, il cache le monde.
//
//   Jour 0, 16 h 00       la date du calendrier, telle que les organismes la vivront
//   Temps : 100,00 s      le temps écoulé depuis le début de la simulation : on y voit un seul pas
//
// Tout se calcule en entiers, et s'arrondit vers le bas : une minute n'est affichée que passée.

namespace alife::viewer {

/// « Jour D, HH h MM », au calendrier `calendar`, à l'instant `now` d'une simulation qui a commencé
/// à la date `start` (scenario::Scenario::start). Avec t = start + now :
///   D : jours entiers de 0 à t, compté depuis 0, sans séparateur de milliers ;
///   minute du jour : m = (microsecondes depuis minuit) * 1440 / (microsecondes par jour), quotient
///     entier ; HH = m / 60 et MM = m % 60, deux chiffres chacun.
/// D compte les jours du calendrier, pas ceux de la simulation : partie le jour 6, elle affiche
/// « Jour 6 » au début. Pas d'année : D ne revient jamais à 0.
///
/// 25 caractères au plus tant que D < 10^10. Lève std::overflow_error si t dépasse 2^63 - 1
/// microsecondes.
[[nodiscard]] std::string date_text(core::Instant now, core::Instant start,
                                    const core::Calendar& calendar);

/// « Temps : S,CC s » : secondes et centièmes écoulés. 25 caractères au plus jusqu'à 10^12 s non
/// compris ; un scénario s'arrête à 10^9 s.
[[nodiscard]] std::string elapsed_text(core::Instant now);

}  // namespace alife::viewer
