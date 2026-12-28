// SPDX-License-Identifier: MIT
#pragma once

#include <compare>
#include <cstdint>

// Identifiants d'entités (tranche T0.4). Contrat complet : fiche de tranche
// « conception/07 Tranches/T0.4 - Géométrie, unités, identifiants.md », section 1.

namespace alife::core {

/// Identifiant d'une entité : entier de 64 bits attribué par un GenerateurIds, jamais réutilisé.
/// La valeur 0 (IdEntite{}) signifie « aucune entité » et n'est jamais attribuée. L'ordre des
/// identifiants est celui de leurs valeurs, donc celui de leur attribution : c'est l'ordre stable
/// entre entités (résolution des conflits, fusion des lots, T0.9). Ni arithmétique, ni conversion
/// implicite depuis ou vers un entier ; construction explicite : IdEntite{n}.
struct EntityId {
  std::uint64_t value{};

  friend constexpr bool operator==(const EntityId&, const EntityId&) = default;
  friend constexpr auto operator<=>(const EntityId&, const EntityId&) = default;
};

/// Générateur d'identifiants : attribue 1, 2, 3… dans l'ordre, sans trou ni retour en arrière.
/// Chaque monde possède le sien (aucun état global). Non synchronisé : il n'est appelé que
/// depuis une phase séquentielle (attribution des naissances, T0.9).
///
/// Sauvegarde et restauration passent par Etat. Restaurer un état antérieur à des attributions
/// déjà utilisées redonne les mêmes identifiants : c'est un rejeu, pas une réutilisation ; la
/// garantie « jamais deux fois la même valeur » porte sur une histoire sans retour en arrière.
class IdGenerator {
 public:
  /// État sauvegardable : le dernier identifiant attribué (0 : aucun). Toute valeur est un état
  /// valide ; dernier == 2^64 - 1 : générateur épuisé.
  struct State {
    std::uint64_t last{};

    friend constexpr bool operator==(const State&, const State&) = default;
  };

  /// Générateur neuf : aucun identifiant attribué, le premier sera 1.
  IdGenerator() noexcept = default;

  /// Reprend après une sauvegarde : le prochain identifiant sera sauvegarde.dernier + 1.
  explicit IdGenerator(State saved) noexcept;

  /// Non copiable : deux copies attribueraient les mêmes identifiants. Sauvegarder par etat().
  IdGenerator(const IdGenerator&) = delete;
  IdGenerator& operator=(const IdGenerator&) = delete;

  /// Déplaçable : la destination prend l'état de la source, et la source devient épuisée
  /// (etat().dernier == 2^64 - 1) : elle ne peut plus attribuer aucun identifiant.
  IdGenerator(IdGenerator&& source) noexcept;
  IdGenerator& operator=(IdGenerator&& source) noexcept;

  ~IdGenerator() = default;

  /// Attribue l'identifiant suivant, etat().dernier + 1, et le retient comme dernier. Si le
  /// générateur est épuisé, lève std::overflow_error sans changer l'état (jamais de retour à 0).
  /// Ignorer le résultat perd l'identifiant : avertissement du compilateur ([[nodiscard]], T0.6).
  [[nodiscard]] EntityId next();

  /// État courant, pour une sauvegarde.
  State state() const noexcept;

 private:
  std::uint64_t last_{};
};

}  // namespace alife::core
