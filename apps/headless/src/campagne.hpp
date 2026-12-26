// SPDX-License-Identifier: MIT
#pragma once

#include <cstddef>
#include <filesystem>
#include <stdexcept>
#include <vector>

#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"

namespace alife::headless {

/// Quelqu'un a touché au dossier provisoire pendant le calcul : rien n'est à publier, et rien n'est
/// à effacer, car ce dossier est peut-être maintenant celui d'une autre exécution.
class DossierModifie : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

/// Simule toutes les graines du scénario, plusieurs à la fois, et exporte les mesures de chacune
/// dans `dossier`/<graine>. Rend leurs résultats, dans l'ordre du scénario. Ni eux ni les fichiers
/// ne dépendent des nombres de threads.
///
/// Une erreur arrête tout : plus aucune graine ne commence, celles en cours finissent. Lève alors
/// std::runtime_error, qui nomme la première graine en erreur dans l'ordre du scénario.
///
/// Lève DossierModifie si `dossier` a disparu, ou si le dossier d'une graine y est déjà. À la fin,
/// erreur ou non, chaque fichier écrit doit être encore là, avec sa taille, et `dossier`
/// ne contenir ni une autre graine, ni un verdict, ni un rapport ; sinon, de même. Ne
/// se voient pas : un fichier modifié sans changer de taille, et ce qui arrive ensuite.
[[nodiscard]] std::vector<scenario::ResultatGraine> simuler_les_graines(
    const scenario::Scenario& scenario, const std::filesystem::path& dossier,
    std::size_t graines_a_la_fois, std::size_t threads_par_graine);

}  // namespace alife::headless
