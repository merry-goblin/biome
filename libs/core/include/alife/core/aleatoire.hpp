// SPDX-License-Identifier: MIT
#pragma once

#include <compare>
#include <cstdint>

#include "alife/core/identifiant.hpp"
#include "alife/core/philox.hpp"

// Aléatoire à compteur (tranche T0.6, ADR-0024). Contrat complet : fiche de tranche
// « conception/07 Tranches/T0.6 - Aléatoire à compteur.md », section 1.
//
// Un tirage est une fonction pure de (graine, entité, usage, numéro de pas, rang) : rien à
// sauvegarder, rien à synchroniser, et le résultat ne dépend ni de l'ordre des entités ni du
// nombre de threads.
//
//   const Aleatoire aleatoire{graine};
//   FluxAleatoire flux = aleatoire.flux(id, Usage::Mouvement, NumeroPas{n});
//   const double angle = 2.0 * std::numbers::pi * flux.uniforme();
//
// Règles d'emploi, que core ne peut pas vérifier (les enfreindre donne des tirages identiques là
// où on les croit indépendants) :
//   1. un usage appartient à un seul système, donc à une seule horloge : c'est ce qui permet à
//      deux horloges d'avoir le même numéro de pas sans que leurs tirages se confondent ;
//   2. pour une entité, un usage et un pas, on ouvre un seul flux et on y prend tous les tirages à
//      la suite ; ou bien plusieurs flux dont les plages de blocs ne se recouvrent pas ;
//   3. le numéro de pas d'une horloge ne revient jamais en arrière au cours d'une simulation.

namespace alife::core {

/// À quoi sert un tirage : sépare les flux, si bien qu'ajouter un tirage à un usage ne décale pas
/// ceux des autres.
///
/// Les valeurs sont figées : elles entrent dans chaque tirage, en changer une change toutes les
/// simulations. Ajouter un usage : prendre le premier numéro libre de 5 à 239, et écrire ici son
/// système et son horloge. Ne jamais renuméroter, supprimer ni réemployer un numéro : un usage
/// abandonné reste dans la liste, avec la mention « retiré ». 0 n'est attribué à aucun usage ;
/// 240 à 255 sont réservés aux tests, aux benchmarks et aux prototypes.
enum class Usage : std::uint8_t {
  /// État de départ des entités et du monde ; au pas 0 seulement.
  PlacementInitial = 1,
  /// Déplacement (marche aléatoire du monde de particules, T0.11) ; horloge du corps.
  Mouvement = 2,
  /// Bruit des neurones ; horloge neuronale.
  BruitNeuronal = 3,
  /// Bruit des variables du climat (tirages du monde) ; horloge du climat.
  Climat = 4,
  /// Tests, benchmarks et prototypes ; jamais dans une simulation.
  Essai = 255,
};

/// Numéro d'un pas de l'horloge à laquelle appartient l'usage : 0 pour le premier pas, puis 1,
/// 2… Ce n'est PAS un temps en microsecondes ; type distinct pour que l'un ne puisse pas être
/// passé à la place de l'autre. Construction explicite : NumeroPas{n}.
struct NumeroPas {
  std::uint64_t valeur{};

  friend constexpr bool operator==(const NumeroPas&, const NumeroPas&) = default;
  friend constexpr auto operator<=>(const NumeroPas&, const NumeroPas&) = default;
};

/// Suite de tirages d'une entité (ou du monde), pour un usage et un pas. Obtenue par
/// Aleatoire::flux ou Aleatoire::flux_monde. Objet léger et local à une fonction ; non
/// synchronisé : un flux n'est employé que par un thread. Il ne dépend plus de l'Aleatoire qui l'a
/// ouvert : il reste valable, avec les mêmes tirages, après la destruction de celui-ci.
///
/// La suite est faite de mots de 32 bits : les quatre mots du bloc premier_bloc, d'indice
/// croissant, puis ceux du bloc suivant, etc. Chaque tirage prend les mots suivants, dans l'ordre,
/// sans en sauter ; le nombre de mots pris fait partie du contrat.
///
/// Erreurs, communes à tous les tirages ; dans les deux cas, la position du flux ne change pas :
///   - std::invalid_argument si un paramètre est hors de son domaine (NaN et infinis compris),
///     vérifié avant de prendre le moindre mot ;
///   - std::overflow_error si le tirage demande un mot au-delà du bloc 2^32 - 1 : le flux ne
///     repart jamais du bloc 0.
///
/// Valeurs identiques sur toutes les plateformes : mot, uniforme, uniformef, entier, bernoulli.
/// normale, exponentielle et poisson emploient std::log, std::cos et std::exp : mêmes valeurs pour
/// un même binaire seulement (ADR-0025, ADR-0043) ; leur consommation, elle, est partout la même.
class FluxAleatoire {
 public:
  /// Plus grande moyenne acceptée par poisson().
  static constexpr double moyenne_poisson_max = 10.0;

