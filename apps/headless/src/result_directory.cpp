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
void refuser_si_illisible(const fs::path& chemin, const Regard& regard) {
  if (regard.presence == Presence::Inconnue) {
    throw DemandeRefusee("impossible de savoir ce qu'il y a à l'emplacement " + citer(chemin) +
                         " : " + raison(regard.erreur));
  }
}

/// Le dossier de sortie, créé au besoin.
const fs::path& preparer(const fs::path& sortie) {
  std::error_code creation;
  fs::create_directories(sortie, creation);
  std::error_code lecture;
  if (fs::is_directory(sortie, lecture)) {
    return sortie;
  }
  std::error_code illisible;
  const fs::file_type genre = fs::symlink_status(sortie, illisible).type();
  std::string pourquoi = raison(creation ? creation : lecture);
  if (genre == fs::file_type::symlink) {
    pourquoi = "c'est un lien, et sa cible n'est pas un dossier, ou n'existe pas";
  } else if (genre == fs::file_type::regular) {
    pourquoi = "c'est un fichier, pas un dossier";
  }
  throw DemandeRefusee("impossible d'écrire dans le dossier de sortie " + citer(sortie) + " : " +
                       pourquoi);
}

/// Refuse un résultat qui ne peut pas être remplacé.
void controler_l_ancien(const fs::path& resultat, bool remplacer) {
  if (!remplacer) {
    throw DemandeRefusee(citer(resultat) +
                         " existe déjà : ajouter --remplacer pour remplacer ce résultat, ou "
                         "--sortie <dossier> pour écrire ailleurs");
  }
  const Inventaire inventaire = inventorier(resultat);
  const bool un_dossier = inventaire.etrangers.empty() || inventaire.etrangers.front() != resultat;
  if (un_dossier && !inventaire.etrangers.empty()) {
    throw DemandeRefusee(citer(resultat) + " contient " + citer(inventaire.etrangers.front()) +
                         ", que ce programme n'a pas écrit : rien n'est remplacé ; ranger ailleurs "
                         "ce qui est à garder, puis recommencer");
  }
  if (inventaire.erreur) {
    throw DemandeRefusee(citer(inventaire.illisible) + " ne peut pas être lu (" +
                         raison(inventaire.erreur) +
                         ") : impossible de savoir si tout y vient de ce programme, donc rien "
                         "n'est remplacé");
  }
  if (!un_dossier || !inventaire.complet()) {
    throw DemandeRefusee(citer(resultat) +
                         " n'est pas un résultat complet de ce programme (un dossier, avec son "
                         "verdict.toml) : il n'est pas remplacé ; le déplacer, ou écrire ailleurs "
                         "avec --sortie <dossier>");
  }
}

/// Pourquoi il reste quelque chose d'un dossier à effacer.
std::string pourquoi_il_reste(const std::error_code& erreur) {
  return erreur == std::errc::directory_not_empty ? "il contient autre chose que des résultats"
                                                  : raison(erreur);
}

/// Une ligne qui dit où est ce résultat, ou qu'il n'y est plus.
std::string situer(const std::string& quoi, const fs::path& chemin) {
  return "\n" + quoi + " : " + citer(chemin) +
         (regarder(chemin).presence == Presence::Rien ? ", qui n'y est plus" : "");
}

}  // namespace

// --- DossierProvisoire --------------------------------------------------------------------------

