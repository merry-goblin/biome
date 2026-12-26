// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <variant>

#include "alife/command/commandes.hpp"
#include "alife/command/simulation.hpp"
#include "alife/core/temps.hpp"
#include "alife/core/vecteur.hpp"
#include "alife/headless/sorties.hpp"
#include "alife/metrics/registre.hpp"
#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"
#include "alife/world/particules.hpp"
#include "en_clair.hpp"

// rapport.md. Contrat : alife/headless/sorties.hpp. Mise en page pour Obsidian : un encadré
// (« callout ») pour le verdict, des tableaux ; lisible aussi comme un simple texte.

namespace alife::headless {

namespace {

std::string code(const std::string& nom) {
  return "`" + nom + "`";
}

/// « 3. `particules` » : le même critère d'un tableau à l'autre.
std::string titre_du_critere(const scenario::Scenario& scenario, std::size_t rang) {
  return std::to_string(rang + 1) + ". " + code(scenario.criteres[rang].metrique);
}

// --- Verdict ------------------------------------------------------------------------------------

std::string encadre(const scenario::Bilan& bilan, std::size_t nb_refus) {
  const auto remplis = std::ranges::count(bilan.criteres, true, &scenario::BilanCritere::reussi);
  const std::string refus = nb_refus == 0 ? "aucun" : std::to_string(nb_refus);
  return std::string{bilan.reussi ? "> [!success] Réussi\n" : "> [!failure] Échoué\n"} +
         "> Critères remplis : " + std::to_string(remplis) + " sur " +
         std::to_string(bilan.criteres.size()) + ". Événements refusés par le monde : " + refus +
         ".\n";
}

// --- Critères -----------------------------------------------------------------------------------

std::string tableau_des_criteres(const scenario::Scenario& scenario, const scenario::Bilan& bilan,
                                 std::size_t nb_graines) {
  std::string tableau =
      "## Critères\n\n"
      "| Critère | Exigence | Mesures jugées | Graines qui le remplissent | Part exigée | Verdict "
      "|\n|---|---|---|---|---|---|\n";
  for (std::size_t rang = 0; rang < scenario.criteres.size(); ++rang) {
    const scenario::Critere& critere = scenario.criteres[rang];
    tableau += "| " + titre_du_critere(scenario, rang) + " | " + exigence(critere) + " | " +
               moment(critere) + " | " + std::to_string(bilan.criteres[rang].graines_reussies) +
               " sur " + std::to_string(nb_graines) + " | " + part_exigee(critere) + " | " +
               (bilan.criteres[rang].reussi ? "rempli" : "**non rempli**") + " |\n";
  }
  return tableau;
}

// --- Graines ------------------------------------------------------------------------------------

std::string cellule(const scenario::Constat& constat) {
  const std::string mesure =
      constat.pire ? ecrire(constat.pire->valeur) + " à " + ecrire(constat.pire->instant)
                   : "aucune mesure";
  return constat.reussi ? mesure : "**non** : " + mesure;
}

/// Durée des fenêtres qui résument chaque série (metrics, Serie::fenetres) : les mesures, une par
/// période de mouvement, de 0 à la fin comprise, tiennent dans autant de fenêtres que le registre
/// en garde. Une période tant qu'il y a assez de fenêtres, puis le double, autant de fois qu'il
/// faut.
core::Pas duree_d_une_fenetre(const scenario::Scenario& scenario) {
  const std::int64_t periode = scenario.depart.periode_mouvement.microsecondes();
  std::int64_t derniere = scenario.fin.microsecondes() / periode;  // rang de la dernière fenêtre
  std::int64_t duree = periode;
  while (derniere >= static_cast<std::int64_t>(metrics::Registre::fenetres_max_par_defaut)) {
    derniere /= 2;
    duree *= 2;
  }
  return core::Pas{duree};
}

/// Ce que veut dire la date d'une pire valeur, s'il faut le préciser.
std::string note_sur_les_dates(const scenario::Scenario& scenario) {
  const core::Pas duree = duree_d_une_fenetre(scenario);
  if (duree == scenario.depart.periode_mouvement) {
    return {};
  }
  const std::string en_clair = ecrire(core::Instant{duree.microsecondes()});
  return "Cette simulation est longue : ses mesures sont résumées par fenêtres de " + en_clair +
         ". La date donnée est alors celle du début de la fenêtre ; la valeur a été mesurée à "
         "cette "
         "date, ou dans les " +
         en_clair + " qui suivent. Un critère jugé à une seule date n'est pas concerné.\n\n";
}

std::string tableau_des_graines(const scenario::Scenario& scenario,
                                std::span<const scenario::ResultatGraine> resultats) {
  std::string tableau =
      "## Graines\n\n"
      "Pour chaque critère, la valeur mesurée la plus défavorable, et sa date. « **non** » : cette "
      "graine ne remplit pas le critère.\n\n" +
      note_sur_les_dates(scenario) + "| Graine |";
  std::string traits = "|---|";
  for (std::size_t rang = 0; rang < scenario.criteres.size(); ++rang) {
    tableau += " " + titre_du_critere(scenario, rang) + " |";
    traits += "---|";
  }
  tableau += " Refus | Hash final |\n" + traits + "---|---|\n";
  for (const scenario::ResultatGraine& resultat : resultats) {
    tableau += "| " + std::to_string(resultat.graine) + " |";
    for (const scenario::Constat& constat : resultat.constats) {
      tableau += " " + cellule(constat) + " |";
    }
    tableau += " " + std::to_string(resultat.refus.size()) + " | " +
               code(ecrire_hash(resultat.hash)) + " |\n";
  }
  return tableau;
}

// --- Événements refusés -------------------------------------------------------------------------

std::string couple(core::Vec2<float> vecteur) {
  return "(" + ecrire(vecteur.x) + " ; " + ecrire(vecteur.y) + ")";
}

/// Une commande, telle que l'écrit un scénario.
struct EnClair {
  std::string operator()(const command::AjouterParticule& ajout) const {
    return "ajouter une particule en " + couple(ajout.position) + ", vitesse " +
           couple(ajout.vitesse) + ", " + ecrire(ajout.energie.valeur()) + " J";
  }
  std::string operator()(const command::RetirerParticule& retrait) const {
    return "retirer la particule " + std::to_string(retrait.id.valeur);
  }
  std::string operator()(const command::ModifierParametre& reglage) const {
    return "donner à " + code(nom_de(reglage.parametre)) + " la valeur " + ecrire(reglage.valeur);
  }

