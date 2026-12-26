// SPDX-License-Identifier: MIT
#include "section.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

#include "document.hpp"

// Types : `1` convient là où un réel est attendu, jamais `1.0` pour un entier, ni `true` pour un
// nombre. D'où value_exact partout : value convertirait en silence (fiche T, section 4).

namespace alife::scenario {

namespace {

// --- Textes des messages ------------------------------------------------------------------------

/// Ce qui est écrit dans le fichier, tel qu'on le reconnaît : « "8" », « 20.0 », « true ».
std::string decrire(const toml::node& valeur) {
  if (const auto mot = valeur.value_exact<std::string>()) {
    return entre_guillemets(*mot);
  }
  if (const auto nombre = valeur.value_exact<std::int64_t>()) {
    return std::to_string(*nombre);
  }
  if (const auto nombre = valeur.value_exact<double>()) {
    return ecrire_reel(*nombre);
  }
  if (const auto reponse = valeur.value_exact<bool>()) {
    return *reponse ? "true" : "false";
  }
  if (const toml::array* const liste = valeur.as_array()) {
    return liste->empty() ? "une liste vide"
                          : "une liste de longueur " + std::to_string(liste->size());
  }
  return valeur.is_table() ? "une section" : "une date de calendrier";
}

/// « a, b ou c ».
std::string enumerer(std::span<const std::string_view> mots) {
  std::string liste;
  for (std::size_t rang = 0; rang < mots.size(); ++rang) {
    if (rang > 0) {
      liste += rang + 1 == mots.size() ? " ou " : ", ";
    }
    liste += mots[rang];
  }
  return liste;
}

/// Une clé telle qu'elle s'écrit : sans guillemets si elle peut s'en passer (TOML 1.0).
std::string ecrire_cle(std::string_view cle) {
  const bool simple = !cle.empty() && std::ranges::all_of(cle, [](char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
           c == '-';
  });
  return simple ? std::string{cle} : entre_guillemets(cle);
}

/// Le texte le plus court qui redonne ce nombre.
template <class Reel>
std::string ecrire_au_plus_court(Reel nombre) {
  constexpr auto sans_exposant_min = static_cast<Reel>(1e-6);
  constexpr auto sans_exposant_max = static_cast<Reel>(1e15);
  const Reel taille = std::abs(nombre);
  const bool sans_exposant =
      taille == Reel{0} || (taille >= sans_exposant_min && taille < sans_exposant_max);
  std::array<char, 32> chiffres{};  // assez : 25 caractères au plus, « -0.0000012… »
  const auto ecrit =
      std::to_chars(chiffres.data(), chiffres.data() + chiffres.size(), nombre,
                    sans_exposant ? std::chars_format::fixed : std::chars_format::scientific);
  std::string resultat{chiffres.data(), ecrit.ptr};
  if (sans_exposant && resultat.find('.') == std::string::npos) {
    resultat += ".0";
  }
  return resultat;
}

// --- Règles -------------------------------------------------------------------------------------

/// Le `double` de ce nombre, écrit avec ou sans point ; un entier trop long pour un `double` est
/// arrondi au plus proche.
std::optional<double> nombre_dans(const toml::node& valeur) {
  if (const auto nombre = valeur.value_exact<std::int64_t>()) {
    return static_cast<double>(*nombre);
  }
  return valeur.value_exact<double>();
}

/// Noms que Windows donne à des périphériques, quelle que soit l'extension (fiche « Écrire des
/// fichiers avec la bibliothèque standard », section 2).
bool reserve_par_windows(std::string_view nom) {
  if (nom == "con" || nom == "prn" || nom == "aux" || nom == "nul") {
    return true;
  }
  return nom.size() == 4 && (nom.starts_with("com") || nom.starts_with("lpt")) && nom[3] >= '1' &&
         nom[3] <= '9';
}

bool forme_d_un_nom(std::string_view nom) {
  constexpr std::size_t longueur_max = 64;
  const auto lettre = [](char c) { return c >= 'a' && c <= 'z'; };
  return !nom.empty() && nom.size() <= longueur_max && lettre(nom.front()) &&
         std::ranges::all_of(
             nom, [&](char c) { return lettre(c) || (c >= '0' && c <= '9') || c == '_'; });
}

}  // namespace

std::string ecrire_reel(double nombre) {
  return ecrire_au_plus_court(nombre);
}

std::string ecrire_reel(float nombre) {
  return ecrire_au_plus_court(nombre);
}

std::string ecrire_secondes(std::int64_t microsecondes) {
  std::string nombre = ecrire_reel(static_cast<double>(microsecondes) / 1e6);
  if (nombre.ends_with(".0")) {
    nombre.resize(nombre.size() - 2);
  }
  return nombre + " s";
}

// --- Section ------------------------------------------------------------------------------------

Section::Section(const toml::table& racine, Fautes& fautes) : table_{&racine}, fautes_{&fautes} {}

Section::Section(const toml::table& contenu, std::string nom, Fautes& fautes)
    : table_{&contenu},
      prefixe_{std::move(nom) + "."},
      ligne_{contenu.source().begin.line},
      fautes_{&fautes} {}

void Section::connaitre(std::string_view cle) {
  if (std::ranges::find(connues_, cle) == connues_.end()) {
    connues_.push_back(cle);
  }
}

const toml::node* Section::chercher(std::string_view cle) {
  connaitre(cle);
  return table_->get(cle);
}

const toml::node* Section::chercher(std::string_view cle, bool facultative) {
  const toml::node* const valeur = chercher(cle);
  if (valeur == nullptr && !facultative) {
    noter(ligne_, cle, "manque ; cette clé est obligatoire");
  }
  return valeur;
}

bool Section::contient(std::string_view cle) {
  return chercher(cle) != nullptr;
}

const toml::node* Section::exiger(std::string_view cle) {
  return chercher(cle, false);
}

void Section::noter(std::size_t ligne, std::string_view cle, std::string_view raison) {
  fautes_->noter(ligne, prefixe_ + ecrire_cle(cle), raison);
}

void Section::noter_valeur(const toml::node& valeur, std::string_view cle,
                           std::string_view raison) {
  noter(valeur.source().begin.line, cle, std::string{raison} + " (lu : " + decrire(valeur) + ")");
}

void Section::refuser(std::string_view cle, std::string_view raison) {
  if (const toml::node* const valeur = table_->get(cle)) {
    noter_valeur(*valeur, cle, raison);
  }
}

void Section::refuser_element(std::string_view cle, std::size_t rang, std::string_view raison) {
  const toml::array* const liste = table_->get_as<toml::array>(cle);
  if (liste != nullptr && rang < liste->size()) {
    noter_valeur((*liste)[rang], cle, raison);
  }
}

void Section::refuser_inconnues(std::string_view genre) {
  for (const auto& element : *table_) {
    const toml::key& cle = element.first;
    if (std::ranges::find(connues_, cle.str()) == connues_.end()) {
      noter(cle.source().begin.line, cle.str(),
            "clé inconnue ; possibles" +
                (genre.empty() ? std::string{} : " pour " + std::string{genre}) + " : " +
                enumerer(connues_));
    }
  }
}

// --- Valeurs ------------------------------------------------------------------------------------

std::optional<double> Section::reel_dans(const toml::node& valeur, std::string_view cle,
                                         const Domaine& domaine) {
  const std::optional<double> nombre = nombre_dans(valeur);
  if (!nombre) {
    noter_valeur(valeur, cle, "doit être un nombre");
    return std::nullopt;
  }
  // Un NaN n'est dans aucun domaine : toute comparaison avec lui est fausse.
  if (*nombre >= domaine.minimum && *nombre <= domaine.maximum) {
    return nombre;
  }
  noter_valeur(valeur, cle, domaine.exigence);
  return std::nullopt;
}

std::optional<double> Section::reel(std::string_view cle, const Domaine& domaine,
                                    std::optional<double> defaut) {
  const toml::node* const valeur = chercher(cle, defaut.has_value());
  return valeur == nullptr ? defaut : reel_dans(*valeur, cle, domaine);
}

std::optional<std::array<double, 2>> Section::paire(std::string_view cle, const Domaine& domaine,
                                                    const char* forme,
                                                    std::optional<std::array<double, 2>> defaut) {
  const toml::node* const valeur = chercher(cle, defaut.has_value());
  if (valeur == nullptr) {
    return defaut;
  }
  const toml::array* const liste = valeur->as_array();
  if (liste == nullptr || liste->size() != 2) {
    noter_valeur(*valeur, cle, std::string{"doit être une liste de deux nombres, "} + forme);
    return std::nullopt;
  }
  const std::optional<double> premier = reel_dans((*liste)[0], cle, domaine);
  if (!premier) {
    return std::nullopt;  // une seule faute par clé
  }
  const std::optional<double> second = reel_dans((*liste)[1], cle, domaine);
  if (!second) {
    return std::nullopt;
  }
  return std::array{*premier, *second};
}

std::optional<std::int64_t> Section::entier(std::string_view cle, const DomaineEntier& domaine) {
  const toml::node* const valeur = chercher(cle, false);
  if (valeur == nullptr) {
    return std::nullopt;
  }
  const std::optional<std::int64_t> nombre = valeur->value_exact<std::int64_t>();
  if (!nombre) {
    noter_valeur(*valeur, cle, "doit être un nombre entier, écrit sans point");
    return std::nullopt;
  }
  if (*nombre < domaine.minimum || *nombre > domaine.maximum) {
    noter_valeur(*valeur, cle, domaine.exigence);
    return std::nullopt;
  }
  return nombre;
}

std::optional<std::int64_t> Section::microsecondes(std::string_view cle, const Domaine& domaine,
                                                   std::optional<std::int64_t> defaut) {
  const toml::node* const valeur = chercher(cle, defaut.has_value());
  if (valeur == nullptr) {
    return defaut;
  }
  const std::optional<double> secondes = reel_dans(*valeur, cle, domaine);
  if (!secondes) {
    return std::nullopt;
  }
  // Arrondir, puis vérifier. Tronquer serait faux : 0,000249 * 1e6 donne 248,99999999999997.
  // Jusqu'à 10^15 microsecondes, l'erreur du produit reste sous le quart de microseconde, et la
  // division redonne le double le plus proche du nombre écrit.
  const auto nombre = static_cast<std::int64_t>(std::llround(*secondes * 1e6));
  if (static_cast<double>(nombre) / 1e6 != *secondes) {
    noter_valeur(*valeur, cle,
                 "doit être un nombre entier de microsecondes, donc six décimales au plus");
    return std::nullopt;
  }
  return nombre;
}

std::optional<std::string> Section::nom_de_fichier(std::string_view cle) {
  const toml::node* const valeur = chercher(cle, false);
  if (valeur == nullptr) {
    return std::nullopt;
  }
  std::optional<std::string> nom = valeur->value_exact<std::string>();
  if (!nom || !forme_d_un_nom(*nom)) {
    noter_valeur(*valeur, cle,
                 "doit être un nom entre guillemets : une lettre minuscule, puis des minuscules "
                 "sans accent, des chiffres ou « _ », 64 caractères au plus");
    return std::nullopt;
  }
  if (reserve_par_windows(*nom)) {
    noter_valeur(*valeur, cle, "est un nom réservé par Windows ; en choisir un autre");
    return std::nullopt;
  }
  return nom;
}

std::optional<std::size_t> Section::choix(std::string_view cle,
                                          std::span<const std::string_view> possibles,
                                          std::optional<std::size_t> defaut) {
  const toml::node* const valeur = chercher(cle, defaut.has_value());
  if (valeur == nullptr) {
    return defaut;
  }
  if (const std::optional<std::string> mot = valeur->value_exact<std::string>()) {
    const auto trouve = std::ranges::find(possibles, *mot);
    if (trouve != possibles.end()) {
      return static_cast<std::size_t>(trouve - possibles.begin());
    }
  }
  noter_valeur(*valeur, cle, "valeur inconnue ; possibles : " + enumerer(possibles));
  return std::nullopt;
}

// --- Sections et blocs --------------------------------------------------------------------------

std::optional<Section> Section::section(std::string_view cle, bool obligatoire) {
  const toml::node* const valeur = chercher(cle);
  if (valeur == nullptr) {
    if (obligatoire) {
      noter(ligne_, cle, "la section [" + std::string{cle} + "] manque ; elle est obligatoire");
    }
    return std::nullopt;
  }
  const toml::table* const contenu = valeur->as_table();
  if (contenu == nullptr) {
    noter_valeur(*valeur, cle,
                 "doit être une section, qui commence par une ligne [" + std::string{cle} + "]");
    return std::nullopt;
  }
  return Section{*contenu, prefixe_ + std::string{cle}, *fautes_};
}

std::vector<Section> Section::blocs(std::string_view cle, bool au_moins_un) {
  const std::string en_tete = "[[" + std::string{cle} + "]]";
  std::vector<Section> liste;
  const toml::node* const valeur = chercher(cle);
  const toml::array* const elements = valeur == nullptr ? nullptr : valeur->as_array();
  if (valeur != nullptr && elements == nullptr) {
    noter_valeur(*valeur, cle, "chaque bloc commence par une ligne " + en_tete);
    return liste;
  }
  if (elements == nullptr || elements->empty()) {
    if (au_moins_un) {
      noter(0, cle, "il faut au moins un bloc " + en_tete);
    }
    return liste;
  }
  bool refuse = false;
  for (const toml::node& element : *elements) {
    if (const toml::table* const contenu = element.as_table()) {
      liste.push_back(Section{*contenu, prefixe_ + std::string{cle}, *fautes_});
    } else if (!refuse) {
      refuse = true;  // une seule faute par clé
      noter_valeur(element, cle, "chaque bloc commence par une ligne " + en_tete);
    }
  }
  return liste;
}

}  // namespace alife::scenario