  /// Non copiable : une copie redonnerait les mêmes tirages.
  FluxAleatoire(const FluxAleatoire&) = delete;
  FluxAleatoire& operator=(const FluxAleatoire&) = delete;

  /// Déplaçable : la destination continue la suite de la source, et la source devient épuisée
  /// (tout tirage valide y lève std::overflow_error).
  FluxAleatoire(FluxAleatoire&& source) noexcept;
  FluxAleatoire& operator=(FluxAleatoire&& source) noexcept;

  ~FluxAleatoire() = default;

  /// Mot brut de 32 bits. Prend 1 mot.
  [[nodiscard]] std::uint32_t mot();

  /// Uniforme sur [0, 1), jamais 1 : ((m2 * 2^32 + m1) >> 11) * 2^-53, où m1 est le premier mot
  /// pris et m2 le second. Prend 2 mots.
  [[nodiscard]] double uniforme();

  /// Uniforme sur [0, 1) en simple précision, jamais 1 : (m1 >> 8) * 2^-24. Prend 1 mot.
  [[nodiscard]] float uniformef();

  /// Entier uniforme sur [0, borne), sans biais. borne >= 1. Méthode de Lemire : p = m1 * borne
  /// sur 64 bits ; si les 32 bits bas de p sont inférieurs à 2^32 mod borne, le mot est rejeté et
  /// on recommence avec le suivant ; sinon le résultat est p >> 32. Prend 1 mot, plus 1 par rejet
  /// (moins d'un rejet en moyenne ; aucun si borne est une puissance de deux).
  [[nodiscard]] std::uint32_t entier(std::uint32_t borne);

  /// Vrai avec la probabilité donnée, dans [0, 1] : uniforme() < probabilite. Jamais vrai pour 0,
  /// toujours vrai pour 1. Prend 2 mots, y compris pour 0 et 1.
  [[nodiscard]] bool bernoulli(double probabilite);

  /// Loi normale. moyenne finie ; ecart_type fini et >= 0 (0 : le résultat est la moyenne).
  /// Box-Muller, cosinus seul : avec u1 puis u2 = uniforme(), en double et dans cet ordre,
  ///   moyenne + ecart_type * (sqrt(-2 * ln(1 - u1)) * cos((2 * pi) * u2)).
  /// L'écart à la moyenne ne dépasse pas 8,58 écarts-types. Jamais NaN ; jamais -0 si la moyenne
  /// n'est pas -0. Prend 4 mots.
  [[nodiscard]] double normale(double moyenne, double ecart_type);

  /// Loi exponentielle de moyenne 1 / taux. taux fini et > 0. Vaut
  /// (0 - ln(1 - uniforme())) / taux. Jamais négatif, ni -0, ni NaN ; au plus 36,8 / taux (infini
  /// si ce quotient déborde, pour un taux inférieur à 3e-307). Prend 2 mots.
  [[nodiscard]] double exponentielle(double taux);

