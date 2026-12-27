// SPDX-License-Identifier: MIT
#pragma once

#include <span>
#include <string>
#include <string_view>

#include "alife/scenario/execution.hpp"
#include "alife/scenario/scenario.hpp"

// Textes des deux fichiers qui résument une exécution (tranche T0.12, ADR-0051). Mêmes arguments,
// mêmes octets, sur tous les systèmes : rien d'autre n'y entre, ni chemin, ni nombre de threads, ni
// durée de calcul. Lignes terminées par LF. Exemple de chacun : fiche de tranche « conception/07
// Tranches/T0.12 - Scénarios et app-headless.md », table V.

namespace alife::headless {

/// Contenu de verdict.toml, pour les programmes. TOML 1.0, en ASCII. Clés dans cet ordre, une ligne
/// vide avant chaque [[…]], aucun commentaire :
///   scenario, reussi, duree_us ;
///   un [[criteres]] par critère : metrique, condition, valeur, tolerance_relative (constant_a
///     seulement), au_us (critère daté seulement), proportion_graines_min, graines_reussies,
///     reussi ;
///   un [[graines]] par résultat, dans leur ordre : graine, hash, refus (nombre d'événements
///     refusés), reussis et valeurs (un élément par critère ; valeurs : la plus défavorable,
///     Constat::pire, ou nan s'il n'y a pas eu de mesure).
///
/// Un réel s'écrit comme dans les CSV de metrics (std::to_chars, chars_format::general ; nan, inf,
/// -inf), suivi de « .0 » s'il ressemble à un entier : 100 donne « 100.0 ». Le hash est un texte de
/// 16 chiffres hexadécimaux minuscules après « 0x » : un entier TOML est signé.
///
/// Lève ce que lève scenario::dresser_bilan.
[[nodiscard]] std::string texte_verdict(const scenario::Scenario& scenario,
                                        std::span<const scenario::ResultatGraine> resultats);

/// Contenu de rapport.md, pour un humain : du Markdown en français, en UTF-8. Le verdict, un
/// tableau des critères, un tableau des graines (hash, valeur la plus défavorable de chaque
/// critère et sa date), puis la liste des événements refusés, s'il y en a, avec leur raison. Si la
/// simulation est longue, une date est celle du début d'une fenêtre de mesures (Constat::pire) : le
/// rapport le dit, avec la durée des fenêtres.
/// `date` y figure telle quelle, sur une ligne à elle, « Date : <date> », la seule qui change
/// entre deux exécutions.
///
/// Les nombres s'écrivent comme dans verdict.toml, pour qu'on puisse chercher l'un dans l'autre :
/// point décimal, aucun chiffre omis (100.00000000000001) ; seul le « .0 » final est facultatif. Un
/// hash garde ses 16 chiffres hexadécimaux.
///
/// Fixés, car ce sont des faits : les deux lignes de l'encadré de tête, et chaque ligne de tableau
/// d'un critère, d'une graine ou d'un refus. Modèle : table R de la fiche de T0.13, dans
/// « conception/07 Tranches/ ». Le reste (titres, phrases, ordre) est libre.
///
/// Lève ce que lève scenario::dresser_bilan.
[[nodiscard]] std::string texte_rapport(const scenario::Scenario& scenario,
                                        std::span<const scenario::ResultatGraine> resultats,
                                        std::string_view date);

}  // namespace alife::headless