 private:
  static std::string nom_de(world::Parametre parametre) {
    switch (parametre) {
      case world::Parametre::VitesseMax:
        return "vitesse_max_m_s";
      case world::Parametre::Agitation:
        return "agitation";
      case world::Parametre::PorteeEchange:
        return "portee_echange_m";
      case world::Parametre::PartEchangee:
        break;
    }
    return "part_echangee";
  }
};

std::string pourquoi(world::Refus refus) {
  switch (refus) {
    case world::Refus::Aucun:
      break;
    case world::Refus::PositionHorsDuMonde:
      return "position hors du monde";
    case world::Refus::VitesseInvalide:
      return "vitesse qui n'est pas un nombre fini";
    case world::Refus::EnergieInvalide:
      return "énergie négative, ou qui n'est pas un nombre fini";
    case world::Refus::ReservoirInsuffisant:
      return "le réservoir contient moins que l'énergie demandée";
    case world::Refus::ParticuleInconnue:
      return "particule jamais ajoutée, ou déjà retirée";
    case world::Refus::ValeurInvalide:
      return "valeur hors des bornes de ce paramètre";
  }
  return "aucune raison donnée";
}

std::string tableau_des_refus(std::span<const scenario::ResultatGraine> resultats) {
  std::string tableau =
      "\n## Événements refusés\n\n"
      "Un événement que le monde refuse fait échouer le scénario, même si tous ses critères sont "
      "remplis.\n\n| Graine | Date | Événement | Raison du refus |\n|---|---|---|---|\n";
  for (const scenario::ResultatGraine& resultat : resultats) {
    for (const command::Entree& entree : resultat.refus) {
      tableau += "| " + std::to_string(resultat.graine) + " | " + ecrire(entree.instant) + " | " +
                 std::visit(EnClair{}, entree.commande) + " | " + pourquoi(entree.reponse.refus) +
                 " |\n";
    }
  }
  return tableau;
}

}  // namespace

std::string texte_rapport(const scenario::Scenario& scenario,
                          std::span<const scenario::ResultatGraine> resultats,
                          std::string_view date) {
  const scenario::Bilan bilan = dresser_bilan(scenario, resultats);
  std::size_t nb_refus = 0;
  for (const scenario::ResultatGraine& resultat : resultats) {
    nb_refus += resultat.refus.size();
  }
  return "# Rapport du scénario " + scenario.nom + "\n\n" + encadre(bilan, nb_refus) +
         "\nDate : " + std::string{date} + "\n\nDurée simulée : " + ecrire(scenario.fin) +
         ". Graines : " + std::to_string(resultats.size()) + ".\n\n" +
         tableau_des_criteres(scenario, bilan, resultats.size()) + "\n" +
         tableau_des_graines(scenario, resultats) +
         (nb_refus == 0 ? std::string{} : tableau_des_refus(resultats));
}

}  // namespace alife::headless