DossierProvisoire::DossierProvisoire(std::filesystem::path emplacement)
    : chemin_{std::move(emplacement)} {
  std::error_code erreur;
  if (fs::create_directory(chemin_, erreur)) {
    return;
  }
  const Regard regard = regarder(chemin_);
  refuser_si_illisible(chemin_, regard);
  if (regard.presence == Presence::Rien && erreur) {
    throw DemandeRefusee("impossible d'écrire dans le dossier de sortie : " + citer(chemin_) +
                         " ne peut pas être créé (" + raison(erreur) + ")");
  }
  // Ce dossier est à une autre exécution, peut-être en train de le publier : ne pas le parcourir,
  // car Windows refuserait alors de le renommer. Un regard suffit pour ne pas faire jeter un
  // résultat complet, resté là parce qu'un renommage a échoué.
  const bool complet = regarder(chemin_ / "verdict.toml").presence == Presence::QuelqueChose;
  throw DemandeRefusee(
      citer(chemin_) + " existe déjà : " +
      (complet ? "c'est un résultat complet, qu'une autre exécution met en place, ou n'a pas pu "
                 "mettre en place ; si aucune n'est en cours, le renommer pour le garder, ou "
               : "une autre exécution de ce scénario est en cours, ou a été interrompue ; si "
                 "aucune n'est en cours, ") +
      conseil_sans_regarder + ", puis recommencer");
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
  const Regard sous_ancien = regarder(ancien_);
  refuser_si_illisible(ancien_, sous_ancien);
  if (sous_ancien.presence == Presence::QuelqueChose) {
    throw DemandeRefusee(
        citer(ancien_) +
        " existe : c'est un ancien résultat, qu'une autre exécution efface ou n'a pas pu effacer ; "
        "s'il est encore là dans un instant, " +
        conseil_sans_regarder + ", puis recommencer");
  }
  const Regard sous_definitif = regarder(definitif_);
  refuser_si_illisible(definitif_, sous_definitif);
  if (sous_definitif.presence == Presence::QuelqueChose) {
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

std::string DossierDeResultats::abandonner() {
  provisoire_.liberer();  // une seule attente : celle d'ici
  std::error_code erreur;
  effacer(provisoire(), erreur);
  if (!erreur) {
    return {};
  }
  return "\nLe dossier provisoire n'est pas effacé en entier (" + pourquoi_il_reste(erreur) +
         ") ; " + a_faire_de(provisoire()) +
         ", sans quoi la prochaine exécution de ce scénario sera refusée";
}

void DossierDeResultats::publier() {
  // Complet, il ne s'efface plus : il change de nom, ou il reste où il est.
  provisoire_.liberer();

  const auto echec = [&](const fs::path& depuis, const fs::path& vers, const std::error_code& cause,
                         const std::string& ou_est_l_ancien) {
    const bool pris = cause == std::errc::file_exists;
    const bool disparu = regarder(depuis).presence == Presence::Rien;
    const bool peut_etre_ouvert = !pris && !disparu;
    return std::runtime_error(
        "le calcul est fini, mais son résultat n'a pas pu être mis en place : " + citer(depuis) +
        " ne peut pas être renommé en " + citer(vers) + " (" +
        (disparu ? "il a été déplacé, ou supprimé" : raison(cause)) + ")" +
        (peut_etre_ouvert ? " ; un de ses fichiers est peut-être ouvert, dans Excel par exemple"
                          : "") +
        (disparu ? "" : "\nRien n'est perdu.") + situer("Nouveau résultat, complet", provisoire()) +
        ou_est_l_ancien +
        (disparu ? ""
                 : std::string{"\nPour finir à la main : "} +
                       (peut_etre_ouvert ? "fermer ces fichiers, " : "") + "déplacer " +
                       citer(definitif_) + " s'il est encore là, puis renommer " +
                       citer(provisoire()) + " en " + citer(definitif_)));
  };

  std::error_code erreur;
  a_remplacer_ = a_remplacer_ && regarder(definitif_).presence != Presence::Rien;
  if (a_remplacer_) {
    renommer(definitif_, ancien_, erreur);
    if (erreur) {
      throw echec(definitif_, ancien_, erreur, situer("Ancien résultat", definitif_));
    }
  }
  renommer(provisoire(), definitif_, erreur);
  if (erreur) {
    throw echec(provisoire(), definitif_, erreur,
                a_remplacer_ ? situer("Ancien résultat", ancien_) : "");
  }
}

std::string DossierDeResultats::effacer_l_ancien() const {
  if (!a_remplacer_) {
    return {};
  }
  // Le calcul a pu durer une nuit : si quelqu'un a rangé là quelque chose depuis le contrôle, tout
  // garder, car ses notes parlent sans doute de ces mesures-ci.
  std::error_code erreur = std::make_error_code(std::errc::directory_not_empty);
  if (inventorier(ancien_).etrangers.empty()) {
    effacer(ancien_, erreur);
  }
  if (!erreur) {
    return {};
  }
  return "le nouveau résultat est en place, mais l'ancien n'est pas effacé en entier (" +
         pourquoi_il_reste(erreur) + ") ; " + a_faire_de(ancien_) +
         ", sans quoi la prochaine exécution de ce scénario sera refusée";
}

}  // namespace alife::headless
