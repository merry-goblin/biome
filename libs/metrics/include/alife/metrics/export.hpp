// SPDX-License-Identifier: MIT
#pragma once

#include <filesystem>

// Export d'un registre en fichiers CSV (tranche T0.10, ADR-0049). Contrat complet, avec un exemple
// de chaque fichier : fiche de tranche « conception/07 Tranches/T0.10 - Séries, événements,
// export.md », section 1.
//
//   exporter(registre, dossier_des_executions / nom_du_scenario / graine);
//
// Fichiers produits :
//   serie_<nom>.csv       une ligne par fenêtre : debut_us,fin_us,nombre,moyenne,minimum,maximum
//   evenements_<nom>.csv  une ligne par événement : t_us,entite, puis les champs
//   schema.csv            une ligne par colonne des autres fichiers :
//                         fichier,colonne,type,unite,description
//                         où type vaut « entier » ou « reel »
//
// Format : ASCII, virgules, lignes terminées par LF sur tous les systèmes, dernière comprise ; noms
// des colonnes en première ligne ; ni guillemets, ni commentaires. Temps en microsecondes entières.
// Un double s'écrit avec le moins de chiffres qui permettent de le relire au bit près
// (std::to_chars, chars_format::general), « nan » quel que soit le signe, « inf », « -inf ».

namespace alife::metrics {

class Registry;

/// Écrit les fichiers du registre dans ce dossier, créé au besoin avec ses parents. Rien d'autre
/// que le registre n'y entre : ni date réelle, ni nom de machine, ni chemin. Deux registres qui ont
/// reçu les mêmes appels donnent donc les mêmes octets. Une série sans mesure ou un type sans
/// événement donne un fichier réduit à la ligne des noms.
///
/// schema.csv apparaît en dernier et d'un seul coup (écrit sous un autre nom, puis renommé) : sa
/// présence dit que l'export est complet. Sans lui, le dossier est à jeter. Cela vaut pour un
/// programme arrêté ou un disque plein, pas pour une coupure de courant : rien ne force le système
/// à écrire sur le disque avant de rendre la main.
///
/// Lève std::filesystem::filesystem_error, dont path1() est le dossier ou le fichier en cause :
///   - le dossier existe et n'est pas vide : code std::errc::directory_not_empty, rien n'est
///     écrit. Un ancien résultat n'est donc jamais écrasé ni mêlé à un nouveau ;
///   - le dossier ne peut pas être créé, ou ce chemin est celui d'un fichier ;
///   - un fichier ne peut pas être écrit en entier (disque plein, par exemple) : schema.csv manque.
///
/// Le registre n'est jamais modifié, même par une erreur : on peut recommencer ailleurs, ou
/// continuer à mesurer et exporter de nouveau dans un autre dossier.
void export_csv(const Registry& registry, const std::filesystem::path& directory);

}  // namespace alife::metrics
