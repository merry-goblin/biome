// SPDX-License-Identifier: MIT
#include "graines.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

#include "alife/scenario/lecture.hpp"
#include "document.hpp"
#include "section.hpp"

namespace alife::scenario {

namespace {

namespace fs = std::filesystem;

constexpr const char* cle_graines = "graines";

/// Les graines écrites dans cette liste ; s'arrête à la première faute, une seule par clé.
std::vector<std::uint64_t> lire_liste(Section& section, const toml::array& liste) {
  if (liste.empty()) {
    section.refuser(cle_graines, "doit contenir une graine au moins");
    return {};
  }
  std::vector<std::uint64_t> graines;
  std::set<std::int64_t> deja_vues;
  for (std::size_t rang = 0; rang < liste.size(); ++rang) {
    const std::optional<std::int64_t> graine = liste[rang].value_exact<std::int64_t>();
    if (!graine || *graine < 0) {
      section.refuser_element(cle_graines, rang,
                              "une graine est un nombre entier de 0 à 9223372036854775807, écrit "
                              "sans point");
      return {};
    }
    if (!deja_vues.insert(*graine).second) {
      section.refuser_element(cle_graines, rang, "cette graine est déjà dans la liste");
      return {};
    }
    graines.push_back(static_cast<std::uint64_t>(*graine));
  }
  return graines;
}

/// Le dossier où est ce fichier, en chemin absolu et sans « .. » : on peut en remonter les parents.
std::filesystem::path dossier_de(const std::filesystem::path& chemin) {
  std::error_code erreur;
  return std::filesystem::absolute(chemin.parent_path() / "graines", erreur)
      .lexically_normal()
      .parent_path();
}

/// Le jeu de ce nom le plus proche : dans ce dossier, puis dans chacun de ses parents.
struct Recherche {
  fs::path fichier{};         ///< vide si aucun dossier n'a rien à ce nom
  std::string empechement{};  ///< pourquoi ce fichier ne peut pas servir ; vide s'il le peut
};

/// Vrai s'il n'y a rien à cet endroit ; faux dans le doute, et pour un lien sans cible.
bool absent(const fs::path& chemin) {
  std::error_code erreur;
  return fs::symlink_status(chemin, erreur).type() == fs::file_type::not_found;
}

/// Pourquoi ce qu'il y a là ne peut pas servir de jeu ; vide si c'est un fichier.
std::string empechement_de(const fs::path& chemin) {
  std::error_code erreur;
  switch (fs::status(chemin, erreur).type()) {  // au bout des liens
    case fs::file_type::regular:
      return {};
    case fs::file_type::not_found:
      return "c'est un lien sans cible";
    case fs::file_type::none:
      return refus_du_systeme(erreur);
    default:
      return "ce n'est pas un fichier";
  }
}

/// Seule une absence certaine fait remonter d'un dossier. Tout le reste arrête la recherche : le
/// jeu du même nom d'un dossier parent aurait sans doute d'autres graines.
Recherche chercher_jeu(const std::string& nom, fs::path dossier) {
  while (true) {
    const fs::path jeux = dossier / "graines";
    std::error_code erreur;
    if (!absent(jeux) && fs::status(jeux, erreur).type() == fs::file_type::not_found) {
      return {jeux, "c'est un lien sans cible"};
    }
    const fs::path fichier = jeux / (nom + ".toml");
    if (!absent(fichier)) {
      return {fichier, empechement_de(fichier)};
    }
    fs::path parent = dossier.parent_path();
    if (parent == dossier) {
      return {};
    }
    dossier = std::move(parent);
  }
}

std::vector<std::uint64_t> lire_jeu(const std::filesystem::path& fichier, Fautes& fautes) {
  const std::optional<std::string> contenu = lire_octets(fichier, fautes);
  if (!contenu) {
    return {};
  }
  const std::optional<toml::table> table = analyser_toml(*contenu, fautes);
  if (!table) {
    return {};
  }
  Section racine{*table, fautes};
  std::vector<std::uint64_t> graines;
  if (const toml::node* const valeur = racine.exiger(cle_graines)) {
    if (const toml::array* const liste = valeur->as_array()) {
      graines = lire_liste(racine, *liste);
    } else {
      racine.refuser(cle_graines, "doit être une liste de graines, comme [1, 2, 3]");
    }
  }
  racine.refuser_inconnues();
  return graines;
}

}  // namespace

std::vector<std::uint64_t> lire_graines(Section& en_tete, const std::filesystem::path& chemin,
                                        std::vector<Erreur>& fautes_du_jeu) {
  const toml::node* const valeur = en_tete.exiger(cle_graines);
  if (valeur == nullptr) {
    return {};
  }
  if (const toml::array* const liste = valeur->as_array()) {
    return lire_liste(en_tete, *liste);
  }
  if (!valeur->is_string()) {
    en_tete.refuser(cle_graines,
                    "doit être une liste de graines, comme [1, 2, 3], ou le nom d'un jeu, comme "
                    "\"reference_20\"");
    return {};
  }
  const std::optional<std::string> nom = en_tete.nom_de_fichier(cle_graines);
  if (!nom) {
    return {};
  }
  const std::filesystem::path dossier = dossier_de(chemin);
  const Recherche jeu = chercher_jeu(*nom, dossier);
  if (jeu.fichier.empty()) {
    en_tete.refuser(cle_graines, "jeu introuvable ; cherché sous le nom graines/" + *nom +
                                     ".toml dans " + en_utf8(dossier) +
                                     " et dans chacun de ses dossiers parents");
    return {};
  }
  if (!jeu.empechement.empty()) {
    en_tete.refuser(cle_graines,
                    "le jeu le plus proche ne peut pas être lu, et aucun autre n'est "
                    "pris à sa place : " +
                        en_utf8(jeu.fichier) + " (" + jeu.empechement + ")");
    return {};
  }
  Fautes fautes{jeu.fichier};
  std::vector<std::uint64_t> graines = lire_jeu(jeu.fichier, fautes);
  fautes.verser_dans(fautes_du_jeu);
  return graines;
}

}  // namespace alife::scenario
