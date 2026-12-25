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
std::optional<std::filesystem::path> chercher_jeu(const std::string& nom,
                                                  std::filesystem::path dossier) {
  while (true) {
    std::filesystem::path fichier = dossier / "graines" / (nom + ".toml");
    std::error_code absent;
    if (std::filesystem::is_regular_file(fichier, absent)) {
      return fichier;
    }
    std::filesystem::path parent = dossier.parent_path();
    if (parent == dossier) {
      return std::nullopt;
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
  const std::optional<std::filesystem::path> fichier = chercher_jeu(*nom, dossier);
  if (!fichier) {
    en_tete.refuser(cle_graines, "jeu introuvable ; cherché sous le nom graines/" + *nom +
                                     ".toml dans " + en_utf8(dossier) +
                                     " et dans chacun de ses dossiers parents");
    return {};
  }
  Fautes fautes{*fichier};
  std::vector<std::uint64_t> graines = lire_jeu(*fichier, fautes);
  fautes.verser_dans(fautes_du_jeu);
  return graines;
}

}  // namespace alife::scenario
