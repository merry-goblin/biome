// SPDX-License-Identifier: MIT
#include "alife/metrics/evenements.hpp"

#include <cstddef>
#include <initializer_list>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>

#include "alife/core/identifiant.hpp"
#include "alife/core/temps.hpp"
#include "regles.hpp"

// Contrat : alife/metrics/evenements.hpp, et fiche T0.10, section 1 (table E).

namespace alife::metrics {

namespace {

[[noreturn]] void refuser(const DefinitionEvenements& definition, const std::string& raison) {
  throw std::invalid_argument("alife::metrics, événements « " + definition.nom + " » : " + raison);
}

/// Vérifie le champ de ce rang, et que son nom est encore libre.
void verifier_champ(const DefinitionEvenements& definition, std::size_t rang) {
  const Champ& champ = definition.champs[rang];
  const std::string du_type = "type d'événements « " + definition.nom + " » : ";
  verifier_nom(du_type + "nom de champ", champ.nom);
  const std::string du_champ = du_type + "champ « " + champ.nom + " » : ";
  verifier_texte(du_champ + "unité", champ.unite);
  verifier_texte(du_champ + "description", champ.description);
  if (champ.nom == "t_us" || champ.nom == "entite") {
    refuser(definition, "« " + champ.nom + " » est déjà une colonne de tout fichier d'événements");
  }
  for (std::size_t autre = 0; autre < rang; ++autre) {
    if (definition.champs[autre].nom == champ.nom) {
      refuser(definition, "deux champs s'appellent « " + champ.nom + " »");
    }
  }
}

}  // namespace

Evenements::Evenements(DefinitionEvenements definition_type)
    : definition_{std::move(definition_type)} {
  verifier_nom("nom de type d'événements", definition_.nom);
  verifier_texte("type d'événements « " + definition_.nom + " » : description",
                 definition_.description);
  for (std::size_t rang = 0; rang < definition_.champs.size(); ++rang) {
    verifier_champ(definition_, rang);
  }
}

const DefinitionEvenements& Evenements::definition() const noexcept {
  return definition_;
}

void Evenements::noter(core::Instant instant, core::IdEntite entite,
                       std::initializer_list<double> valeurs) {
  if (valeurs.size() != definition_.champs.size()) {
    refuser(definition_, std::to_string(valeurs.size()) + " valeur(s), pour " +
                             std::to_string(definition_.champs.size()) + " champ(s)");
  }
  if (!instants_.empty() && instant < instants_.back()) {
    refuser(definition_, "l'instant " + std::to_string(instant.microsecondes()) +
                             " µs est avant celui de l'événement précédent (" +
                             std::to_string(instants_.back().microsecondes()) + " µs)");
  }
  // L'instant s'ajoute en dernier : c'est lui que compte nombre(). Si la mémoire a manqué pendant
  // un appel précédent, l'entité et les valeurs de l'événement perdu sont restées : on les retire.
  entites_.resize(nombre());
  valeurs_.resize(nombre() * valeurs.size());
  for (const double valeur : valeurs) {
    valeurs_.push_back(valeur_recue(valeur));
  }
  entites_.push_back(entite);
  instants_.push_back(instant);
}

std::size_t Evenements::nombre() const noexcept {
  return instants_.size();
}

Evenement Evenements::evenement(std::size_t rang) const {
  if (rang >= nombre()) {
    throw std::out_of_range("alife::metrics, événements « " + definition_.nom + " » : rang " +
                            std::to_string(rang) + " demandé, pour " + std::to_string(nombre()) +
                            " événement(s) numérotés à partir de 0");
  }
  const std::size_t nb_champs = definition_.champs.size();
  return {instants_[rang], entites_[rang],
          std::span{valeurs_}.subspan(rang * nb_champs, nb_champs)};
}

}  // namespace alife::metrics
