// SPDX-License-Identifier: MIT
#pragma once

#include <iosfwd>
#include <span>

// biome-headless : lancer un scénario sans interface graphique (tranche T0.12, ADR-0051). Tout le
// programme est dans cette fonction ; main.cpp ne fait que l'appeler. Les tests l'appellent aussi,
// sans lancer de processus. Mode d'emploi : « apps/headless/README.md ».
//
//   biome-headless run <scénario.toml> [--sortie <dossier>] [--remplacer]
//                  [--threads <N>] [--threads-par-graine <M>]
//   biome-headless --aide

namespace alife::headless {

// Codes de sortie. 3 est pris par Windows (abort) ; au-delà de 125, par les systèmes.
inline constexpr int code_reussi = 0;  ///< tous les critères sont remplis, aucun refus ; ou aide
inline constexpr int code_echoue = 1;  ///< un critère au moins échoue, ou un événement est refusé
inline constexpr int code_demande = 2;  ///< demande impossible : arguments, scénario, dossier
inline constexpr int code_erreur = 4;   ///< erreur en cours de route : disque, mémoire, défaut

/// Exécute la commande que décrivent ces arguments, sans le nom du programme, et rend le code de
/// sortie. Ne lève rien qui dérive de std::exception.
///
/// Options, dans n'importe quel ordre après « run », chacune une fois au plus :
///   --sortie <dossier>        où écrire ; « runs » par défaut, dans le dossier courant ;
///   --remplacer               remplace le résultat précédent de ce scénario ;
///   --threads <N>             graines simulées à la fois, de 1 à 256 ; par défaut, le nombre de
///                             processeurs ;
///   --threads-par-graine <M>  threads de chaque simulation, de 1 à 256 ; 1 par défaut.
/// Les deux derniers ne changent que la vitesse : ni un résultat, ni un octet des fichiers, hormis
/// la date du rapport.
///
/// Fichiers, sous <dossier>/<nom du scénario>/ :
///   verdict.toml             sorties.hpp, texte_verdict ;
///   rapport.md               sorties.hpp, texte_rapport ; seul à contenir une date réelle ;
///   <graine>/                un dossier par graine, écrit par metrics::exporter.
/// Ce dossier apparaît d'un coup, une fois complet. D'ici là, il s'appelle « <nom>.tmp ».
///
/// Ordre des contrôles, tous avant la première simulation (code_demande) :
///   1. arguments ;
///   2. scénario (scenario::lire_scenario) ;
///   3. « <nom>.tmp » est créé. S'il existe déjà, une autre exécution est en cours ou a été
///      interrompue : refus. Deux exécutions ne peuvent donc jamais se mélanger ;
///   4. « <nom>.ancien » ne doit pas exister : reste d'un remplacement interrompu ;
///   5. « <nom> » ne doit pas exister ; avec --remplacer, il ne doit contenir que ce que ce
///      programme écrit : verdict.toml, présent, rapport.md, et des dossiers nommés d'une graine,
///      où il n'y a que schema.csv, serie_*.csv et evenements_*.csv. Un seul autre fichier, un lien
///      symbolique, et c'est un refus qui nomme l'intrus : rien d'étranger n'est jamais effacé.
/// Après un refus, le disque est comme avant ; seul le dossier de sortie peut avoir été créé.
///
/// Remplacer : « <nom> » devient « <nom>.ancien », « <nom>.tmp » devient « <nom> », puis l'ancien
/// est effacé. Si un renommage échoue (sous Windows, un fichier resté ouvert), code_erreur : les
/// deux résultats sont encore là, et le message dit où. Toute autre erreur en cours de route efface
/// « <nom>.tmp » et laisse l'ancien résultat intact.
///
/// `sortie` : l'aide ; ou une ligne par critère, le dossier écrit, puis, en dernière ligne,
/// « VERDICT reussi » ou « VERDICT echoue ». `erreurs` : les messages des codes 2 et 4 ; une faute
/// de scénario par ligne (scenario::texte). Les deux en UTF-8, et écrits par le seul thread
/// appelant, une fois le calcul fini.
[[nodiscard]] int executer_commande(std::span<const char* const> arguments, std::ostream& sortie,
                                    std::ostream& erreurs);

}  // namespace alife::headless
