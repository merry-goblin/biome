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
struct IdEntite {
  std::uint64_t valeur{};

  friend constexpr bool operator==(const IdEntite&, const IdEntite&) = default;
  friend constexpr auto operator<=>(const IdEntite&, const IdEntite&) = default;
};

/// Générateur d'identifiants : attribue 1, 2, 3… dans l'ordre, sans trou ni retour en arrière.
/// Chaque monde possède le sien (aucun état global). Non synchronisé : il n'est appelé que
/// depuis une phase séquentielle (attribution des naissances, T0.9).
///
/// Sauvegarde et restauration passent par Etat. Restaurer un état antérieur à des attributions
/// déjà utilisées redonne les mêmes identifiants : c'est un rejeu, pas une réutilisation ; la
/// garantie « jamais deux fois la même valeur » porte sur une histoire sans retour en arrière.
class GenerateurIds {
 public:
  /// État sauvegardable : le dernier identifiant attribué (0 : aucun). Toute valeur est un état
  /// valide ; dernier == 2^64 - 1 : générateur épuisé.
  struct Etat {
    std::uint64_t dernier{};

    friend constexpr bool operator==(const Etat&, const Etat&) = default;
  };

  /// Générateur neuf : aucun identifiant attribué, le premier sera 1.
  GenerateurIds() noexcept = default;

  /// Reprend après une sauvegarde : le prochain identifiant sera sauvegarde.dernier + 1.
  explicit GenerateurIds(Etat sauvegarde) noexcept;

  /// Non copiable : deux copies attribueraient les mêmes identifiants. Sauvegarder par etat().
  GenerateurIds(const GenerateurIds&) = delete;
  GenerateurIds& operator=(const GenerateurIds&) = delete;

  /// Déplaçable : la destination prend l'état de la source, et la source devient épuisée
  /// (etat().dernier == 2^64 - 1) : elle ne peut plus attribuer aucun identifiant.
  GenerateurIds(GenerateurIds&& source) noexcept;
  GenerateurIds& operator=(GenerateurIds&& source) noexcept;

  ~GenerateurIds() = default;

  /// Attribue l'identifiant suivant, etat().dernier + 1, et le retient comme dernier. Si le
  /// générateur est épuisé, lève std::overflow_error sans changer l'état (jamais de retour à 0).
  /// Ignorer le résultat perd l'identifiant : avertissement du compilateur ([[nodiscard]], T0.6).
  [[nodiscard]] IdEntite suivant();

  /// État courant, pour une sauvegarde.
  Etat etat() const noexcept;

 private:
  std::uint64_t dernier_{};
};

}  // namespace alife::core
