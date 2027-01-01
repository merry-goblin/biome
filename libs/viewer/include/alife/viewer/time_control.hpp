// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "alife/core/time.hpp"

// Contrôle du temps : jusqu'où avancer la simulation pendant une image (tranche T1.2). Il ne
// connaît ni la simulation, ni l'horloge réelle : on lui dit l'instant atteint et le temps passé,
// il répond où aller. advance_frame (frame.hpp) fait la boucle.
//
//   control.begin_frame(now, elapsed);
//   while (const auto stop = control.next_stop(now, spent)) { … avancer jusqu'à *stop … }
//
// paused() et speed() changent aussitôt ; next_stop, lui, ne tient compte d'une pause, d'une
// vitesse ou de pas demandés qu'après le begin_frame suivant. Entre les deux, ou avant le tout
// premier begin_frame, sa réponse n'est pas garantie.
//
// Une fonction qui lève une erreur ne change rien : ni l'état, ni le but, ni le reste.
//
// Deux temps à ne pas confondre : celui du monde (core::Instant, core::Step) et celui de la montre
// (std::chrono::microseconds). Tout est en microsecondes entières : aucune dérive.
//
// Le découpage ne change aucun résultat : avancer en une ou plusieurs fois revient au même
// (ADR-0050).

namespace alife::viewer {

class TimeControl {
 public:
  /// Vitesses possibles, en millièmes du temps réel, de × 0,1 à × 500. Après la dernière vient la
  /// vitesse maximale, sans limite.
  static constexpr std::array<std::int64_t, 12> speeds{
      100, 250, 500, 1'000, 2'000, 5'000, 10'000, 20'000, 50'000, 100'000, 200'000, 500'000};

  /// Temps réel donné à la simulation dans une image. Le reste, 4,7 ms à 60 images par seconde,
  /// sert à dessiner.
  static constexpr std::chrono::microseconds budget{12'000};

  /// Une image plus longue compte pour cette durée : après un gel, le monde ne rattrape pas.
  static constexpr std::chrono::microseconds max_elapsed{100'000};

  /// En marche, à la vitesse × 1. `step` : durée du monde d'un pas, celle du bouton « pas à pas »
  /// et du plus long morceau demandé d'un coup ; pour les particules, Setup::movement_period.
  explicit TimeControl(core::Step step) noexcept;

  [[nodiscard]] bool paused() const noexcept;

  /// Vitesse choisie, en millièmes ; std::nullopt : maximale. La pause ne la change pas.
  [[nodiscard]] std::optional<std::int64_t> speed() const noexcept;

  /// Pause, ou reprise. Reprendre oublie les pas demandés qui ne sont pas encore faits.
  void toggle_pause() noexcept;

  /// Vitesse suivante ou précédente ; sans aucun effet au bout de la liste, le reste y est gardé.
  /// Permis en pause. N'oublie pas les pas demandés.
  void faster() noexcept;
  void slower() noexcept;

  /// Pas à pas : met en pause, puis demande `count` pas de plus. `now` : instant atteint par la
  /// simulation. But = max(but des pas déjà demandés, now) + count * pas. Les images suivantes y
  /// vont, aussi nombreuses qu'il le faut : un pas demandé est toujours fait en entier.
  /// Lève std::invalid_argument si count < 1 ; std::overflow_error si le but dépasse le dernier
  /// instant possible (292 000 ans). Après une erreur, la marche et les pas déjà demandés
  /// continuent comme avant.
  void request_steps(core::Instant now, std::int64_t count);

  /// Début d'une image. `elapsed` : temps réel depuis le début de la précédente ; négatif, il
  /// compte pour 0. Fixe le but de cette image :
  ///   en pause : celui des pas demandés, ou `now` ;
  ///   en marche : d = min(elapsed, max_elapsed) * vitesse + reste, en millièmes de microseconde ;
  ///     but = now + d / 1000 (quotient entier) ; reste = d % 1000, gardé pour l'image suivante ;
  ///   à la vitesse maximale : aucun ; seul le budget arrête.
  /// Ce que le budget n'a pas laissé faire dans une image n'est donc pas dû à la suivante. Changer
  /// de vitesse ou se mettre en pause remet le reste à 0. Lève std::overflow_error si le but
  /// dépasse le dernier instant possible.
  void begin_frame(core::Instant now, std::chrono::microseconds elapsed);

  /// Prochain instant où avancer, ou std::nullopt si l'image est finie. `now` : instant atteint ;
  /// `spent` : temps réel passé à simuler depuis begin_frame.
  ///   spent >= budget, ou now >= but : std::nullopt ; sinon, min(now + pas, but).
  /// À moins d'un pas du dernier instant possible, le but sert de borne et il n'y a pas d'erreur ;
  /// à la vitesse maximale, qui n'a pas de but, std::overflow_error.
  ///
  /// Le budget se regarde avant chaque morceau : un morceau commencé va au bout, même plus long que
  /// le budget. Si le budget est déjà passé à la première question (programme suspendu par le
  /// système), l'image ne fait rien ; des pas demandés attendent la suivante.
  [[nodiscard]] std::optional<core::Instant> next_stop(core::Instant now,
                                                       std::chrono::microseconds spent) const;

 private:
  core::Step step_;
  std::size_t speed_index_{3};  ///< dans speeds ; speeds.size() : vitesse maximale
  bool paused_{false};
  std::int64_t remainder_{0};  ///< millièmes de microseconde du monde
  core::Instant target_{};     ///< but de cette image ; sans effet à la vitesse maximale
};

}  // namespace alife::viewer
