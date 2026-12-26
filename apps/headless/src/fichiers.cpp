// SPDX-License-Identifier: MIT
#include "fichiers.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <vector>

#include "messages.hpp"

// Raisons de ces précautions : fiche « conception/08 Références/Programme en ligne de commande sous
// Linux et Windows.md », section 6. Un dossier est toujours lu en entier avant d'agir : sous
// Windows, un parcours encore ouvert empêche de le renommer.

namespace alife::headless {

namespace {

namespace fs = std::filesystem;
using namespace std::chrono_literals;

// --- Nouveaux essais ----------------------------------------------------------------------------

enum class Essai : std::uint8_t { Reussi, ARefaire, SansEspoir };

/// Fait cette opération, et la refait tant qu'elle est à refaire, pendant trois secondes au plus.
/// Les pauses laissent la main au programme qui tient le fichier.
template <class Operation>
void insister(const Operation& operation) {
  constexpr std::chrono::milliseconds patience = 3s;
  constexpr std::chrono::milliseconds attente_max = 100ms;
  const auto limite = std::chrono::steady_clock::now() + patience;
  std::chrono::milliseconds attente = 10ms;
  while (operation() == Essai::ARefaire && std::chrono::steady_clock::now() + attente < limite) {
    std::this_thread::sleep_for(attente);
    attente = std::min(2 * attente, attente_max);
  }
}

// --- Noms que ce programme écrit ----------------------------------------------------------------

/// Le nom, s'il est en ASCII ; vide sinon, car ce programme n'en écrit pas d'autres. Sans passer
/// par une conversion, qui lèverait une erreur pour certains noms de Windows.
std::string nom_ascii(const fs::path& chemin) {
  const fs::path seul = chemin.filename();
  std::string nom;
  for (const auto caractere : seul.native()) {
    if (caractere < 0x20 || caractere > 0x7E) {
      return {};
    }
    nom += static_cast<char>(caractere);
  }
  return nom;
}

/// Un nombre de 0 à 2^63 - 1, écrit comme le fait std::to_string : « 5 », pas « 05 ».
bool nom_de_graine(const std::string& nom) {
  std::int64_t graine = -1;
  const auto [arret, erreur] = std::from_chars(nom.data(), nom.data() + nom.size(), graine);
  return erreur == std::errc{} && graine >= 0 && std::to_string(graine) == nom;
}

/// Ce que metrics::exporter écrit pour une graine : « schema.csv », d'abord sous un nom provisoire,
/// « serie_<nom>.csv » et « evenements_<nom>.csv », où <nom> est un nom simple de metrics. Plus
/// étroit que « serie_*.csv » : « serie_particules - Copie.csv » est à l'utilisateur.
bool nom_de_mesures(std::string_view nom) {
  constexpr std::string_view extension = ".csv";
  if (nom == "schema.csv" || nom == "schema.csv.tmp") {
    return true;
  }
  if (!nom.ends_with(extension)) {
    return false;
  }
  nom.remove_suffix(extension.size());
  for (const std::string_view debut : {"serie_", "evenements_"}) {
    if (nom.starts_with(debut)) {
      nom.remove_prefix(debut.size());
      return !nom.empty() && std::ranges::all_of(nom, [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
      });
    }
  }
  return false;
}

// --- Inventaire ---------------------------------------------------------------------------------

void noter_refus(Inventaire& inventaire, const fs::path& endroit, const std::error_code& refus) {
  if (!inventaire.erreur) {
    inventaire.illisible = endroit;
    inventaire.erreur = refus;
  }
}

/// Range chaque élément de ce dossier par `ranger(chemin, genre)`. Un élément qui disparaît
/// entre-temps n'y est plus ; les liens ne sont pas suivis, ce qu'ils désignent est ailleurs.
template <class Rangement>
void trier(Inventaire& inventaire, const fs::path& dossier, const Rangement& ranger) {
  std::vector<fs::directory_entry> entrees;
  try {
    for (const fs::directory_entry& entree : fs::directory_iterator{dossier}) {
      entrees.push_back(entree);
    }
  } catch (const fs::filesystem_error& refus) {
    noter_refus(inventaire, dossier, refus.code());
    return;
  }
  for (const fs::directory_entry& entree : entrees) {
    std::error_code refus;
    const fs::file_type genre = entree.symlink_status(refus).type();
    if (genre == fs::file_type::none) {
      noter_refus(inventaire, entree.path(), refus);
    } else if (genre != fs::file_type::not_found) {
      ranger(entree.path(), genre);
    }
  }
}

}  // namespace

Regard regarder(const std::filesystem::path& chemin) {
  std::error_code refus;
  switch (fs::symlink_status(chemin, refus).type()) {
    case fs::file_type::not_found:
      return {.presence = Presence::Rien};
    case fs::file_type::none:
      return {.presence = Presence::Inconnue, .erreur = refus};
    default:
      return {.presence = Presence::QuelqueChose};
  }
}

bool Inventaire::complet() const {
  return !fichiers.empty() && nom_ascii(fichiers.front()) == "verdict.toml";
}

Inventaire inventorier(const std::filesystem::path& dossier) {
  Inventaire inventaire;
  std::error_code refus;
  const fs::file_type genre = fs::symlink_status(dossier, refus).type();
  if (genre == fs::file_type::none) {
    noter_refus(inventaire, dossier, refus);
    return inventaire;
  }
  if (genre != fs::file_type::directory) {
    if (genre != fs::file_type::not_found) {
      inventaire.etrangers.push_back(dossier);
    }
    return inventaire;
  }
  trier(inventaire, dossier, [&](const fs::path& chemin, fs::file_type type) {
    const std::string nom = nom_ascii(chemin);
    if (type == fs::file_type::regular && nom == "verdict.toml") {
      inventaire.fichiers.insert(inventaire.fichiers.begin(), chemin);
    } else if (type == fs::file_type::regular && nom == "rapport.md") {
      inventaire.fichiers.push_back(chemin);
    } else if (type == fs::file_type::directory && nom_de_graine(nom)) {
      inventaire.graines.push_back(chemin);
    } else {
      inventaire.etrangers.push_back(chemin);
    }
  });
  for (const fs::path& graine : inventaire.graines) {
    trier(inventaire, graine, [&](const fs::path& chemin, fs::file_type type) {
      const bool a_nous = type == fs::file_type::regular && nom_de_mesures(nom_ascii(chemin));
      (a_nous ? inventaire.fichiers : inventaire.etrangers).push_back(chemin);
    });
  }
  return inventaire;
}

// --- Renommer, effacer, mesurer -----------------------------------------------------------------

void renommer(const std::filesystem::path& depuis, const std::filesystem::path& vers,
              std::error_code& erreur) {
  insister([&] {
    // Un dossier vide serait remplacé sans bruit par Linux ; et sous Windows, un nom pris et un
    // fichier tenu donnent parfois la même erreur. Seul le nom dit s'il faut insister.
    const Regard cible = regarder(vers);
    if (cible.presence == Presence::QuelqueChose) {
      erreur = std::make_error_code(std::errc::file_exists);
      return Essai::SansEspoir;
    }
    if (cible.presence == Presence::Inconnue) {
      erreur = cible.erreur;
      return Essai::ARefaire;
    }
    fs::rename(depuis, vers, erreur);
    if (!erreur) {
      return Essai::Reussi;
    }
    return regarder(depuis).presence == Presence::Rien ? Essai::SansEspoir : Essai::ARefaire;
  });
}

void effacer(const std::filesystem::path& dossier, std::error_code& erreur) {
  insister([&] {
    const Inventaire inventaire = inventorier(dossier);
    erreur = inventaire.erreur;
    // Ne jamais vérifier après coup que le nom est libre : une autre exécution peut déjà l'avoir
    // repris, et c'est son dossier qu'un nouvel essai effacerait.
    const auto retirer = [&](const fs::path& chemin) {
      std::error_code refus;
      fs::remove(chemin, refus);  // un fichier, ou un dossier vide ; rien d'autre
      if (refus && !erreur) {
        erreur = refus;
      }
    };
    std::ranges::for_each(inventaire.fichiers, retirer);
    for (const fs::path& graine : inventaire.graines) {
      if (std::ranges::none_of(inventaire.etrangers, [&](const fs::path& etranger) {
            return etranger.parent_path() == graine;
          })) {
        retirer(graine);
      }
    }
    if (erreur) {
      return Essai::ARefaire;
    }
    if (!inventaire.etrangers.empty()) {
      erreur = std::make_error_code(std::errc::directory_not_empty);
      return Essai::SansEspoir;
    }
    retirer(dossier);
    return erreur ? Essai::ARefaire : Essai::Reussi;
  });
}

std::uintmax_t taille(const std::filesystem::path& fichier, std::error_code& erreur) {
  std::uintmax_t octets = 0;
  insister([&] {
    octets = fs::file_size(fichier, erreur);
    if (!erreur) {
      return Essai::Reussi;
    }
    return regarder(fichier).presence == Presence::Rien ? Essai::SansEspoir : Essai::ARefaire;
  });
  return erreur ? 0 : octets;
}

std::string a_faire_de(const std::filesystem::path& dossier) {
  const Inventaire inventaire = inventorier(dossier);
  std::string supprimer = "supprimer " + citer(dossier);
  if (!inventaire.etrangers.empty()) {
    const fs::path& etranger = inventaire.etrangers.front();
    if (etranger == dossier) {
      return "ranger ailleurs " + citer(dossier) + ", que ce programme n'a pas écrit";
    }
    return "ranger ailleurs " + citer(etranger) +
           ", que ce programme n'a pas écrit, et tout ce qui est à garder, puis " + supprimer;
  }
  if (inventaire.erreur) {
    return "regarder ce que contient " + citer(inventaire.illisible) +
           ", que ce programme n'a pas pu lire (" + raison(inventaire.erreur) + "), puis " +
           supprimer;
  }
  return supprimer;
}

}  // namespace alife::headless
