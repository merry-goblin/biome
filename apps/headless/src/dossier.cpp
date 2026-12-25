// SPDX-License-Identifier: MIT
#include "dossier.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <ios>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#include "messages.hpp"

// Contrat : alife/headless/commande.hpp. Raisons de l'ordre des opérations : fiche « conception/08
// Références/Programme en ligne de commande sous Linux et Windows.md », section 6.
//
// Sous Windows, un dossier où un fichier ou un parcours est encore ouvert ne se renomme pas. Rien
// d'ici ne reste ouvert : un fichier est fermé, et un dossier lu en entier, avant de continuer.

namespace alife::headless {

namespace {

namespace fs = std::filesystem;
using namespace std::chrono_literals;

/// Vrai s'il n'y a rien à cet endroit, pas même un lien sans cible. Dans le doute, faux.
bool nom_libre(const fs::path& chemin) {
  std::error_code absent;
  return fs::symlink_status(chemin, absent).type() == fs::file_type::not_found;
}

// --- Nouveaux essais ----------------------------------------------------------------------------

enum class Essai : std::uint8_t { Reussi, ARefaire, SansEspoir };

/// Fait cette opération, et la refait tant qu'elle est à refaire, pendant trois secondes au plus.
/// Les pauses laissent la main au programme, un antivirus par exemple, qui tient le fichier.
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

/// `erreur` : celle du dernier essai, ou aucune.
void renommer(const fs::path& depuis, const fs::path& vers, std::error_code& erreur) {
  insister([&] {
    // Un dossier vide serait remplacé sans bruit par Linux ; et sous Windows, un nom pris et un
    // fichier tenu donnent parfois la même erreur. Seul le nom dit s'il faut insister.
    if (!nom_libre(vers)) {
      erreur = std::make_error_code(std::errc::file_exists);
      return Essai::SansEspoir;
    }
    fs::rename(depuis, vers, erreur);
    return erreur ? Essai::ARefaire : Essai::Reussi;
  });
}

/// De même. Ne pas vérifier après coup que le nom est libre : une autre exécution peut déjà l'avoir
/// repris, et c'est son dossier qu'un nouvel essai effacerait.
void effacer(const fs::path& dossier, std::error_code& erreur) {
  insister([&] {
    fs::remove_all(dossier, erreur);
    return erreur ? Essai::ARefaire : Essai::Reussi;
  });
}

// --- Ce que ce programme écrit ------------------------------------------------------------------

/// Tout ce que contient un dossier ; rien s'il est illisible.
std::optional<std::vector<fs::directory_entry>> lister(const fs::path& dossier) {
  std::vector<fs::directory_entry> entrees;
  try {
    for (const fs::directory_entry& entree : fs::directory_iterator{dossier}) {
      entrees.push_back(entree);
    }
  } catch (const fs::filesystem_error&) {
    return std::nullopt;
  }
  return entrees;
}

/// Sans suivre les liens : ce qu'un lien désigne est ailleurs, donc à quelqu'un d'autre.
fs::file_type genre(const fs::directory_entry& entree) {
  std::error_code erreur;
  return entree.symlink_status(erreur).type();
}

/// Un nombre de 0 à 2^63 - 1, écrit comme le fait std::to_string : « 5 », pas « 05 ».
bool nom_de_graine(const std::string& nom) {
  std::int64_t graine = -1;
  const auto [arret, erreur] = std::from_chars(nom.data(), nom.data() + nom.size(), graine);
  return erreur == std::errc{} && graine >= 0 && std::to_string(graine) == nom;
}

/// « schema.csv », « serie_<nom>.csv » ou « evenements_<nom>.csv », où <nom> est un nom simple de
/// metrics. Plus étroit que « serie_*.csv » : « serie_particules - Copie.csv » est à l'utilisateur.
bool nom_de_mesures(std::string_view nom) {
  constexpr std::string_view extension = ".csv";
  if (nom == "schema.csv") {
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

/// Quelque chose que ce programme n'a pas écrit dans ce dossier de résultats ; le dossier lui-même
/// si ce n'en est pas un, ou s'il n'est pas complet. Rien si tout vient de ce programme.
std::optional<fs::path> chercher_intrus(const fs::path& resultat) {
  std::error_code erreur;
  if (fs::symlink_status(resultat, erreur).type() != fs::file_type::directory) {
    return resultat;
  }
  const auto entrees = lister(resultat);
  if (!entrees) {
    return resultat;
  }
  bool verdict_present = false;
  for (const fs::directory_entry& entree : *entrees) {
    const std::string nom = en_utf8(entree.path().filename());
    const fs::file_type type = genre(entree);
    if (type == fs::file_type::regular && (nom == "verdict.toml" || nom == "rapport.md")) {
      verdict_present = verdict_present || nom == "verdict.toml";
      continue;
    }
    if (type != fs::file_type::directory || !nom_de_graine(nom)) {
      return entree.path();
    }
    const auto mesures = lister(entree.path());
    if (!mesures) {
      return entree.path();
    }
    for (const fs::directory_entry& mesure : *mesures) {
      if (genre(mesure) != fs::file_type::regular ||
          !nom_de_mesures(en_utf8(mesure.path().filename()))) {
        return mesure.path();
      }
    }
  }
  return verdict_present ? std::nullopt : std::optional{resultat};
}

// --- Contrôles ----------------------------------------------------------------------------------

/// Le dossier de sortie, créé au besoin.
const fs::path& preparer(const fs::path& sortie) {
  std::error_code erreur;
  fs::create_directories(sortie, erreur);
  std::error_code illisible;
  if (!fs::is_directory(sortie, illisible)) {
    throw DemandeRefusee(
        "le dossier de sortie " + citer(sortie) + " ne peut pas être créé : " +
        (nom_libre(sortie) ? raison(erreur ? erreur : illisible) : "un fichier porte ce nom"));
  }
  return sortie;
}

/// Refuse un résultat qui ne peut pas être remplacé.
void controler_l_ancien(const fs::path& resultat, bool remplacer) {
  if (!remplacer) {
    throw DemandeRefusee(citer(resultat) +
                         " existe déjà : ajouter --remplacer pour remplacer ce résultat, ou "
                         "--sortie <dossier> pour écrire ailleurs");
  }
  const std::optional<fs::path> intrus = chercher_intrus(resultat);
  if (!intrus) {
    return;
  }
  throw DemandeRefusee(
      *intrus == resultat
          ? citer(resultat) +
                " n'est pas un résultat complet de ce programme (un dossier, avec son "
                "verdict.toml) : il n'est pas remplacé ; le déplacer, ou écrire ailleurs avec "
                "--sortie <dossier>"
          : citer(resultat) + " contient " + citer(*intrus) +
                ", que ce programme n'a pas écrit : rien n'est remplacé ; ranger ailleurs ce qui "
                "est à garder, puis recommencer");
}

}  // namespace

// --- DossierProvisoire --------------------------------------------------------------------------

DossierProvisoire::DossierProvisoire(std::filesystem::path emplacement)
    : chemin_{std::move(emplacement)} {
  std::error_code erreur;
  if (fs::create_directory(chemin_, erreur)) {
    return;
  }
  if (nom_libre(chemin_) && erreur) {
    throw DemandeRefusee("impossible d'écrire dans le dossier de sortie : " + citer(chemin_) +
                         " ne peut pas être créé (" + raison(erreur) + ")");
  }
  // Le verdict s'écrit en dernier. Ne pas faire jeter un résultat complet, resté là parce qu'un
  // renommage a échoué.
  const bool complet = fs::exists(chemin_ / "verdict.toml", erreur);
  throw DemandeRefusee(
      citer(chemin_) + " existe déjà : " +
      (complet ? "c'est un résultat complet, qu'une autre exécution met en place, ou n'a pas pu "
                 "mettre en place ; si aucune n'est en cours, renommer ce dossier pour le garder, "
                 "ou le supprimer, puis recommencer"
               : "une autre exécution de ce scénario est en cours, ou a été interrompue ; si "
                 "aucune n'est en cours, supprimer ce dossier, puis recommencer"));
}

DossierProvisoire::~DossierProvisoire() {
  if (!a_effacer_) {
    return;
  }
  try {
    std::error_code erreur;
    effacer(chemin_, erreur);        // s'il en reste quelque chose, l'exécution suivante le dira
  } catch (const std::exception&) {  // NOLINT(bugprone-empty-catch) : mémoire épuisée ; de même
  }
}

// --- DossierDeResultats -------------------------------------------------------------------------

DossierDeResultats::DossierDeResultats(const std::filesystem::path& sortie, const std::string& nom,
                                       bool remplacer)
    : definitif_{sortie / nom},
      ancien_{sortie / (nom + ".ancien")},
      provisoire_{preparer(sortie) / (nom + ".tmp")} {
  // Le verrou est pris : aucune autre exécution ne peut plus publier ce résultat. L'inverse,
  // regarder puis prendre, laisserait écraser celui d'une exécution qui finirait entre les deux.
  if (!nom_libre(ancien_)) {
    throw DemandeRefusee(
        citer(ancien_) +
        " existe : c'est un ancien résultat, qu'une autre exécution efface ou n'a pas pu effacer ; "
        "s'il est encore là dans un instant, le supprimer ou le ranger ailleurs, puis recommencer");
  }
  if (!nom_libre(definitif_)) {
    controler_l_ancien(definitif_, remplacer);
    a_remplacer_ = true;
  }
}

const std::filesystem::path& DossierDeResultats::provisoire() const noexcept {
  return provisoire_.chemin();
}

void DossierDeResultats::ecrire_fichier(const std::string& nom, std::string_view contenu) const {
  const fs::path fichier = provisoire() / nom;
  std::ofstream flux{fichier, std::ios::binary};
  flux.write(contenu.data(), static_cast<std::streamsize>(contenu.size()));
  // Un disque plein ne se voit qu'à la fermeture.
  flux.close();
  if (!flux) {
    throw fs::filesystem_error{"écriture", fichier, std::make_error_code(std::errc::io_error)};
  }
}

std::string DossierDeResultats::publier() {
  // Complet, il ne s'efface plus : il change de nom, ou il reste où il est.
  provisoire_.liberer();

  const auto echec = [&](const fs::path& depuis, const fs::path& vers, const std::error_code& cause,
                         const std::string& ou_est_l_ancien) {
    const bool pris = cause == std::errc::file_exists;
    return std::runtime_error(
        "le calcul est fini, mais son résultat n'a pas pu être mis en place : " + citer(depuis) +
        " ne peut pas être renommé en " + citer(vers) + " (" + raison(cause) + ")" +
        (pris ? "" : " ; un de ses fichiers est peut-être ouvert, dans Excel par exemple") +
        "\nRien n'est perdu. Nouveau résultat, complet : " + citer(provisoire()) + ou_est_l_ancien +
        "\nPour finir à la main : " + (pris ? "" : "fermer ces fichiers, ") + "déplacer " +
        citer(definitif_) + " s'il est encore là, puis renommer " + citer(provisoire()) + " en " +
        citer(definitif_));
  };

  std::error_code erreur;
  const bool ecarter = a_remplacer_ && !nom_libre(definitif_);
  if (ecarter) {
    renommer(definitif_, ancien_, erreur);
    if (erreur) {
      throw echec(definitif_, ancien_, erreur, "\nAncien résultat, intact : " + citer(definitif_));
    }
  }
  renommer(provisoire(), definitif_, erreur);
  if (erreur) {
    throw echec(provisoire(), definitif_, erreur,
                ecarter ? "\nAncien résultat, intact : " + citer(ancien_) : "");
  }
  if (!ecarter) {
    return {};
  }

  const auto avertir = [&](const std::string& pourquoi, const std::string& a_faire) {
    return "le nouveau résultat est en place, mais l'ancien n'a pas pu être effacé (" + pourquoi +
           ") ; " + a_faire + "supprimer " + citer(ancien_) +
           " à la main, sans quoi la prochaine exécution de ce scénario sera refusée";
  };
  // Le calcul a pu durer une nuit : quelqu'un a pu ranger là quelque chose depuis le contrôle.
  if (const std::optional<fs::path> intrus = chercher_intrus(ancien_)) {
    return avertir(citer(*intrus) + " n'a pas été écrit par ce programme",
                   "ranger ailleurs ce qui est à garder, puis ");
  }
  effacer(ancien_, erreur);
  return erreur ? avertir(raison(erreur), "") : std::string{};
}

}  // namespace alife::headless