  /// Loi de Poisson. moyenne comprise entre 0 et moyenne_poisson_max (0 : toujours 0). Inversion
  /// séquentielle en double : u = uniforme(), p = exp(-moyenne), f = p, x = 0 ; tant que u >= f :
  /// x = x + 1, p = p * (moyenne / x), et f = f + p. La boucle s'arrête aussi, en rendant x, dès
  /// que f + p == f : la somme arrondie peut plafonner sous u, et la boucle serait alors sans fin.
  /// Résultat inférieur ou égal à 64. Prend 2 mots.
  [[nodiscard]] std::uint32_t poisson(double moyenne);

 private:
  friend class Aleatoire;

  /// compteur : champs déjà répartis (voir Aleatoire), le mot 0 étant le premier bloc.
  FluxAleatoire(ClePhilox cle, BlocPhilox compteur) noexcept;

  /// Lève std::overflow_error s'il reste moins de `nombre` mots à partir du mot de rang `rang`.
  static void exiger(std::uint64_t rang, std::uint64_t nombre);

  /// Mot de ce rang, inférieur à 2^34. Ne change pas la position ; calcule le bloc du mot
  /// seulement si ce n'est pas celui gardé en mémoire.
  std::uint32_t mot_de_rang(std::uint64_t rang) noexcept;

  ClePhilox cle_{};
  BlocPhilox compteur_{};     ///< compteur_[0] : numéro du bloc gardé dans bloc_
  BlocPhilox bloc_{};         ///< dernier bloc calculé, si bloc_calcule_
  std::uint64_t position_{};  ///< prochain mot, depuis le mot 0 du bloc 0 ; 2^34 : flux épuisé
  bool bloc_calcule_{false};
};

/// Source des tirages d'une simulation : ne contient que la graine. Copiable, sans état
/// modifiable : le même objet peut servir à tous les threads à la fois.
///
/// Répartition des champs, sans hachage, donc sans collision possible. Clé : k0 = 32 bits bas de
/// la graine, k1 = 32 bits hauts. Compteur : usage (8 bits), entité (40), numéro de pas (48) et
/// bloc (32) mis bout à bout, du poids fort au poids faible, dans un nombre de 128 bits dont c0
/// est le mot de poids faible :
///   c0 = bloc                       c2 = (pas >> 32) | ((entité mod 2^16) << 16)
///   c1 = pas mod 2^32               c3 = (entité >> 16) | (usage << 24)
class Aleatoire {
 public:
  /// Plus grand identifiant accepté : 2^40 - 1, soit environ mille milliards d'entités.
  static constexpr IdEntite entite_max{(std::uint64_t{1} << 40U) - 1U};

  /// Plus grand numéro de pas accepté : 2^48 - 1, soit environ 2 230 ans à 250 µs par pas.
  static constexpr NumeroPas pas_max{(std::uint64_t{1} << 48U) - 1U};

  /// Toute graine est valide, 0 compris.
  explicit Aleatoire(std::uint64_t graine) noexcept;

  /// Flux de cette entité, pour cet usage et ce pas ; il commence au premier mot du bloc
  /// premier_bloc (un bloc : 4 mots). Mêmes arguments, mêmes tirages. premier_bloc donne un accès
  /// direct : le flux ouvert au bloc b est la suite du flux ouvert au bloc 0, après 4 * b mots.
  ///
  /// Lève std::invalid_argument pour IdEntite{0}, « aucune entité » (tirage du monde : voir
  /// flux_monde) ; std::out_of_range si l'entité dépasse entite_max ou le pas pas_max. Si l'entité
  /// et le pas sont tous deux invalides, c'est l'erreur sur l'entité qui est levée.
  [[nodiscard]] FluxAleatoire flux(IdEntite entite, Usage usage, NumeroPas pas,
                                   std::uint32_t premier_bloc = 0) const;

  /// Flux du monde lui-même (climat, placement de départ) : tirages qui n'appartiennent à aucune
  /// entité. Le champ entité vaut 0, qui n'est jamais attribué : aucune confusion possible avec
  /// une entité. Lève std::out_of_range si le pas dépasse pas_max.
  [[nodiscard]] FluxAleatoire flux_monde(Usage usage, NumeroPas pas,
                                         std::uint32_t premier_bloc = 0) const;

 private:
  ClePhilox cle_{};
};

}  // namespace alife::core
