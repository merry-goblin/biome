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
///   3. le dossier de sortie est créé au besoin, avec ses parents. Impossible, ou le nom d'un
///      fichier : refus. Il peut être un lien vers un dossier ;
///   4. « <nom>.tmp » est créé. S'il existe déjà, une autre exécution est en cours ou a été
///      interrompue : refus, sans parcourir ce dossier, qui est à elle. Deux exécutions ne peuvent
///      donc jamais se mélanger ;
///   5. « <nom>.ancien » ne doit pas exister : une autre exécution finit de l'effacer, ou un
///      remplacement a été interrompu ;
///   6. « <nom> » ne doit pas exister ; avec --remplacer, ce doit être un dossier qui ne contient
///      que ce que ce programme écrit : verdict.toml, présent, rapport.md, et des dossiers nommés
///      d'une graine, où il n'y a que schema.csv, serie_<x>.csv et evenements_<x>.csv, <x> étant un
///      nom simple de metrics (« serie_particules - Copie.csv » n'en est pas un). Un seul autre
///      fichier, un lien symbolique, à l'intérieur ou à la place de « <nom> » lui-même, et c'est un
///      refus qui nomme l'intrus.
/// Ce que le système ne laisse pas regarder est un refus aussi, qui en dit la raison. Après un
/// refus, le disque est comme avant ; seul le dossier de sortie peut avoir été créé.
///
/// Le dossier d'une graine est créé par le programme ; si « <nom>.tmp » a disparu, ou si ce dossier
/// existe déjà, tout s'arrête. Avant de publier, le programme vérifie en plus que chaque fichier de
/// mesures qu'il a écrit est encore là, avec sa taille, et que « <nom>.tmp » ne contient ni une
/// autre graine, ni un verdict, ni un rapport. Sinon, quelqu'un l'a supprimé ou modifié pendant le
/// calcul, et une autre exécution a peut-être repris ce nom : code_erreur, rien n'est publié ni
/// effacé. Ne se voient pas : un fichier modifié sans changer de taille ; une suppression encore en
/// cours au moment de publier.
///
/// Publier : avec --remplacer, « <nom> » devient d'abord « <nom>.ancien » ; « <nom>.tmp » devient
/// « <nom> » ; puis l'ancien est effacé.
///   - Un renommage échoue (sous Windows, un fichier resté ouvert) : code_erreur. Les deux
///     résultats sont encore là, et le message dit où est chacun, sur une ligne « Nouveau résultat,
///     complet : « <chemin> » » et une ligne « Ancien résultat : « <chemin> » ».
///   - L'ancien ne s'efface pas : le nouveau résultat est en place, donc le code et l'affichage
///     sont ceux du verdict, quelle que soit l'erreur. `erreurs` reçoit un avertissement qui nomme
///     « <nom>.ancien » ; il faut le supprimer à la main, sans quoi l'exécution suivante sera
///     refusée (contrôle 5).
/// Toute autre erreur en cours de route : code_erreur. L'ancien résultat est intact, « <nom>.tmp »
/// est effacé ; s'il en reste quelque chose, le message le dit, et l'exécution suivante sera
/// refusée (contrôle 4).
///
/// Rien d'étranger n'est jamais effacé, même posé là pendant le calcul ou pendant l'effacement. Le
/// programme n'efface que des fichiers dont il connaît le nom, un par un, et des dossiers vides,
/// dans « <nom>.tmp » comme dans « <nom>.ancien ». Un fichier étranger reste donc à sa place, et le
/// message dit où il est. S'il est dans l'ancien résultat avant qu'on l'efface, tout y est gardé.
///
/// Nouveaux essais. Sous Windows, un antivirus ou l'indexation peut tenir un instant un fichier
/// tout juste écrit, et faire refuser le renommage ou l'effacement de son dossier. Un renommage
/// refusé alors que le nom voulu est libre, ou un effacement refusé, se refait donc, pendant trois
/// secondes au plus, sur tous les systèmes. Si le nom voulu est pris, ou s'il ne reste à effacer
/// que des fichiers étrangers, l'échec est immédiat. Quand rien n'est refusé, rien n'attend.
///
/// `sortie` : l'aide ; ou une ligne par critère, qui commence par « rempli » ou « NON REMPLI », le
/// dossier écrit, puis, en dernière ligne, « VERDICT reussi » ou « VERDICT echoue ». Rien si le
/// code est code_demande ou code_erreur. `erreurs` : les messages de ces deux codes, une faute de
/// scénario par ligne (scenario::texte), et l'avertissement ci-dessus ; rien d'autre. Les deux en
/// UTF-8, et écrits par le seul thread appelant, une fois le calcul fini.
[[nodiscard]] int executer_commande(std::span<const char* const> arguments, std::ostream& sortie,
                                    std::ostream& erreurs);

}  // namespace alife::headless
