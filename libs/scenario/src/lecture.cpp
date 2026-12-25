// SPDX-License-Identifier: MIT
#include "alife/scenario/lecture.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

#include "alife/command/commandes.hpp"
#include "alife/core/temps.hpp"
#include "alife/metrics/serie.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/spatial/espace.hpp"
#include "document.hpp"
#include "graines.hpp"
#include "particules.hpp"
#include "section.hpp"

// Contrat : alife/scenario/lecture.hpp, « scenarios/README.md », et fiche T0.12, section 1.
//
// Ici, ce qui est commun à tous les mondes : la section `scenario`, les dates, les critères. Une
// valeur refusée devient un `optional` vide : tout ce qui en dépend se tait, et une faute n'en fait
// pas apparaître d'autres.

namespace alife::scenario {

namespace {

std::string toutes_les_lignes(const std::vector<Erreur>& liste) {
  if (liste.empty()) {
    throw std::invalid_argument("ScenarioRefuse : il faut au moins une faute");
  }
  std::string lignes;
  for (const Erreur& erreur : liste) {
    lignes += (lignes.empty() ? "" : "\n") + texte(erreur);
  }
  return lignes;
}

/// Une date du scénario, qui ne dépasse pas sa fin si elle est connue.
std::optional<core::Instant> lire_date(Section& bloc, std::string_view cle,
                                       std::optional<core::Instant> fin) {
  const std::optional<std::int64_t> date = bloc.microsecondes(cle, date_permise);
  if (!date) {
    return std::nullopt;
  }
  if (fin && *date > fin->microsecondes()) {
    bloc.refuser(cle, "est après la fin du scénario, scenario.duree_s = " +
                          ecrire_secondes(fin->microsecondes()));
    return std::nullopt;
  }
  return core::Instant{*date};
}

/// Lit `monde` et `population_initiale`. Vide si le type du monde n'est pas connu : rien de ce
/// qu'il décide n'est alors regardé.
std::optional<DepartLu> lire_monde(Section& racine) {
  constexpr std::array<std::string_view, 1> types{"particules"};
  std::optional<Section> monde = racine.section("monde", true);
  if (!monde || !monde->choix("type", types)) {
    return std::nullopt;
  }
  return lire_depart(*monde, racine);
}

struct EnTete {
  std::string nom{};
  std::optional<core::Instant> fin{};  ///< vide si la durée est refusée
  std::vector<std::uint64_t> graines{};
};

/// Lit la section `scenario`. `periode` : celle des mesures, si elle est connue.
EnTete lire_en_tete(Section& racine, const std::filesystem::path& chemin,
                    std::optional<core::Pas> periode, std::vector<Erreur>& fautes_du_jeu) {
  EnTete lu;
  std::optional<Section> section = racine.section("scenario", true);
  if (!section) {
    return lu;
  }
  lu.nom = section->nom_de_fichier("nom").value_or("");
  if (const std::optional<std::int64_t> duree = section->microsecondes("duree_s", duree_permise)) {
    if (periode && *duree % periode->microsecondes() != 0) {
      section->refuser("duree_s", "doit être un multiple de monde.periode_mouvement_s, " +
                                      ecrire_secondes(periode->microsecondes()) +
                                      ", car l'état final est mesuré");
    } else {
      lu.fin = core::Instant{*duree};
    }
  }
  lu.graines = lire_graines(*section, chemin, fautes_du_jeu);
  section->refuser_inconnues();
  return lu;
}

std::vector<Evenement> lire_evenements(Section& racine,
                                       const std::optional<spatial::Espace>& espace,
                                       std::optional<core::Instant> fin) {
  std::vector<Evenement> evenements;
  for (Section& bloc : racine.blocs("evenements", false)) {
    const std::optional<core::Instant> date = lire_date(bloc, "date_s", fin);
    const std::optional<command::Commande> commande = lire_commande(bloc, espace);
    if (date && commande) {
      evenements.push_back({*date, *commande});
    }
  }
  return evenements;
}

/// `series` : celles que mesure le monde ; aucune si on ne le connaît pas.
Critere lire_critere(Section& bloc, const std::vector<metrics::DefinitionSerie>& series,
                     bool periode_connue, std::optional<core::Instant> fin) {
  constexpr std::array<std::string_view, 3> conditions{"au_moins", "au_plus", "constant_a"};
  Critere critere;

  const metrics::DefinitionSerie* serie = nullptr;
  if (series.empty()) {
    static_cast<void>(bloc.exiger("metrique"));
  } else {
    std::vector<std::string_view> noms;
    noms.reserve(series.size());
    for (const metrics::DefinitionSerie& une : series) {
      noms.push_back(une.nom);
    }
    if (const std::optional<std::size_t> rang = bloc.choix("metrique", noms)) {
      serie = &series.at(*rang);
      critere.metrique = serie->nom;
    }
  }

  const std::optional<std::size_t> condition = bloc.choix("condition", conditions);
  if (condition) {
    critere.condition = std::array{Condition::AuMoins, Condition::AuPlus, Condition::ConstantA}.at(
        *condition);  // dans l'ordre de `conditions`
  }
  critere.valeur = bloc.reel("valeur", nombre_fini).value_or(0.0);
  if (condition && critere.condition != Condition::ConstantA &&
      bloc.contient("tolerance_relative")) {
    bloc.refuser("tolerance_relative", "n'a de sens qu'avec la condition constant_a");
  } else {
    critere.tolerance_relative = bloc.reel("tolerance_relative", de_zero_a_un, 0.0).value_or(0.0);
  }

  if (bloc.contient("au_s")) {
    critere.date = lire_date(bloc, "au_s", fin);
    if (critere.date && serie != nullptr && periode_connue &&
        critere.date->microsecondes() % serie->periode.microsecondes() != 0) {
      bloc.refuser("au_s", "n'est pas la date d'une mesure ; " + serie->nom +
                               " se mesure toutes les " +
                               ecrire_secondes(serie->periode.microsecondes()));
    }
  }

  constexpr Domaine proportion{juste_au_dessus_de_zero, 1.0,
                               "doit être plus grande que 0, et 1 au plus"};
  critere.proportion_graines_min =
      bloc.reel("proportion_graines_min", proportion, 1.0).value_or(1.0);
  bloc.refuser_inconnues();
  return critere;
}

std::vector<Critere> lire_criteres(Section& racine, const std::optional<DepartLu>& monde,
                                   std::optional<core::Instant> fin) {
  const std::vector<metrics::DefinitionSerie> series =
      monde ? series_mesurees(*monde) : std::vector<metrics::DefinitionSerie>{};
  const bool periode_connue = monde && monde->periode_mouvement;
  std::vector<Critere> criteres;
  for (Section& bloc : racine.blocs("criteres", true)) {
    criteres.push_back(lire_critere(bloc, series, periode_connue, fin));
  }
  return criteres;
}

/// Lit tout le fichier. Vide si une faute empêche même de construire le scénario ; plein, il n'est
/// juste que si aucune faute n'est notée.
std::optional<Scenario> lire_racine(Section& racine, const std::filesystem::path& chemin,
                                    std::vector<Erreur>& fautes_du_jeu) {
  for (const char* const cle :
       {"scenario", "monde", "population_initiale", "evenements", "criteres"}) {
    racine.connaitre(cle);
  }
  const std::optional<DepartLu> monde = lire_monde(racine);
  const std::optional<core::Pas> periode = monde ? monde->periode_mouvement : std::nullopt;
  EnTete en_tete = lire_en_tete(racine, chemin, periode, fautes_du_jeu);

  const std::vector<Evenement> evenements =
      monde ? lire_evenements(racine, monde->espace, en_tete.fin) : std::vector<Evenement>{};
  const std::vector<Critere> criteres = lire_criteres(racine, monde, en_tete.fin);
  racine.refuser_inconnues();

  std::optional<Scenario> lu;
  if (monde && en_tete.fin) {
    lu = Scenario{.nom = std::move(en_tete.nom),
                  .fin = *en_tete.fin,
                  .graines = std::move(en_tete.graines),
                  .depart = monde->depart,
                  .evenements = evenements,
                  .criteres = criteres};
  }
  return lu;
}

}  // namespace

// --- Erreurs ------------------------------------------------------------------------------------

std::string texte(const Erreur& erreur) {
  return en_utf8(erreur.fichier) + (erreur.ligne == 0 ? "" : ":" + std::to_string(erreur.ligne)) +
         ": " + erreur.message;
}

ScenarioRefuse::ScenarioRefuse(std::vector<Erreur> liste)
    : std::runtime_error{toutes_les_lignes(liste)}, erreurs_{std::move(liste)} {}

const std::vector<Erreur>& ScenarioRefuse::erreurs() const noexcept {
  return erreurs_;
}

// --- Lecture ------------------------------------------------------------------------------------

Scenario analyser_scenario(std::string_view contenu, const std::filesystem::path& chemin) {
  Fautes fautes{chemin};
  std::vector<Erreur> fautes_du_jeu;
  std::optional<Scenario> lu;
  if (const std::optional<toml::table> table = analyser_toml(contenu, fautes)) {
    Section racine{*table, fautes};
    lu = lire_racine(racine, chemin, fautes_du_jeu);
  }
  std::vector<Erreur> toutes;
  fautes.verser_dans(toutes);
  toutes.insert(toutes.end(), fautes_du_jeu.begin(), fautes_du_jeu.end());
  if (!lu || !toutes.empty()) {
    throw ScenarioRefuse{std::move(toutes)};
  }
  return *std::move(lu);
}

Scenario lire_scenario(const std::filesystem::path& chemin) {
  Fautes fautes{chemin};
  const std::optional<std::string> contenu = lire_octets(chemin, fautes);
  if (!contenu) {
    std::vector<Erreur> toutes;
    fautes.verser_dans(toutes);
    throw ScenarioRefuse{std::move(toutes)};
  }
  return analyser_scenario(*contenu, chemin);
}

}  // namespace alife::scenario
