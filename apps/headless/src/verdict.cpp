// SPDX-License-Identifier: MIT
#include <cstddef>
#include <span>
#include <string>

#include "alife/headless/outputs.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "formatting.hpp"

// verdict.toml. Contrat : alife/headless/sorties.hpp, et fiche T0.12, section 1 (table V). Écrit à
// la main plutôt que par toml++, qui trie les clés et n'écrit pas les réels de la même façon d'une
// version à l'autre (fiche « TOML - lire un fichier avec tomlplusplus », section 5).

namespace alife::headless {

namespace {

/// Un réel pour TOML : « 100 » y serait un entier.
std::string reel(double nombre) {
  std::string chiffres = ecrire(nombre);
  if (chiffres.find_first_not_of("-0123456789") == std::string::npos) {
    chiffres += ".0";
  }
  return chiffres;
}

std::string booleen(bool vrai) {
  return vrai ? "true" : "false";
}

std::string nom_de(scenario::Condition condition) {
  switch (condition) {
    case scenario::Condition::AuMoins:
      return "au_moins";
    case scenario::Condition::AuPlus:
      return "au_plus";
    case scenario::Condition::ConstantA:
      break;
  }
  return "constant_a";
}

std::string bloc_du_critere(const scenario::Critere& critere, const scenario::BilanCritere& bilan) {
  std::string bloc = "\n[[criteres]]\nmetrique = \"" + critere.metrique + "\"\ncondition = \"" +
                     nom_de(critere.condition) + "\"\nvaleur = " + reel(critere.valeur) + "\n";
  if (critere.condition == scenario::Condition::ConstantA) {
    bloc += "tolerance_relative = " + reel(critere.tolerance_relative) + "\n";
  }
  if (critere.date) {
    bloc += "au_us = " + std::to_string(critere.date->microsecondes()) + "\n";
  }
  return bloc + "proportion_graines_min = " + reel(critere.proportion_graines_min) +
         "\ngraines_reussies = " + std::to_string(bilan.graines_reussies) +
         "\nreussi = " + booleen(bilan.reussi) + "\n";
}

std::string bloc_de_la_graine(const scenario::ResultatGraine& resultat) {
  std::string reussis;
  std::string valeurs;
  for (const scenario::Constat& constat : resultat.constats) {
    const char* const separateur = reussis.empty() ? "" : ", ";
    reussis += separateur + booleen(constat.reussi);
    valeurs += separateur + (constat.pire ? reel(constat.pire->valeur) : "nan");
  }
  return "\n[[graines]]\ngraine = " + std::to_string(resultat.graine) + "\nhash = \"" +
         ecrire_hash(resultat.hash) + "\"\nrefus = " + std::to_string(resultat.refus.size()) +
         "\nreussis = [" + reussis + "]\nvaleurs = [" + valeurs + "]\n";
}

}  // namespace

std::string texte_verdict(const scenario::Scenario& scenario,
                          std::span<const scenario::ResultatGraine> resultats) {
  const scenario::Bilan bilan = dresser_bilan(scenario, resultats);
  std::string contenu = "scenario = \"" + scenario.nom + "\"\nreussi = " + booleen(bilan.reussi) +
                        "\nduree_us = " + std::to_string(scenario.fin.microsecondes()) + "\n";
  for (std::size_t rang = 0; rang < scenario.criteres.size(); ++rang) {
    contenu += bloc_du_critere(scenario.criteres[rang], bilan.criteres[rang]);
  }
  for (const scenario::ResultatGraine& resultat : resultats) {
    contenu += bloc_de_la_graine(resultat);
  }
  return contenu;
}

}  // namespace alife::headless
