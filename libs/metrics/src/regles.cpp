// SPDX-License-Identifier: MIT
#include "regles.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>

// Contrat : alife/metrics/serie.hpp (DefinitionSerie), et fiche T0.10, section 1 (table E).
//
// Ces formes dispensent un champ de CSV de tout guillemet et, avec le préfixe que met l'export,
// évitent à un nom de fichier tous les pièges de Windows. Source : fiches de référence « CSV et
// nombres en texte », section 1, et « Écrire des fichiers avec la bibliothèque standard »,
// section 2 (dossier « conception/08 Références »).
//
// Les caractères sont comparés un à un, sans <cctype>, dont les réponses dépendent de la
// « locale ». Un octet au-delà de l'ASCII est refusé, que le type char soit signé ou non.

namespace alife::metrics {

namespace {

constexpr std::size_t longueur_max_nom = 64;

[[noreturn]] void refuser(std::string_view quoi, std::string_view contenu, const char* attendu) {
  throw std::invalid_argument("alife::metrics, déclaration : " + std::string{quoi} + " « " +
                              std::string{contenu} + " » ; il faut " + attendu);
}

bool est_lettre(char caractere) {
  return caractere >= 'a' && caractere <= 'z';
}

bool permis_dans_un_nom(char caractere) {
  return est_lettre(caractere) || (caractere >= '0' && caractere <= '9') || caractere == '_';
}

bool permis_dans_un_texte(char caractere) {
  return caractere >= ' ' && caractere <= '~' && caractere != ',' && caractere != '"';
}

}  // namespace

void verifier_nom(std::string_view quoi, std::string_view nom) {
  if (nom.empty() || nom.size() > longueur_max_nom || !est_lettre(nom.front()) ||
      !std::all_of(nom.begin(), nom.end(), permis_dans_un_nom)) {
    refuser(quoi, nom,
            "une lettre minuscule, puis des lettres minuscules, des chiffres ou « _ », sans "
            "accent, 64 caractères au plus");
  }
}

void verifier_texte(std::string_view quoi, std::string_view contenu) {
  if (contenu.empty() || !std::all_of(contenu.begin(), contenu.end(), permis_dans_un_texte)) {
    refuser(quoi, contenu,
            "au moins un caractère, sans accent, virgule, guillemet ni fin de ligne");
  }
}

double valeur_recue(double valeur) noexcept {
  return valeur == 0.0 ? 0.0 : valeur;  // -0 == 0
}

}  // namespace alife::metrics
