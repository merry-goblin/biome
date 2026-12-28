// SPDX-License-Identifier: MIT
#include "result_directory.hpp"

#include <exception>
#include <filesystem>
#include <fstream>
#include <ios>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include "files.hpp"
#include "messages.hpp"

// Contrat : alife/headless/commande.hpp. Raisons de l'ordre des opérations : fiche « conception/08
// Références/Programme en ligne de commande sous Linux et Windows.md », section 6.

namespace alife::headless {

namespace {

namespace fs = std::filesystem;

/// Dans le doute, une demande est refusée ; mais ce que le système n'a pas laissé regarder se dit
/// ainsi, et non comme un nom pris.
void reject_if_unreadable(const fs::path& path, const Inspection& inspection) {
  if (inspection.presence == Presence::Unknown) {
    throw RequestRejected("impossible de savoir ce qu'il y a à l'emplacement " + quote(path) +
                         " : " + reason(inspection.error));
  }
}

/// Le dossier de sortie, créé au besoin.
const fs::path& prepare(const fs::path& output) {
  std::error_code creation_error;
  fs::create_directories(output, creation_error);
  std::error_code read_error;
  if (fs::is_directory(output, read_error)) {
    return output;
  }
  std::error_code unreadable;
  const fs::file_type kind = fs::symlink_status(output, unreadable).type();
  std::string why = reason(creation_error ? creation_error : read_error);
  if (kind == fs::file_type::symlink) {
    why = "c'est un lien, et sa cible n'est pas un dossier, ou n'existe pas";
  } else if (kind == fs::file_type::regular) {
    why = "c'est un fichier, pas un dossier";
  }
  throw RequestRejected("impossible d'écrire dans le dossier de sortie " + quote(output) + " : " +
                       why);
}

/// Refuse un résultat qui ne peut pas être remplacé.
void check_old(const fs::path& result, bool replace) {
  if (!replace) {
    throw RequestRejected(quote(result) +
                         " existe déjà : ajouter --remplacer pour remplacer ce résultat, ou "
                         "--sortie <dossier> pour écrire ailleurs");
  }
  const Inventory inventory = take_inventory(result);
  const bool is_a_directory = inventory.foreign_entries.empty() || inventory.foreign_entries.front() != result;
  if (is_a_directory && !inventory.foreign_entries.empty()) {
    throw RequestRejected(quote(result) + " contient " + quote(inventory.foreign_entries.front()) +
                         ", que ce programme n'a pas écrit : rien n'est remplacé ; ranger ailleurs "
                         "ce qui est à garder, puis recommencer");
  }
  if (inventory.error) {
    throw RequestRejected(quote(inventory.unreadable) + " ne peut pas être lu (" +
                         reason(inventory.error) +
                         ") : impossible de savoir si tout y vient de ce programme, donc rien "
                         "n'est remplacé");
  }
  if (!is_a_directory || !inventory.complete()) {
    throw RequestRejected(quote(result) +
                         " n'est pas un résultat complet de ce programme (un dossier, avec son "
                         "verdict.toml) : il n'est pas remplacé ; le déplacer, ou écrire ailleurs "
                         "avec --sortie <dossier>");
  }
}

/// Pourquoi il reste quelque chose d'un dossier à effacer.
std::string why_left_over(const std::error_code& error) {
  return error == std::errc::directory_not_empty ? "il contient autre chose que des résultats"
                                                  : reason(error);
}

/// Une ligne qui dit où est ce résultat, ou qu'il n'y est plus.
std::string locate(const std::string& what, const fs::path& path) {
  return "\n" + what + " : " + quote(path) +
         (inspect(path).presence == Presence::Nothing ? ", qui n'y est plus" : "");
}

}  // namespace

// --- DossierProvisoire --------------------------------------------------------------------------

StagingDirectory::StagingDirectory(std::filesystem::path location)
    : path_{std::move(location)} {
  std::error_code error;
  if (fs::create_directory(path_, error)) {
    return;
  }
  const Inspection inspection = inspect(path_);
  reject_if_unreadable(path_, inspection);
  if (inspection.presence == Presence::Nothing && error) {
    throw RequestRejected("impossible d'écrire dans le dossier de sortie : " + quote(path_) +
                         " ne peut pas être créé (" + reason(error) + ")");
  }
  // Ce dossier est à une autre exécution, peut-être en train de le publier : ne pas le parcourir,
  // car Windows refuserait alors de le renommer. Un regard suffit pour ne pas faire jeter un
  // résultat complet, resté là parce qu'un renommage a échoué.
  const bool complete = inspect(path_ / "verdict.toml").presence == Presence::Something;
  throw RequestRejected(
      quote(path_) + " existe déjà : " +
      (complete ? "c'est un résultat complet, qu'une autre exécution met en place, ou n'a pas pu "
                 "mettre en place ; si aucune n'est en cours, le renommer pour le garder, ou "
               : "une autre exécution de ce scénario est en cours, ou a été interrompue ; si "
                 "aucune n'est en cours, ") +
      unchecked_advice + ", puis recommencer");
}

StagingDirectory::~StagingDirectory() {
  if (!erase_on_exit_) {
    return;
  }
  try {
    std::error_code error;
    erase(path_, error);        // s'il en reste quelque chose, l'exécution suivante le dira
  } catch (const std::exception&) {  // NOLINT(bugprone-empty-catch) : mémoire épuisée ; de même
  }
}

// --- DossierDeResultats -------------------------------------------------------------------------

ResultDirectory::ResultDirectory(const std::filesystem::path& output, const std::string& name,
                                       bool replace)
    : final_path_{output / name},
      old_{output / (name + ".ancien")},
      staging_{prepare(output) / (name + ".tmp")} {
  // Le verrou est pris : aucune autre exécution ne peut plus publier ce résultat. L'inverse,
  // regarder puis prendre, laisserait écraser celui d'une exécution qui finirait entre les deux.
  const Inspection at_old = inspect(old_);
  reject_if_unreadable(old_, at_old);
  if (at_old.presence == Presence::Something) {
    throw RequestRejected(
        quote(old_) +
        " existe : c'est un ancien résultat, qu'une autre exécution efface ou n'a pas pu effacer ; "
        "s'il est encore là dans un instant, " +
        unchecked_advice + ", puis recommencer");
  }
  const Inspection at_final = inspect(final_path_);
  reject_if_unreadable(final_path_, at_final);
  if (at_final.presence == Presence::Something) {
    check_old(final_path_, replace);
    replacing_ = true;
  }
}

const std::filesystem::path& ResultDirectory::staging() const noexcept {
  return staging_.path();
}

void ResultDirectory::write_file(const std::string& name, std::string_view contents) const {
  const fs::path file = staging() / name;
  std::ofstream stream{file, std::ios::binary};
  stream.write(contents.data(), static_cast<std::streamsize>(contents.size()));
  // Un disque plein ne se voit qu'à la fermeture.
  stream.close();
  if (!stream) {
    throw fs::filesystem_error{"écriture", file, std::make_error_code(std::errc::io_error)};
  }
}

std::string ResultDirectory::discard() {
  staging_.release();  // une seule attente : celle d'ici
  std::error_code error;
  erase(staging(), error);
  if (!error) {
    return {};
  }
  return "\nLe dossier provisoire n'est pas effacé en entier (" + why_left_over(error) +
         ") ; " + advice_for(staging()) +
         ", sans quoi la prochaine exécution de ce scénario sera refusée";
}

void ResultDirectory::publish() {
  // Complet, il ne s'efface plus : il change de nom, ou il reste où il est.
  staging_.release();

  const auto failure = [&](const fs::path& from, const fs::path& to, const std::error_code& cause,
                         const std::string& old_location) {
    const bool taken = cause == std::errc::file_exists;
    const bool vanished = inspect(from).presence == Presence::Nothing;
    const bool maybe_open = !taken && !vanished;
    return std::runtime_error(
        "le calcul est fini, mais son résultat n'a pas pu être mis en place : " + quote(from) +
        " ne peut pas être renommé en " + quote(to) + " (" +
        (vanished ? "il a été déplacé, ou supprimé" : reason(cause)) + ")" +
        (maybe_open ? " ; un de ses fichiers est peut-être ouvert, dans Excel par exemple"
                          : "") +
        (vanished ? "" : "\nRien n'est perdu.") + locate("Nouveau résultat, complet", staging()) +
        old_location +
        (vanished ? ""
                 : std::string{"\nPour finir à la main : "} +
                       (maybe_open ? "fermer ces fichiers, " : "") + "déplacer " +
                       quote(final_path_) + " s'il est encore là, puis renommer " +
                       quote(staging()) + " en " + quote(final_path_)));
  };

  std::error_code error;
  replacing_ = replacing_ && inspect(final_path_).presence != Presence::Nothing;
  if (replacing_) {
    rename_with_retry(final_path_, old_, error);
    if (error) {
      throw failure(final_path_, old_, error, locate("Ancien résultat", final_path_));
    }
  }
  rename_with_retry(staging(), final_path_, error);
  if (error) {
    throw failure(staging(), final_path_, error,
                replacing_ ? locate("Ancien résultat", old_) : "");
  }
}

std::string ResultDirectory::erase_old() const {
  if (!replacing_) {
    return {};
  }
  // Le calcul a pu durer une nuit : si quelqu'un a rangé là quelque chose depuis le contrôle, tout
  // garder, car ses notes parlent sans doute de ces mesures-ci.
  std::error_code error = std::make_error_code(std::errc::directory_not_empty);
  if (take_inventory(old_).foreign_entries.empty()) {
    erase(old_, error);
  }
  if (!error) {
    return {};
  }
  return "le nouveau résultat est en place, mais l'ancien n'est pas effacé en entier (" +
         why_left_over(error) + ") ; " + advice_for(old_) +
         ", sans quoi la prochaine exécution de ce scénario sera refusée";
}

}  // namespace alife::headless
