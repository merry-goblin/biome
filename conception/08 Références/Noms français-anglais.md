---
tags: [reference]
statut: vérifié par les scripts de T0.18
date: 2026-12-28
---
# Noms français-anglais (table du renommage de T0.18)

La table qui a servi à passer le code en anglais ([[ADR-0054 Noms en anglais dans le code]], [[T0.18 - Noms en anglais, C++ et formats]]). Elle sert à deux choses :
- **retrouver un nom** cité par une fiche fermée, un ADR, un audit, le journal, les rapports de `scenarios/rapports/` ou une autre note de `08 Références/` (des relevés datés), qui gardent tous les noms de leur époque ;
- **prouver** que le renommage n'a changé que des noms : les scripts de `sandbox/rename/` la lisaient telle quelle. Ils sont supprimés depuis la clôture de T0.19 ; l'historique git les garde (`c2ebc20`). La table reste.

Le vocabulaire à employer pour du code nouveau est dans le [[Glossaire]] ; le choix des mots est expliqué dans la synthèse de la fiche.

**En chiffres** : 2 410 noms déclarés par le projet, dont 2 072 changent ; 338 étaient déjà bons ; 81 se traduisent de plusieurs façons selon l'endroit ; 206 arrivent à un nom que porte aussi un autre ; 129 fichiers renommés.

**Comment lire « Noms »**
- *Ancien* : le nom d'avant. `resultat.refus` : seulement le `refus` écrit après `resultat.` ou `resultat->` ; `Usage.Essai` : après `Usage::` ; `.nombre` : après un point, quel que soit ce qui le précède ; `{.refus` et `].refus` : après ce signe.
- *Nouveau* : le même nom s'il ne change pas. Tout nom du projet est ici, pour qu'un oubli se voie.
- *Portée* : vide, partout ; sinon, les fichiers dont le chemin commence ainsi (nouveaux noms de fichiers). La ligne la plus précise l'emporte.
- *Genre* : ce que le nom désigne.
- *Remarque* : « fusion » quand plusieurs anciens noms arrivent au même. Accord (`premier`, `première`) ou même sens (`rang`, `indice`) ; l'anglais n'a pas d'accords.

**Restent en français**, parce qu'un nom de test en vient : les onze `.cpp` de `libs/core/tests/non_compilation/` et les trois `.py` de `apps/headless/tests/`.

## Noms
| Ancien | Nouveau | Portée | Genre | Remarque |
|---|---|---|---|---|
| `A` | `A` |  | type |  |
| `a` | `a` |  | variable |  |
| `a2` | `a2` |  | variable |  |
| `a3` | `a3` |  | variable |  |
| `a_defaut` | `fallback` |  | variable |  |
| `a_deux_champs` | `two_field_definition` |  | fonction |  |
| `a_effacer_` | `erase_on_exit_` |  | variable |  |
| `a_faire_de` | `advice_for` |  | fonction |  |
| `a_l_execution` | `at_runtime` |  | fonction |  |
| `a_la_limite` | `at_limit` |  | variable |  |
| `a_nous` | `is_ours` |  | variable |  |
| `a_part` | `separate` |  | variable |  |
| `a_plat` | `is_flat` |  | variable |  |
| `a_remplacer_` | `replacing_` |  | variable |  |
| `a_temps` | `in_time` |  | variable |  |
| `ab` | `ab` |  | variable |  |
| `abandonner` | `discard` |  | fonction |  |
| `absent` | `is_absent` |  | fonction, variable |  |
| `absente` | `absent` |  | variable |  |
| `ac` | `ac` |  | variable |  |
| `accepte` | `accepted` |  | fonction, variable | fusion : accord avec acceptee, acceptes |
| `accepte` | `is_accepted` | `libs/scenario/tests/` | fonction, variable |  |
| `accepte` | `is_accepted` | `libs/spatial/tests/` | fonction, variable |  |
| `acceptee` | `accepted` |  | fonction | fusion : accord avec accepte, acceptes |
| `accepter` | `accept` |  | fonction |  |
| `acceptes` | `accepted` |  | variable | fusion : accord avec accepte, acceptee |
| `acces` | `access` |  | variable |  |
| `Action` | `Action` |  | type | fusion : même sens que Essai |
| `action` | `action` |  | variable | fusion : même sens que essai, geste |
| `action_` | `action_` |  | variable |  |
| `ActionConstante` | `ConstAction` |  | type |  |
| `ActionDeLot` | `ChunkAction` |  | type |  |
| `ActionModifiable` | `MutableAction` |  | type |  |
| `addition` | `addition` |  | type | fusion : même sens que ajout |
| `administrateur_` | `was_root_` |  | variable |  |
| `adresse` | `address` |  | variable |  |
| `affectee` | `assigned` |  | variable |  |
| `affichees` | `shown` |  | variable |  |
| `affolee` | `wild` |  | variable |  |
| `Agitation` | `Agitation` |  | valeur |  |
| `agitation` | `agitation` |  | variable |  |
| `aide` | `help` |  | variable |  |
| `ailleurs` | `elsewhere` |  | variable |  |
| `ajout` | `addition` |  | type, variable | fusion : déjà anglais : addition |
| `ajout` | `add_assign` | `libs/core/tests/` | type, variable |  |
| `ajoute` | `added` |  | variable | fusion : accord avec ajoutee |
| `ajoutee` | `added` |  | variable | fusion : accord avec ajoute |
| `ajouter` | `add` |  | fonction, variable |  |
| `ajouter_au_hasard` | `add_random` |  | fonction |  |
| `ajouter_dans_un_lot` | `add_in_chunk` |  | variable |  |
| `ajouter_entier` | `append_integer` |  | fonction |  |
| `ajouter_evenements` | `add_event_log` |  | fonction |  |
| `ajouter_mot` | `add_word` |  | fonction |  |
| `ajouter_reel` | `append_real` |  | fonction |  |
| `ajouter_serie` | `add_series` |  | fonction |  |
| `ajouter_un_type` | `add_one_event_log` |  | fonction |  |
| `ajouter_une_serie` | `add_one_series` |  | fonction |  |
| `ajouter_valeur` | `add_value` |  | fonction |  |
| `ajouter_valide` | `add_valid` |  | type |  |
| `AjouterParticule` | `AddParticle` |  | type |  |
| `ajouts_` | `additions_` |  | variable |  |
| `Aleatoire` | `Random` |  | type |  |
| `aleatoire` | `random` |  | variable |  |
| `aleatoire_` | `random_` |  | variable |  |
| `alife` | `alife` |  | espace de noms |  |
| `ALIFE_NON_COMPILATION` | `ALIFE_NON_COMPILATION` |  | macro |  |
| `ALIFE_VERSION` | `ALIFE_VERSION` |  | macro |  |
| `aller` | `forward` |  | variable |  |
| `alpha` | `alpha` |  | variable |  |
| `analysees` | `parsed_seeds` |  | variable |  |
| `analyser_scenario` | `parse_scenario` |  | fonction |  |
| `analyser_toml` | `parse_toml` |  | fonction |  |
| `ancien` | `old` |  | fonction, variable |  |
| `ancien_` | `old_` |  | variable |  |
| `ancien_mot` | `old_word` |  | variable |  |
| `ancien_resultat` | `old_result` |  | variable |  |
| `ancien_resultat_` | `old_result_` |  | variable |  |
| `ancien_signal_` | `previous_handler_` |  | variable |  |
| `ancienne_` | `previous_` |  | variable |  |
| `angle` | `angle` |  | variable |  |
| `angles` | `angles` |  | variable |  |
| `anneau` | `ring` |  | variable |  |
| `annee` | `year` |  | variable |  |
| `anomalies` | `anomalies` |  | variable |  |
| `Appel` | `Call` |  | type |  |
| `appel` | `call` |  | variable |  |
| `appelant` | `caller` |  | variable |  |
| `appeler` | `call_action` |  | variable |  |
| `appeler_` | `call_action_` |  | variable |  |
| `appels` | `calls` |  | variable |  |
| `appliquer` | `apply` |  | fonction |  |
| `apres` | `after` |  | variable |  |
| `apres_` | `after_` |  | variable |  |
| `apres_boucle` | `after_loop` |  | variable |  |
| `apres_murs` | `after_walls` |  | variable |  |
| `apres_tore` | `after_torus` |  | variable |  |
| `apres_un_pas` | `after_one_step` |  | fonction |  |
| `ARefaire` | `Retry` |  | valeur |  |
| `argc` | `argc` |  | variable |  |
| `argument_invalide` | `throws_invalid_argument` |  | fonction |  |
| `ArgumentInvalide` | `InvalidArgument` |  | valeur |  |
| `Arguments` | `Arguments` |  | type |  |
| `arguments` | `arguments` |  | variable |  |
| `argv` | `argv` |  | variable |  |
| `ARRET` | `STOP` |  | valeur |  |
| `arret` | `stop` |  | variable |  |
| `arret` | `at_rest` | `libs/world/tests/test_changes.cpp` | variable |  |
| `arret` | `stopping` | `sandbox/` | variable |  |
| `arret_` | `stopping_` |  | variable |  |
| `ArreteParUneErreur` | `StoppedByError` |  | valeur |  |
| `arrivee` | `destination` |  | variable | fusion : déjà anglais : destination |
| `arrivee` | `to` | `libs/spatial/` | variable | fusion : même sens que vers |
| `arrives` | `arrived` |  | variable |  |
| `arrondi` | `rounding_margin` |  | variable |  |
| `arrondir` | `round_to_grid` |  | variable |  |
| `assembler` | `join_lines` |  | fonction |  |
| `atomic` | `atomic` |  | type |  |
| `atteint` | `reached` |  | variable |  |
| `attendre` | `wait_for` |  | fonction, variable |  |
| `attendre_jusqua` | `wait_until` |  | fonction |  |
| `attendre_signal` | `wait_for_signal` |  | fonction |  |
| `Attendu` | `Expected` |  | type |  |
| `attendu` | `expected` |  | variable | fusion : accord avec attendue |
| `attendu_monde` | `expected_world` |  | variable |  |
| `attendue` | `expected` |  | variable | fusion : accord avec attendu |
| `attendues` | `expected_values` |  | variable | fusion : accord avec attendus |
| `attendues` | `expected_names` | `apps/headless/src/campaign.cpp` | variable |  |
| `attendus` | `expected_values` |  | variable | fusion : accord avec attendues |
| `attendus` | `expected_count` | `libs/spatial/bench/` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `attente` | `wait` |  | variable | fusion : déjà anglais : wait |
| `attente_max` | `max_wait` |  | variable |  |
| `attentes_` | `pending_` |  | variable |  |
| `au_dela` | `beyond` |  | variable |  |
| `au_moins` | `at_least` |  | fonction |  |
| `au_moins_un` | `at_least_one` |  | variable |  |
| `au_plus` | `at_most` |  | fonction |  |
| `au_plus_court` | `shortest` |  | fonction |  |
| `Aucun` | `None` |  | valeur | fusion : accord avec Aucune |
| `aucun` | `none` |  | variable |  |
| `aucun_lot` | `no_chunk` |  | variable |  |
| `Aucune` | `None` |  | valeur | fusion : accord avec Aucun |
| `AuMoins` | `AtLeast` |  | valeur |  |
| `AuPlus` | `AtMost` |  | valeur |  |
| `Automne` | `Autumn` |  | valeur |  |
| `automne` | `autumn` |  | variable |  |
| `Autre` | `Other` |  | valeur |  |
| `autre` | `other` |  | variable |  |
| `autre_flux` | `other_stream` |  | variable |  |
| `autre_registre` | `other_registry` |  | variable |  |
| `AutreMonde` | `OtherWorld` |  | type |  |
| `autres` | `others` |  | variable |  |
| `autres_lots` | `other_chunks` |  | variable |  |
| `autres_refus` | `other_rejections` |  | fonction |  |
| `aux_bornes` | `at_bounds` |  | variable |  |
| `avance` | `progress` |  | variable |  |
| `avancement` | `stride` |  | variable |  |
| `avancer` | `advance` |  | fonction, variable |  |
| `avancer_dans_un_lot` | `advance_in_chunk` |  | variable |  |
| `avancer_jusqua` | `advance_to` |  | fonction |  |
| `avancer_sur_un_axe` | `advance_on_axis` |  | fonction |  |
| `avant` | `before` |  | fonction, variable |  |
| `avant_` | `before_` |  | variable |  |
| `avant_dernier` | `next_to_last` |  | variable |  |
| `avant_le_pas` | `before_step` |  | variable |  |
| `avec` | `with` |  | fonction, variable |  |
| `avec_a` | `with_a` |  | variable |  |
| `avec_a_huit` | `with_on_eight` |  | variable |  |
| `avec_b` | `with_b` |  | variable |  |
| `avec_criteres` | `with_criteria` |  | variable |  |
| `avec_crlf` | `with_crlf` |  | variable |  |
| `avec_ligne` | `with_line` |  | variable |  |
| `avec_negatifs` | `with_negatives` |  | variable |  |
| `avec_un` | `with_one` |  | variable |  |
| `avec_zero` | `with_zero` |  | variable |  |
| `AvecDefaut` | `WithDefault` |  | variable |  |
| `averse` | `shower` |  | variable |  |
| `averses` | `showers` |  | variable |  |
| `avertissement` | `warning_text` |  | variable |  |
| `Axe` | `Axis` |  | type |  |
| `axe` | `axis` |  | variable |  |
| `axe_long` | `long_axis` |  | variable |  |
| `axe_travers` | `cross_axis` |  | variable |  |
| `axes` | `axes` |  | variable |  |
| `B` | `B` |  | type |  |
| `b` | `b` |  | variable |  |
| `b2` | `b2` |  | variable |  |
| `b3` | `b3` |  | variable |  |
| `Banc` | `TestBench` |  | type |  |
| `banc` | `bench` |  | variable |  |
| `bande` | `band` |  | variable |  |
| `bas` | `low` |  | variable | fusion : même sens que basse |
| `base` | `base` |  | variable |  |
| `basse` | `low` |  | variable | fusion : même sens que bas |
| `bc` | `bc` |  | variable |  |
| `bernoulli` | `bernoulli` |  | fonction, variable |  |
| `beta` | `beta` |  | variable |  |
| `bien_forme` | `well_formed` |  | variable |  |
| `Bilan` | `Summary` |  | type |  |
| `bilan` | `summary` |  | variable |  |
| `bilan_de` | `summary_of` |  | fonction |  |
| `BilanCritere` | `CriterionSummary` |  | type |  |
| `bit` | `bit` |  | variable |  |
| `bits` | `bits` |  | fonction, variable |  |
| `bits16` | `bits16` |  | variable |  |
| `bits32` | `bits32` |  | variable |  |
| `bits8` | `bits8` |  | variable |  |
| `bits_double` | `double_bits` |  | fonction |  |
| `bits_float` | `float_bits` |  | fonction |  |
| `bits_nan_negatif` | `negative_nan_bits` |  | variable |  |
| `bits_nan_positif` | `positive_nan_bits` |  | variable |  |
| `bloc` | `block` |  | variable |  |
| `bloc_` | `block_` |  | variable |  |
| `bloc_calcule_` | `block_ready_` |  | variable |  |
| `bloc_de_la_graine` | `seed_block` |  | fonction |  |
| `bloc_du_critere` | `criterion_block` |  | fonction |  |
| `bloc_max` | `max_block` |  | variable |  |
| `bloc_v1` | `block_v1` |  | variable |  |
| `bloc_v2` | `block_v2` |  | variable |  |
| `bloc_v3` | `block_v3` |  | variable |  |
| `blocage` | `deadlock` |  | variable |  |
| `BlocPhilox` | `PhiloxBlock` |  | type |  |
| `blocs` | `blocks` |  | fonction |  |
| `blocs_lus` | `blocks_read` |  | variable |  |
| `bon` | `good` |  | variable |  |
| `bonnes` | `good_count` |  | variable |  |
| `booleen` | `boolean_text` |  | fonction |  |
| `bord` | `edge` |  | variable |  |
| `bords` | `edges` |  | variable |  |
| `Borne` | `Bound` |  | type |  |
| `borne` | `bound` |  | variable |  |
| `borner` | `bounded` |  | fonction |  |
| `bornes` | `bounds` |  | variable |  |
| `bornes_du_mode_d_emploi` | `documented_bounds` |  | fonction |  |
| `Boucle` | `Loop` |  | type |  |
| `boucle` | `loop` |  | fonction, variable |  |
| `boucle` | `run_loop` | `sandbox/` | fonction, variable |  |
| `boucle_` | `loop_` |  | variable |  |
| `boucle_acceptee` | `loop_accepted` |  | type |  |
| `boucle_en_cours_` | `loop_running_` |  | variable |  |
| `boucles` | `loops` |  | variable |  |
| `boucles_dans_resoudre` | `loops_in_resolve` |  | variable |  |
| `boucles_permises_` | `loops_allowed_` |  | variable |  |
| `bruit` | `noise` |  | variable |  |
| `BruitNeuronal` | `NeuralNoise` |  | valeur |  |
| `brut` | `raw` |  | variable |  |
| `c` | `c` |  | variable |  |
| `c17_facteur_annuel_comme_facteur_k` | `c17_annual_factor_as_k_factor` |  | fonction |  |
| `c17_flux_depuis_instant` | `c17_stream_from_instant` |  | fonction |  |
| `c17_instant_plus_instant` | `c17_instant_plus_instant` |  | fonction |  |
| `c17_pas_depuis_secondes` | `c17_step_from_seconds` |  | fonction |  |
| `Calcul` | `Compute` |  | type |  |
| `calcul` | `compute` |  | variable |  |
| `calcul` | `run_directory` | `apps/headless/tests/test_followups.cpp` | variable |  |
| `calcul_direct` | `compute_directly` |  | fonction |  |
| `Calendrier` | `Calendar` |  | type |  |
| `calendrier` | `calendar` |  | variable |  |
| `calendrier_de` | `calendar_from` |  | fonction |  |
| `candidat` | `candidate` |  | variable |  |
| `capacite` | `capacity` |  | variable |  |
| `caractere` | `character` |  | variable |  |
| `carre` | `square` |  | variable |  |
| `carre_du_debut` | `start_squared` |  | fonction |  |
| `Cas` | `TestCase` |  | type |  |
| `cas` | `test_case` |  | variable |  |
| `cas` | `cases` | `apps/headless/tests/test_command_line.cpp` | variable |  |
| `Case` | `Slot` |  | type |  |
| `Case` | `Cell` | `libs/metrics/tests/test_read_back.cpp` | type |  |
| `cases` | `slots` |  | fonction, variable | fusion : même sens que places |
| `cases_` | `slots_` |  | variable |  |
| `cases_justes` | `correct_slots` |  | variable |  |
| `categories` | `categories` |  | variable |  |
| `Cause` | `Cause` |  | type |  |
| `cause` | `cause` |  | variable | fusion : même sens que refus |
| `causes` | `causes` |  | variable |  |
| `cellule` | `cell` |  | fonction, variable |  |
| `cellule_minimale` | `min_cell` |  | variable |  |
| `cellules` | `cells` |  | variable |  |
| `cellules_max` | `max_cells` |  | variable |  |
| `cellules_max_par_axe` | `max_cells_per_axis` |  | variable |  |
| `cellules_max_par_element` | `max_cells_per_element` |  | variable |  |
| `cellules_par_metre` | `cells_per_meter` |  | variable |  |
| `centre` | `center` |  | variable |  |
| `centre_` | `center_` |  | variable |  |
| `Cerveaux` | `Brains` |  | type |  |
| `cerveaux` | `brains` |  | variable |  |
| `chacune` | `max_each` |  | variable |  |
| `Champ` | `EventField` |  | type, valeur |  |
| `champ` | `field` |  | variable |  |
| `champ_entier` | `write_integer` |  | fonction |  |
| `champ_instant` | `write_instant` |  | fonction |  |
| `champ_reel` | `write_real` |  | fonction |  |
| `champ_texte` | `write_text` |  | fonction |  |
| `champs` | `fields` |  | variable |  |
| `champs_d_un_evenement` | `event_fields` |  | fonction |  |
| `changement` | `change` |  | variable | fusion : même sens que changer, modification, reglage |
| `changer` | `change` |  | fonction, variable | fusion : même sens que changement, modification, reglage |
| `Chantier` | `RunningJob` |  | type |  |
| `chantier` | `job` |  | variable |  |
| `chemin` | `path` |  | fonction, variable |  |
| `chemin_` | `path_` |  | variable |  |
| `chercher` | `find` |  | fonction |  |
| `chercher_impact` | `find_hit` |  | fonction |  |
| `chercher_jeu` | `find_seed_set` |  | fonction |  |
| `chercher_un_changement` | `find_change` |  | fonction |  |
| `Chiffres` | `Digits` |  | type |  |
| `chiffres` | `digits` |  | variable |  |
| `choisie` | `chosen` |  | variable |  |
| `Choix` | `Choice` |  | type |  |
| `choix` | `choice` |  | fonction, variable |  |
| `cible` | `target` |  | variable |  |
| `cinquante_mille_elements` | `fifty_thousand_elements` |  | fonction |  |
| `cite` | `quoted_text` |  | fonction, variable |  |
| `citer` | `quote` |  | fonction |  |
| `clair` | `plain_text` |  | variable |  |
| `clairsemer` | `thin_out` |  | fonction |  |
| `classe` | `bin` |  | variable |  |
| `Classer` | `Classify` |  | type |  |
| `classer` | `classify` |  | variable |  |
| `classes_de_poisson` | `poisson_bins` |  | fonction |  |
| `classes_egales` | `equal_bins` |  | fonction |  |
| `cle` | `key` |  | variable |  |
| `cle_` | `key_` |  | variable |  |
| `cle_formule` | `key_formula` |  | fonction |  |
| `cle_graines` | `seeds_key` |  | variable |  |
| `cle_v1` | `key_v1` |  | variable |  |
| `cle_v2` | `key_v2` |  | variable |  |
| `cle_v3` | `key_v3` |  | variable |  |
| `ClePhilox` | `PhiloxKey` |  | type |  |
| `cles` | `keys` |  | variable |  |
| `cles_decisives` | `decisive_keys` |  | variable |  |
| `cles_obligatoires` | `required_keys` |  | variable |  |
| `Climat` | `Climate` |  | valeur |  |
| `code` | `code` |  | fonction, variable |  |
| `code_demande` | `code_rejected` |  | variable |  |
| `code_echoue` | `code_failed` |  | variable |  |
| `code_erreur` | `code_error` |  | variable |  |
| `code_reussi` | `code_passed` |  | variable |  |
| `codes` | `codes` |  | variable |  |
| `codes_acceptes` | `accepted_codes` |  | variable |  |
| `Colonne` | `Column` |  | type |  |
| `colonne` | `column` |  | variable |  |
| `colonnes` | `columns` |  | variable |  |
| `colonnes_` | `columns_` |  | variable |  |
| `colonnes_de` | `columns_of` |  | fonction |  |
| `command` | `command` |  | espace de noms | fusion : accord avec commande |
| `Commande` | `Command` |  | type |  |
| `commande` | `command` |  | variable | fusion : accord avec command |
| `CommandeDatee` | `TimedCommand` |  | type |  |
| `commandes` | `commands` |  | variable |  |
| `commandes_au_hasard` | `random_commands` |  | fonction |  |
| `commandes_de_la_table_j` | `table_j_commands` |  | fonction |  |
| `commune` | `shared` |  | variable |  |
| `communes` | `common` |  | variable | fusion : accord avec communs |
| `communs` | `common` |  | variable | fusion : accord avec communes |
| `comparer` | `compare` |  | fonction, variable |  |
| `complement` | `complement` |  | variable |  |
| `complet` | `complete` |  | fonction, variable |  |
| `completer` | `fill_in` |  | fonction |  |
| `composante` | `component` |  | variable |  |
| `Compte` | `Tally` |  | type |  |
| `compte` | `tally` |  | variable |  |
| `compter` | `count_matches` |  | fonction |  |
| `compter_disque` | `count_in_disk` |  | fonction |  |
| `compter_lots` | `count_chunks` |  | fonction |  |
| `comptes` | `tallies` |  | variable |  |
| `compteur` | `counter` |  | variable |  |
| `compteur_` | `counter_` |  | variable |  |
| `compteur_formule` | `counter_formula` |  | fonction |  |
| `compteur_v1` | `counter_v1` |  | variable |  |
| `compteur_v2` | `counter_v2` |  | variable |  |
| `compteur_v3` | `counter_v3` |  | variable |  |
| `con` | `con_series` |  | variable |  |
| `cond` | `cond` |  | variable |  |
| `Condition` | `Condition` |  | type |  |
| `condition` | `condition` |  | variable |  |
| `condition_` | `condition_` |  | variable |  |
| `condition_variable` | `condition_variable` |  | type |  |
| `conditions` | `conditions` |  | variable |  |
| `Cone` | `Cone` |  | valeur |  |
| `cone` | `cone` |  | fonction, variable |  |
| `conformes` | `matching` |  | variable |  |
| `connaitre` | `mark_known` |  | fonction |  |
| `connues_` | `known_` |  | variable |  |
| `conseil_sans_regarder` | `unchecked_advice` |  | variable |  |
| `ConsoleEnUtf8` | `Utf8Console` |  | type |  |
| `constant_a` | `equal_to` |  | fonction |  |
| `ConstantA` | `EqualTo` |  | valeur |  |
| `constante` | `constant` |  | variable |  |
| `constante_v1` | `constant_v1` |  | variable |  |
| `constante_v2` | `constant_v2` |  | variable |  |
| `constante_v3` | `constant_v3` |  | variable |  |
| `Constat` | `Finding` |  | type |  |
| `constat` | `finding` |  | fonction, variable |  |
| `constat` | `criterion_summary` | `apps/headless/src/command_line.cpp` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `constats` | `findings` |  | variable |  |
| `constats_de` | `findings_of` |  | fonction |  |
| `constructeur` | `check_constructor` |  | fonction |  |
| `construire` | `build` |  | fonction |  |
| `Contenu` | `Contents` |  | type |  |
| `contenu` | `contents` |  | variable |  |
| `contenu_de` | `contents_of` |  | fonction |  |
| `contenu_lu` | `parsed_lines` |  | fonction |  |
| `Contexte` | `Context` |  | type |  |
| `contexte` | `context` |  | variable |  |
| `contextes_justes` | `correct_contexts` |  | variable |  |
| `contient` | `contains` |  | fonction |  |
| `controle_avertissement` | `warning_check` |  | fonction |  |
| `controler` | `check` |  | fonction, variable | fusion : même sens que verifier |
| `controler_l_ancien` | `check_old` |  | fonction |  |
| `convert` | `convert` |  | type, fonction |  |
| `coordonnee` | `coordinate` |  | fonction, variable |  |
| `coordonnees` | `coordinates` |  | variable |  |
| `copie` | `copy` |  | variable |  |
| `core` | `core` |  | espace de noms |  |
| `Corps` | `Body` |  | type |  |
| `corps` | `body` |  | variable |  |
| `corrigee` | `corrected` |  | variable |  |
| `cosinus` | `cosine` |  | variable |  |
| `cote` | `side` |  | variable |  |
| `cote_max` | `max_side` |  | variable |  |
| `cote_permis` | `allowed_side` |  | variable |  |
| `cote_valide` | `is_valid_side` |  | fonction |  |
| `cotes` | `sides` |  | variable |  |
| `coupe` | `truncated` |  | variable |  |
| `couper` | `split` |  | fonction | fusion : même sens que decouper |
| `couple` | `pair_text` |  | fonction |  |
| `coupure` | `cut` |  | variable |  |
| `coupures` | `cuts` |  | variable |  |
| `cour` | `current` |  | variable | fusion : même sens que courant |
| `courant` | `current` |  | variable | fusion : même sens que cour |
| `courte` | `short_series` |  | variable |  |
| `creation` | `creation_error` |  | variable |  |
| `creations` | `creations` |  | variable |  |
| `creer` | `create` |  | fonction |  |
| `creer_index` | `make_spatial_index` |  | fonction |  |
| `crees` | `created` |  | variable |  |
| `Critere` | `Criterion` |  | type |  |
| `critere` | `criterion` |  | variable |  |
| `criteres` | `criteria` |  | variable |  |
| `croise` | `crossed` |  | variable |  |
| `Croissance` | `Growth` |  | type |  |
| `croissance` | `growth` |  | variable |  |
| `croissants` | `increasing` |  | variable |  |
| `croix` | `cross_shape` |  | variable |  |
| `cumul` | `accumulated` |  | variable |  |
| `cx` | `cx` |  | variable |  |
| `cy` | `cy` |  | variable |  |
| `D` | `D` |  | type |  |
| `d` | `d` |  | variable |  |
| `d1` | `d1` |  | variable |  |
| `d2` | `d2` |  | variable |  |
| `d_un_coup` | `in_one_go` |  | variable | fusion : même sens que en_une_fois |
| `dans_appliquer` | `on_apply` |  | variable |  |
| `dans_l_angle` | `within_angle` |  | variable |  |
| `dans_le_plan` | `in_plane` |  | variable |  |
| `dans_preparer` | `on_prepare` |  | variable |  |
| `dans_resoudre` | `on_resolve` |  | variable |  |
| `dans_une_phase` | `run_in_phase` |  | fonction |  |
| `Date` | `Date` |  | type |  |
| `date` | `date` |  | fonction, variable |  |
| `date` | `time` | `apps/headless/src/formatting.cpp` | fonction, variable |  |
| `date` | `time` | `apps/headless/src/verdict.cpp` | fonction, variable |  |
| `date` | `time` | `apps/headless/tests/` | fonction, variable |  |
| `date` | `time` | `libs/command/` | fonction, variable |  |
| `date` | `time` | `libs/metrics/tests/` | fonction, variable |  |
| `date` | `time` | `libs/scenario/` | fonction, variable |  |
| `date` | `time` | `libs/world/tests/` | fonction, variable |  |
| `date_de_l_ajout` | `addition_time` |  | fonction |  |
| `date_permise` | `allowed_time` |  | variable |  |
| `date_valide` | `date_valid` |  | type |  |
| `datee` | `timed` |  | variable |  |
| `dates` | `times` |  | variable |  |
| `de` | `from` |  | variable | fusion : même sens que depart, depuis |
| `de_l_instant` | `from_instant` |  | variable |  |
| `de_l_original` | `from_original` |  | variable |  |
| `de_periode` | `with_period` |  | fonction |  |
| `de_zero_a_un` | `zero_to_one` |  | variable |  |
| `de_zero_a_un_million` | `zero_to_one_million` |  | variable |  |
| `debut` | `start` |  | fonction, variable | fusion : même sens que depart |
| `debut_` | `start_` |  | variable |  |
| `debut_de` | `start_of` |  | fonction |  |
| `debut_jour` | `day_start` |  | fonction |  |
| `debut_pas` | `step_start` |  | fonction |  |
| `debut_pas_valide` | `step_start_valid` |  | type |  |
| `debuts_` | `starts_` |  | variable |  |
| `decimal` | `decimal` |  | fonction |  |
| `decimales` | `decimals` |  | variable |  |
| `Decoupage` | `Partition` |  | type |  |
| `decoupage` | `partition` |  | variable |  |
| `decouper` | `split` |  | fonction | fusion : même sens que couper |
| `decrire` | `describe` |  | fonction |  |
| `dedans` | `inside` |  | variable |  |
| `Defaut` | `Defect` |  | type |  |
| `defaut` | `default_value` |  | fonction, variable |  |
| `defaut` | `defect` | `libs/metrics/tests/test_read_back.cpp` | fonction, variable |  |
| `defaut` | `defect` | `libs/spatial/src/spatial_index.cpp` | fonction, variable |  |
| `defaut` | `defect` | `libs/spatial/tests/test_spatial_index.cpp` | fonction, variable |  |
| `defaut_de_l_export` | `export_defect` |  | fonction |  |
| `defaut_du_fichier` | `file_defect` |  | fonction |  |
| `defauts` | `defects` |  | variable |  |
| `definitif` | `final_path` |  | fonction, variable |  |
| `definitif_` | `final_path_` |  | variable |  |
| `definition` | `definition` |  | fonction, variable |  |
| `definition_` | `definition_` |  | variable |  |
| `definition_serie` | `series_definition` |  | variable |  |
| `definition_type` | `event_definition` |  | variable |  |
| `DefinitionEvenements` | `EventDefinition` |  | type |  |
| `Definitions` | `Definitions` |  | type |  |
| `definitions` | `definitions` |  | variable |  |
| `definitions_libres` | `checked_definitions` |  | fonction |  |
| `DefinitionSerie` | `SeriesDefinition` |  | type |  |
| `dehors` | `outside` |  | variable |  |
| `deja` | `already` |  | variable |  |
| `deja_inscrit` | `already_registered` |  | variable |  |
| `deja_vues` | `already_seen` |  | variable |  |
| `Demande` | `Request` |  | type |  |
| `demande` | `request` |  | fonction, variable |  |
| `demander` | `run_query` |  | fonction, variable |  |
| `demander_arret` | `request_stop` |  | fonction |  |
| `DemandeRefusee` | `RequestRejected` |  | type |  |
| `demandes` | `requests` |  | variable |  |
| `demi_angle` | `half_angle` |  | variable |  |
| `demi_periodes` | `half_periods` |  | variable |  |
| `Depart` | `Setup` |  | type |  |
| `Depart` | `Initial` | `libs/sched/` | type |  |
| `depart` | `setup` |  | fonction, variable |  |
| `depart` | `start` | `apps/headless/tests/test_result_directory.cpp` | fonction, variable | fusion : même sens que debut |
| `depart` | `start` | `libs/core/tests/` | fonction, variable | fusion : même sens que debut |
| `depart` | `start` | `libs/metrics/tests/` | fonction, variable | fusion : même sens que debut |
| `depart` | `initial` | `libs/sched/` | fonction, variable |  |
| `depart` | `from` | `libs/spatial/` | fonction, variable | fusion : même sens que de, depuis |
| `depart_` | `setup_` |  | variable |  |
| `depart_d_essai` | `test_setup` |  | fonction |  |
| `depart_de_la_table_d` | `table_d_setup` |  | fonction |  |
| `depart_de_la_table_j` | `table_j_setup` |  | fonction |  |
| `depart_du_monde` | `world_setup` |  | variable |  |
| `depart_long` | `from_long` |  | variable |  |
| `depart_travers` | `from_cross` |  | variable |  |
| `DepartLu` | `ParsedSetup` |  | type |  |
| `DepartRefuse` | `RejectedSetup` |  | type |  |
| `departs_refuses` | `rejected_setups` |  | fonction |  |
| `depassee` | `expired` |  | fonction |  |
| `depassee_` | `expired_` |  | variable |  |
| `deplacer` | `move_particles` |  | fonction |  |
| `deplacer` | `move_path` | `apps/headless/tests/` | fonction |  |
| `depuis` | `from` |  | variable | fusion : même sens que de, depart |
| `depuis_les_phases` | `from_phases` |  | variable |  |
| `depuis_minuit` | `since_midnight` |  | variable |  |
| `depuis_zero` | `from_zero` |  | variable |  |
| `deranger` | `disturb` |  | fonction |  |
| `dernier` | `last` |  | variable | fusion : accord avec derniere |
| `dernier_` | `last_` |  | variable | fusion : accord avec derniere_ |
| `dernier_accepte` | `last_accepted` |  | variable |  |
| `dernier_anneau` | `last_ring` |  | variable |  |
| `dernier_bloc` | `last_block` |  | variable |  |
| `dernier_identifiant` | `last_id` |  | variable |  |
| `dernier_instant` | `last_instant` |  | variable |  |
| `dernier_parent` | `last_parent` |  | variable |  |
| `derniere` | `last` |  | fonction, variable | fusion : accord avec dernier |
| `derniere_` | `last_` |  | variable | fusion : accord avec dernier_ |
| `derniere_de` | `last_of` |  | fonction |  |
| `derniere_graine` | `last_seed` |  | variable |  |
| `derniere_ligne` | `last_line` |  | fonction |  |
| `derniere_somme` | `last_sum` |  | variable |  |
| `Des` | `Dice` |  | type |  |
| `des` | `make_dice` |  | fonction |  |
| `description` | `description` |  | variable |  |
| `desordre` | `shuffled` |  | variable |  |
| `destination` | `destination` |  | variable | fusion : même sens que arrivee |
| `deux` | `two` |  | variable |  |
| `deux_32` | `two_pow_32` |  | variable | fusion : même sens que deux_puissance_32 |
| `deux_chiffres` | `two_digits` |  | variable |  |
| `deux_puissance_32` | `two_pow_32` |  | variable | fusion : même sens que deux_32 |
| `deux_topologies` | `both_topologies` |  | variable | fusion : même sens que les_deux_formes |
| `difference` | `difference` |  | fonction, variable | fusion : même sens que ecart |
| `difference_formule` | `difference_formula` |  | fonction |  |
| `differences` | `differences` |  | variable | fusion : même sens que ecarts |
| `differentes` | `distinct` |  | variable |  |
| `differents` | `different` |  | variable |  |
| `direct` | `direct` |  | variable |  |
| `direction` | `direction` |  | variable |  |
| `directions` | `directions` |  | variable |  |
| `disparu` | `vanished` |  | variable |  |
| `Disque` | `Disk` |  | valeur |  |
| `disque` | `disk` |  | fonction |  |
| `disque_depuis` | `disk_from` |  | fonction |  |
| `disque_en` | `disk_at` |  | fonction |  |
| `disques` | `disk_count` |  | variable |  |
| `distance` | `distance` |  | fonction, variable |  |
| `distance_a_venir` | `upcoming_distance` |  | variable |  |
| `distance_au_carre` | `distance_squared` |  | variable |  |
| `distance_carree` | `squared_distance` |  | fonction |  |
| `distance_valide` | `distance_valid` |  | type |  |
| `distances` | `distances` |  | variable |  |
| `dit` | `told` |  | variable |  |
| `divise_grandeur` | `over_quantity` |  | variable |  |
| `divise_nombre` | `over_number` |  | variable |  |
| `diviseur` | `divisor` |  | variable |  |
| `division` | `division` |  | variable |  |
| `division_composee` | `compound_division` |  | type |  |
| `dix` | `ten` |  | variable |  |
| `do_decimal_point` | `do_decimal_point` |  | fonction |  |
| `do_grouping` | `do_grouping` |  | fonction |  |
| `do_thousands_sep` | `do_thousands_sep` |  | fonction |  |
| `Domaine` | `Domain` |  | type |  |
| `domaine` | `domain` |  | variable |  |
| `domaine_de` | `domain_of` |  | fonction |  |
| `DomaineEntier` | `IntegerDomain` |  | type |  |
| `domaines` | `domains` |  | variable |  |
| `donne` | `given` |  | variable |  |
| `donne_` | `raised_` |  | variable |  |
| `donnee` | `datum` |  | type, variable |  |
| `donnee` | `watched` | `sandbox/` | type, variable |  |
| `donner` | `raise` |  | fonction |  |
| `donneur` | `donor` |  | variable |  |
| `dormeurs` | `sleepers` |  | variable |  |
| `DORT` | `SLEEPING` |  | valeur |  |
| `dort` | `asleep` |  | variable |  |
| `DORT_F` | `SLEEPING_F` |  | valeur |  |
| `dossier` | `directory` |  | variable |  |
| `dossier_de` | `directory_of` |  | fonction |  |
| `dossier_de_scenarios` | `is_scenario_directory` |  | fonction |  |
| `DossierCourant` | `WorkingDirectory` |  | type |  |
| `DossierDeResultats` | `ResultDirectory` |  | type |  |
| `DossierModifie` | `DirectoryChanged` |  | type |  |
| `DossierProvisoire` | `StagingDirectory` |  | type |  |
| `DossierTemporaire` | `TemporaryDirectory` |  | type |  |
| `double_de` | `double_from` |  | fonction |  |
| `double_max` | `max_double` |  | variable |  |
| `dresser_bilan` | `summarize` |  | fonction |  |
| `droits_respectes` | `permissions_enforced` |  | fonction |  |
| `dt` | `dt` |  | variable |  |
| `du_champ` | `field_label` |  | variable |  |
| `du_lot` | `chunk_slot` |  | variable |  |
| `du_lot` | `chunk_total` | `libs/world/src/measurement.cpp` | variable |  |
| `du_pas` | `from_step` |  | variable |  |
| `du_rang` | `dice_for_index` |  | variable |  |
| `du_restaure` | `from_restored` |  | variable |  |
| `du_type` | `type_label` |  | variable |  |
| `duree` | `duration` |  | variable |  |
| `duree_` | `duration_` |  | variable |  |
| `duree_d_une_fenetre` | `window_duration` |  | fonction |  |
| `duree_jour` | `day_duration` |  | fonction |  |
| `duree_jour_` | `day_duration_` |  | variable |  |
| `duree_permise` | `allowed_duration` |  | variable |  |
| `duree_puissance` | `duration_power` |  | variable |  |
| `DureeEcologique` | `EcologicalDuration` |  | type |  |
| `DureeNeuronale` | `NeuralDuration` |  | type |  |
| `E` | `E` |  | type |  |
| `e` | `e` |  | variable |  |
| `ecart` | `displacement` |  | fonction, variable |  |
| `ecart` | `first_difference` | `apps/headless/tests/test_outputs.cpp` | fonction, variable | fusion : même sens que premier_ecart |
| `ecart` | `difference` | `libs/core/tests/` | fonction, variable | fusion : déjà anglais : difference |
| `ecart` | `offset` | `libs/core/tests/test_hashing.cpp` | fonction, variable |  |
| `ecart` | `offset` | `libs/core/tests/test_random_draws.cpp` | fonction, variable |  |
| `ecart` | `deviation` | `libs/core/tests/test_random_statistics.cpp` | fonction, variable |  |
| `ecart` | `gap` | `libs/spatial/tests/test_spatial_index_cases.cpp` | fonction, variable |  |
| `ecart` | `relative_error` | `libs/world/tests/test_exchange.cpp` | fonction, variable |  |
| `ecart` | `first_difference` | `libs/world/tests/world_helpers.hpp` | fonction, variable | fusion : même sens que premier_ecart |
| `ecart_avec_table_x` | `difference_from_table_x` |  | fonction |  |
| `ecart_des_hash` | `hash_difference` |  | fonction |  |
| `ecart_formule` | `displacement_formula` |  | fonction |  |
| `ecart_sur_un_axe` | `displacement_on_axis` |  | fonction |  |
| `ecart_translate` | `translated_displacement` |  | variable |  |
| `ecart_type` | `standard_deviation` |  | variable |  |
| `ecarts` | `differences` |  | variable | fusion : déjà anglais : differences |
| `ecarts_des_lots` | `chunk_differences` |  | variable |  |
| `ecarts_des_pas` | `step_differences` |  | variable |  |
| `Echange` | `Exchange` |  | type |  |
| `echange` | `exchange` |  | variable |  |
| `echanger` | `exchange_energy` |  | fonction |  |
| `echantillon` | `sample_size` |  | variable |  |
| `Echeance` | `Deadline` |  | type |  |
| `echeance` | `deadline` |  | variable | fusion : même sens que limite |
| `echec` | `failure` |  | fonction, variable |  |
| `echec` | `fail` | `sandbox/` | fonction, variable | fusion : même sens que mal |
| `echec_creation` | `failing_creation` |  | variable |  |
| `echouer_si_fautif` | `fail_if_faulty` |  | fonction |  |
| `ecologique` | `ecological` |  | variable |  |
| `ecr` | `write_clock` |  | variable |  |
| `ecrire` | `to_text` |  | fonction, variable | fusion : même sens que texte |
| `ecrire` | `write_file` | `libs/metrics/tests/` | fonction, variable | fusion : même sens que ecrire_fichier, ecrire_le_fichier |
| `ecrire` | `write_letter` | `libs/sched/tests/` | fonction, variable |  |
| `ecrire_au_plus_court` | `format_shortest` |  | fonction |  |
| `ecrire_bilan` | `summary_text` |  | fonction |  |
| `ecrire_cle` | `format_key` |  | fonction |  |
| `ecrire_constat` | `finding_text` |  | fonction |  |
| `ecrire_fichier` | `write_file` |  | fonction | fusion : même sens que ecrire, ecrire_le_fichier |
| `ecrire_hash` | `format_hash` |  | fonction |  |
| `ecrire_le_fichier` | `write_file` |  | fonction | fusion : même sens que ecrire, ecrire_fichier |
| `ecrire_le_schema` | `write_schema` |  | fonction |  |
| `ecrire_le_tampon` | `flush_buffer` |  | fonction |  |
| `ecrire_les_lignes` | `write_rows` |  | fonction |  |
| `ecrire_reel` | `format_real` |  | fonction |  |
| `ecrire_secondes` | `format_seconds` |  | fonction |  |
| `ecrit` | `written` |  | variable |  |
| `ecrit_par_b` | `written_by_b` |  | variable |  |
| `ecrits` | `written_files` |  | variable |  |
| `effacement` | `on_erase` |  | variable |  |
| `effacer` | `erase` |  | fonction |  |
| `effacer_l_ancien` | `erase_old` |  | fonction |  |
| `effectif_permis` | `allowed_count` |  | variable |  |
| `effectifs` | `counts` |  | variable |  |
| `egal` | `has_equality` |  | variable |  |
| `egal` | `equals_sign` | `libs/scenario/tests/test_parsing.cpp` | variable |  |
| `egalite` | `equality` |  | type |  |
| `egaux` | `equal` |  | variable |  |
| `egaux_ensuite` | `equal_afterwards` |  | variable |  |
| `eh` | `eh` |  | variable |  |
| `elague` | `pruned` |  | variable |  |
| `elargi` | `widened` |  | variable |  |
| `elargir` | `widen` |  | fonction |  |
| `Element` | `Element` |  | type |  |
| `element` | `element` |  | variable |  |
| `elements` | `elements` |  | variable |  |
| `elements_` | `elements_` |  | variable |  |
| `elements_max` | `max_elements` |  | variable |  |
| `emettre` | `emit` |  | variable |  |
| `empechement` | `blocker` |  | variable |  |
| `empechement_de` | `blocker_of` |  | fonction |  |
| `emplacement` | `location` |  | variable | fusion : même sens que endroit |
| `en_3d` | `to_3d` |  | fonction |  |
| `en_cause` | `culprit` |  | variable |  |
| `en_clair` | `describe_replacements` |  | fonction, variable |  |
| `en_clair` | `duration_text` | `apps/headless/src/report.cpp` | fonction, variable |  |
| `en_cours` | `running` |  | variable |  |
| `en_erreur` | `fails` |  | variable |  |
| `en_metres` | `to_meters` |  | fonction |  |
| `en_microsecondes` | `to_microseconds` |  | fonction |  |
| `en_plusieurs` | `in_several` |  | variable |  |
| `en_secondes` | `to_seconds` |  | fonction |  |
| `en_tete` | `header` |  | variable | fusion : même sens que entete |
| `en_trop` | `one_too_many` |  | variable |  |
| `en_une_fois` | `in_one_go` |  | variable | fusion : même sens que d_un_coup |
| `en_utf8` | `to_utf8` |  | fonction |  |
| `en_x` | `x_span` |  | variable |  |
| `en_x` | `on_x` | `libs/scenario/tests/test_bounds.cpp` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `en_y` | `y_span` |  | variable |  |
| `EnAvancement` | `Advancing` |  | valeur |  |
| `encadre` | `banner` |  | fonction |  |
| `EnClair` | `CommandText` |  | type |  |
| `encours` | `in_progress` |  | variable |  |
| `endroit` | `location` |  | variable | fusion : même sens que emplacement |
| `Energie` | `Energy` |  | type |  |
| `energie` | `energy` |  | fonction, variable |  |
| `energie_` | `energy_` |  | variable |  |
| `energie_duree` | `energy_duration` |  | variable |  |
| `energie_max_initiale` | `max_initial_energy` |  | variable |  |
| `energie_permise` | `allowed_energy` |  | variable |  |
| `energie_pt` | `energy_pt` |  | variable |  |
| `energie_puissance` | `energy_power` |  | variable |  |
| `energie_reservoir_` | `reservoir_energy_` |  | variable |  |
| `energie_totale` | `total_energy` |  | fonction, variable |  |
| `energie_totale_` | `total_energy_` |  | variable |  |
| `energie_tp` | `energy_tp` |  | variable |  |
| `EnergieInvalide` | `InvalidEnergy` |  | valeur |  |
| `energies` | `energies` |  | variable |  |
| `energies_a` | `energies_at` |  | variable |  |
| `energies_apres` | `energies_after` |  | fonction |  |
| `energies_de` | `energies_of` |  | fonction |  |
| `enfants` | `child_count` |  | fonction |  |
| `Ensemble` | `AllTypes` |  | type |  |
| `ensuite_ensemble` | `together_afterwards` |  | variable |  |
| `EnTete` | `Header` |  | type |  |
| `entete` | `header` |  | variable | fusion : même sens que en_tete |
| `entier` | `uniform_int` |  | fonction, variable |  |
| `entier` | `integer` | `libs/metrics/tests/test_read_back.cpp` | fonction, variable |  |
| `entier` | `integer` | `libs/scenario/src/` | fonction, variable |  |
| `entier` | `integer` | `libs/scenario/tests/` | fonction, variable |  |
| `entier_formule` | `uniform_int_formula` |  | fonction |  |
| `entier_max` | `max_int` |  | variable |  |
| `entier_min` | `min_int` |  | variable |  |
| `Entiers` | `Integers` |  | type |  |
| `entiers` | `integers` |  | variable |  |
| `Entite` | `Entity` |  | type |  |
| `entite` | `entity` |  | variable |  |
| `entite_max` | `max_entity` |  | variable |  |
| `entites_` | `entities_` |  | variable |  |
| `entre` | `between` |  | fonction, variable |  |
| `entre_guillemets` | `in_quotes` |  | fonction |  |
| `Entree` | `JournalEntry` |  | type |  |
| `entree` | `entry` |  | variable |  |
| `entree` | `input` | `libs/sched/tests/test_substeps.cpp` | variable |  |
| `entrees` | `inputs` |  | variable |  |
| `entrees` | `entries` | `apps/headless/src/files.cpp` | variable |  |
| `Enumeration` | `Enumeration` |  | type |  |
| `enumerer` | `join_choices` |  | fonction |  |
| `Epreuve` | `Lockstep` |  | type |  |
| `epreuve` | `lockstep` |  | variable |  |
| `epsilon` | `epsilon` |  | variable |  |
| `epuise` | `exhausted` |  | variable |  |
| `Erreur` | `Error` |  | type |  |
| `erreur` | `error` |  | variable | fusion : même sens que faute |
| `erreur_` | `error_` |  | variable |  |
| `erreur_attrapee` | `error_caught` |  | variable |  |
| `erreur_de` | `error_from` |  | fonction |  |
| `erreur_des_ouvriers` | `worker_error` |  | fonction |  |
| `erreur_des_ouvriers_` | `worker_error_` |  | variable |  |
| `ErreurDeLot` | `ChunkError` |  | type |  |
| `ErreurDEssai` | `TestError` |  | type |  |
| `erreurs` | `errors` |  | fonction, variable | fusion : même sens que fautes |
| `erreurs_` | `errors_` |  | variable |  |
| `erreurs_de` | `errors_from` |  | fonction |  |
| `Espace` | `Space` |  | type |  |
| `espace` | `space` |  | fonction, variable |  |
| `espace_` | `space_` |  | variable |  |
| `espace_haut` | `raised` |  | variable |  |
| `Essai` | `Trial` |  | type, valeur |  |
| `Essai` | `Attempt` | `apps/headless/src/files.cpp` | type, valeur |  |
| `Essai` | `Test` | `libs/core/include/alife/core/random.hpp` | type, valeur |  |
| `Essai` | `Action` | `libs/metrics/tests/test_declarations.cpp` | type, valeur | fusion : déjà anglais : Action |
| `Usage.Essai` | `Test` |  | type, valeur |  |
| `essai` | `trial` |  | variable |  |
| `essai` | `attempt` | `apps/headless/tests/test_followups.cpp` | variable |  |
| `essai` | `attempt` | `apps/headless/tests/test_result_directory.cpp` | variable |  |
| `essai` | `test_usage` | `libs/core/tests/test_random.cpp` | variable |  |
| `essai` | `action` | `libs/metrics/tests/test_declarations.cpp` | variable | fusion : déjà anglais : actiongeste |
| `essai` | `run_scenario` | `sandbox/` | variable |  |
| `essais` | `trials` |  | variable |  |
| `essais` | `directory_count` | `libs/metrics/tests/test_read_back.cpp` | variable |  |
| `essais_max` | `max_attempts` |  | variable |  |
| `essayer` | `try_calls` |  | variable |  |
| `est` | `east` |  | variable |  |
| `est_du_temps` | `is_time` |  | variable |  |
| `est_duree` | `is_duration` |  | variable |  |
| `est_grandeur` | `is_quantity` |  | variable |  |
| `est_lettre` | `is_letter` |  | fonction | fusion : même sens que lettre |
| `est_nan` | `is_nan` |  | variable |  |
| `est_un_nom` | `is_name` |  | variable |  |
| `est_une_part` | `is_fraction` |  | variable |  |
| `est_zero_positif` | `is_positive_zero` |  | fonction |  |
| `etape` | `stage` |  | variable |  |
| `Etat` | `State` |  | type |  |
| `etat` | `state` |  | fonction, variable |  |
| `etat` | `status` | `libs/scenario/src/` | fonction, variable |  |
| `etat_` | `state_` |  | variable |  |
| `etat_de` | `state_of` |  | fonction |  |
| `etats` | `states` |  | variable |  |
| `Ete` | `Summer` |  | valeur |  |
| `ete` | `summer` |  | variable |  |
| `etendue` | `extent` |  | variable |  |
| `etrange_` | `odd_` |  | variable |  |
| `etranger` | `foreign` |  | variable |  |
| `etrangers` | `foreign_entries` |  | variable |  |
| `etranges` | `odd_values` |  | variable |  |
| `Etre` | `Creature` |  | type |  |
| `etre` | `creature` |  | variable |  |
| `etres` | `creatures` |  | variable |  |
| `Evenement` | `Event` |  | type |  |
| `evenement` | `event` |  | fonction, variable |  |
| `Evenements` | `EventLog` |  | type |  |
| `evenements` | `events` |  | fonction, variable |  |
| `evenements` | `event_logs` | `libs/metrics/include/alife/metrics/registry.hpp` | fonction, variable |  |
| `evenements` | `event_logs` | `libs/metrics/src/registry.cpp` | fonction, variable |  |
| `croise.evenements` | `event_logs` |  | fonction, variable |  |
| `registre.evenements` | `event_logs` |  | fonction, variable |  |
| `registre_.evenements` | `event_logs` |  | fonction, variable |  |
| `evenements_` | `event_logs_` |  | variable |  |
| `evenements_attendus` | `expected_events` |  | fonction, variable |  |
| `evenements_de` | `events_of` |  | fonction |  |
| `exacte` | `exact` |  | variable |  |
| `examiner` | `examine` |  | variable |  |
| `exception` | `exception` |  | variable |  |
| `executer` | `execute` |  | fonction, variable |  |
| `executer_commande` | `run_command_line` |  | fonction |  |
| `executer_graine` | `run_seed` |  | fonction |  |
| `executer_une` | `run_once` |  | fonction |  |
| `executions` | `executions` |  | variable |  |
| `exemple_du_mode_d_emploi` | `documented_example` |  | variable |  |
| `exhaustif` | `exhaustive` |  | fonction |  |
| `exigence` | `requirement` |  | fonction, variable |  |
| `exiger` | `require` |  | fonction |  |
| `exiger_boucles_permises` | `require_loops_allowed` |  | fonction |  |
| `exiger_egal` | `require_equal` |  | fonction |  |
| `exiger_egal_nombre` | `require_equal_number` |  | fonction |  |
| `exiger_energie` | `require_valid_energy` |  | fonction |  |
| `exiger_repos` | `require_idle` |  | fonction |  |
| `exiger_valide` | `require_valid` |  | fonction |  |
| `existe` | `path_exists` |  | fonction, variable |  |
| `expliquer` | `explain` |  | fonction |  |
| `explorer` | `explore` |  | fonction |  |
| `exponentielle` | `exponential` |  | fonction, variable |  |
| `exporter` | `export_csv` |  | fonction |  |
| `exporter_la_graine` | `export_seed` |  | fonction |  |
| `exporter_vers` | `export_to` |  | variable |  |
| `exports` | `exports` |  | variable |  |
| `exports_` | `exports_` |  | variable |  |
| `exposant` | `exponent` |  | variable |  |
| `exposant_max` | `max_exponent` |  | variable |  |
| `exposant_min` | `min_exponent` |  | variable |  |
| `extension` | `extension` |  | variable |  |
| `externe` | `outer` |  | variable | fusion : accord avec externes |
| `externes` | `outer` |  | variable | fusion : accord avec externe |
| `F` | `F` |  | type |  |
| `f` | `f` |  | variable |  |
| `f1` | `f1` |  | variable |  |
| `f2` | `f2` |  | variable |  |
| `f3` | `f3` |  | variable |  |
| `f4` | `f4` |  | variable |  |
| `f5` | `f5` |  | variable |  |
| `facteur` | `factor` |  | variable |  |
| `facteur_annuel` | `annual_factor` |  | fonction |  |
| `facteur_k` | `k_factor` |  | fonction |  |
| `FacteurAnnuel` | `AnnualFactor` |  | type |  |
| `FacteurK` | `KFactor` |  | type |  |
| `facultative` | `is_optional` |  | variable |  |
| `FAIRE` | `RUN` |  | valeur |  |
| `faire_des_lots` | `run_chunks` |  | fonction |  |
| `faire_un_pas` | `run_step` |  | fonction |  |
| `fait` | `done` |  | variable | fusion : accord avec faits |
| `faits` | `done` |  | variable | fusion : accord avec fait |
| `famille` | `family` |  | variable |  |
| `famille_element` | `element_family` |  | variable |  |
| `famille_monde` | `world_family` |  | variable |  |
| `famille_requete` | `query_family` |  | variable |  |
| `famille_test` | `test_family` |  | variable |  |
| `fausser` | `corrupt` |  | variable |  |
| `fausses` | `wrong_count` |  | variable | fusion : même sens que faux |
| `Faute` | `Flaw` |  | type |  |
| `faute` | `error` |  | variable | fusion : même sens que erreur |
| `faute` | `flaw` | `libs/sched/tests/test_substeps.cpp` | variable |  |
| `faute_` | `flaw_` |  | variable |  |
| `Fautes` | `ErrorList` |  | type |  |
| `fautes` | `error_list` |  | variable |  |
| `fautes` | `errors` | `libs/scenario/tests/` | variable | fusion : même sens que erreurs |
| `fautes_` | `error_list_` |  | variable |  |
| `fautes_de` | `errors_in` |  | fonction |  |
| `fautes_du_jeu` | `seed_set_errors` |  | variable |  |
| `fautes_par_fichier` | `errors_by_file` |  | fonction |  |
| `fautif` | `faulty` |  | variable | fusion : même sens que fautive |
| `fautif_` | `faulty_` |  | variable |  |
| `fautifs` | `faulty_mask` |  | variable |  |
| `fautive` | `faulty` |  | variable | fusion : même sens que fautif |
| `faux` | `wrong` |  | variable |  |
| `faux` | `wrong_count` | `libs/spatial/tests/test_spatial_index_parallel.cpp` | variable | fusion : même sens que fausses |
| `Fenetre` | `Window` |  | type |  |
| `fenetre` | `window` |  | fonction, variable |  |
| `fenetres` | `windows` |  | fonction, variable |  |
| `fenetres_` | `windows_` |  | variable |  |
| `fenetres_de` | `windows_of` |  | fonction |  |
| `fenetres_max` | `max_windows` |  | variable |  |
| `fenetres_max_` | `max_windows_` |  | variable |  |
| `fenetres_max_par_defaut` | `default_max_windows` |  | variable |  |
| `fenetres_table_x` | `table_x_windows` |  | variable |  |
| `FERMER` | `CLOSE` |  | valeur |  |
| `fermer` | `close` |  | fonction |  |
| `Fibre` | `Fiber` |  | type |  |
| `fibre_debut` | `fiber_start` |  | fonction |  |
| `fibre_echanger` | `fiber_switch` |  | fonction |  |
| `Fichier` | `File` |  | valeur |  |
| `fichier` | `file` |  | fonction, variable |  |
| `fichier_` | `file_` |  | variable |  |
| `FichierAttendu` | `ExpectedFile` |  | type |  |
| `FichierCsv` | `CsvFile` |  | type |  |
| `FichierEcrit` | `WrittenFile` |  | type |  |
| `fichiers` | `files` |  | variable |  |
| `file` | `queue` |  | variable |  |
| `Filtre` | `Filter` |  | type |  |
| `filtre` | `filter` |  | variable |  |
| `FIN` | `END` |  | valeur |  |
| `fin` | `end` |  | variable |  |
| `fin` | `fine` | `libs/sched/tests/test_substeps.cpp` | variable |  |
| `.fin` | `end` | `libs/sched/tests/test_substeps.cpp` | variable |  |
| `fin_` | `end_` |  | variable |  |
| `fin_de` | `end_of` |  | fonction |  |
| `fin_de_ligne` | `line_ending` |  | variable |  |
| `fin_des_essais` | `test_end` |  | variable |  |
| `fin_du_flux` | `stream_end` |  | variable |  |
| `fin_us` | `end_us` |  | variable |  |
| `Fini` | `Finished` |  | type |  |
| `fini` | `finished` |  | fonction, variable | fusion : accord avec finie, finis |
| `fini` | `finish` | `sandbox/` | fonction, variable |  |
| `fini_et_positif_ou_nul` | `is_finite_and_nonnegative` |  | fonction |  |
| `finie` | `is_finished` |  | fonction, variable |  |
| `finie` | `finished` | `sandbox/` | fonction, variable | fusion : accord avec fini, finis |
| `finir_la_ligne` | `end_line` |  | fonction |  |
| `finis` | `finished` |  | variable | fusion : accord avec fini, finie |
| `fins` | `end_count` |  | variable |  |
| `float_de` | `float_from` |  | fonction |  |
| `flux` | `stream` |  | fonction, variable |  |
| `flux_` | `stream_` |  | variable |  |
| `flux_accepte` | `stream_accepted` |  | type |  |
| `flux_de` | `stream_of` |  | fonction |  |
| `flux_de_la_ligne` | `row_stream` |  | fonction |  |
| `flux_monde` | `world_stream` |  | fonction |  |
| `flux_monde_accepte` | `world_stream_accepted` |  | type |  |
| `flux_monde_valide` | `world_stream_valid` |  | type |  |
| `flux_temoin` | `witness_stream` |  | variable |  |
| `flux_valide` | `stream_valid` |  | type |  |
| `FluxAleatoire` | `RandomStream` |  | type |  |
| `fois` | `repeat` |  | variable |  |
| `fois_grandeur` | `times_quantity` |  | variable |  |
| `fois_nombre` | `times_number` |  | variable |  |
| `Fonction` | `Function` |  | type |  |
| `forme` | `shape` |  | variable |  |
| `forme_d_un_nom` | `is_well_formed_name` |  | fonction |  |
| `formule` | `formula` |  | fonction |  |
| `fraction` | `fraction` |  | variable | fusion : même sens que part |
| `fraction_du_jour` | `day_fraction` |  | variable |  |
| `francaise` | `french` |  | variable |  |
| `fs` | `fs` |  | espace de noms |  |
| `g` | `g` |  | variable |  |
| `gamma_splitmix` | `splitmix_gamma` |  | variable |  |
| `garde` | `guard` |  | variable |  |
| `gardees` | `kept` |  | variable | fusion : accord avec gardes ; même sens que garder |
| `garder` | `kept` |  | variable | fusion : même sens que gardees, gardes |
| `garder_la_plus_petite` | `keep_lowest` |  | fonction |  |
| `gardes` | `kept` |  | variable | fusion : accord avec gardees ; même sens que garder |
| `geante` | `gigantic` |  | variable |  |
| `gen` | `gen` |  | variable |  |
| `gen_angle` | `gen_angle` |  | fonction |  |
| `gen_borne` | `gen_bound` |  | fonction |  |
| `gen_champ` | `gen_field` |  | fonction |  |
| `gen_composantes` | `gen_components` |  | fonction |  |
| `gen_composantes_non_nulles` | `gen_nonzero_components` |  | fonction |  |
| `gen_coordonnee` | `gen_coordinate` |  | fonction |  |
| `gen_decimal` | `gen_decimal` |  | fonction |  |
| `gen_double` | `gen_double` |  | fonction |  |
| `gen_duree` | `gen_duration` |  | fonction |  |
| `gen_duree_non_nulle` | `gen_nonzero_duration` |  | fonction |  |
| `gen_ecart` | `gen_gap` |  | fonction |  |
| `gen_entier` | `gen_int` |  | fonction |  |
| `gen_indice` | `gen_index` |  | fonction |  |
| `gen_k` | `gen_k` |  | fonction |  |
| `gen_mot` | `gen_word` |  | fonction |  |
| `gen_nombre` | `gen_number` |  | fonction |  |
| `gen_nombre_non_nul` | `gen_nonzero_number` |  | fonction |  |
| `gen_valeur` | `gen_value` |  | fonction |  |
| `gen_valeur_melee` | `gen_mixed_value` |  | fonction |  |
| `gen_valeur_non_nulle` | `gen_nonzero_value` |  | fonction |  |
| `Gene` | `Disturbance` |  | type |  |
| `gene` | `disturbance` |  | fonction, variable |  |
| `gene_a_preparer` | `prepared_obstacles` |  | variable |  |
| `generateur` | `generator` |  | variable |  |
| `GenerateurIds` | `IdGenerator` |  | type |  |
| `generations` | `generations` |  | variable |  |
| `genes` | `disturbances` |  | variable |  |
| `Genre` | `Kind` |  | type | fusion : même sens que Sorte |
| `genre` | `kind` |  | variable | fusion : même sens que sorte |
| `geste` | `action` |  | variable | fusion : déjà anglais : actionessai |
| `gestes` | `actions` |  | variable |  |
| `Globals` | `Globals` |  | type |  |
| `graine` | `seed` |  | variable |  |
| `graine_naissances` | `birth_seed` |  | variable |  |
| `graines` | `seeds` |  | variable |  |
| `graines_a_la_fois` | `parallel_seeds` |  | variable |  |
| `graines_de` | `seeds_of` |  | fonction |  |
| `graines_du_calcul` | `run_seeds` |  | variable |  |
| `graines_reussies` | `passed_seeds` |  | variable |  |
| `grand` | `large` |  | variable |  |
| `grand_pas` | `large_step` |  | variable |  |
| `grande` | `larger` |  | variable |  |
| `grande_annee` | `large_year` |  | variable |  |
| `grandes` | `large_count` |  | variable |  |
| `grandeur` | `magnitude` |  | variable | fusion : même sens que taille |
| `Grandeurs` | `Quantities` |  | type |  |
| `gravite` | `severity` |  | fonction |  |
| `grille` | `on_grid` |  | variable |  |
| `H` | `H` |  | type |  |
| `h` | `h` |  | variable |  |
| `habituel` | `usual` |  | variable |  |
| `Hachable` | `Hashable` |  | type |  |
| `hacher` | `compute_hash` |  | variable |  |
| `hacheur` | `hasher` |  | variable |  |
| `HacheurEtat` | `StateHasher` |  | type |  |
| `hasard` | `dice` |  | variable |  |
| `hasard` | `randomness` | `libs/world/tests/naive_reference.hpp` | variable |  |
| `hash` | `hash` |  | fonction, variable |  |
| `hash_1` | `hash_1` |  | variable |  |
| `hash_1_2` | `hash_1_2` |  | variable |  |
| `hash_1_2_3` | `hash_1_2_3` |  | variable |  |
| `hash_avant` | `hash_before` |  | variable |  |
| `hash_de` | `hash_of` |  | fonction |  |
| `hash_des_mots` | `hash_of_words` |  | fonction |  |
| `hash_des_valeurs` | `hash_of_values` |  | fonction |  |
| `hash_du_contrat` | `contract_hash` |  | fonction |  |
| `hash_du_monde` | `world_hash` |  | variable |  |
| `hash_en` | `hash_as` |  | fonction |  |
| `hash_formule` | `hash_formula` |  | fonction |  |
| `hash_originaux` | `original_hashes` |  | variable |  |
| `hash_vus` | `seen_hashes` |  | variable |  |
| `hashs` | `hashes` |  | variable |  |
| `haut` | `high` |  | variable | fusion : accord avec haute |
| `haute` | `high` |  | variable | fusion : accord avec haut |
| `headless` | `headless` |  | espace de noms |  |
| `heure` | `time_of_day` |  | variable |  |
| `Hh` | `Hh` |  | type |  |
| `hist` | `history` |  | variable |  |
| `Hiver` | `Winter` |  | valeur |  |
| `hiver` | `winter` |  | variable |  |
| `horizontal` | `horizontal` |  | fonction |  |
| `horloge_fine` | `fine_clock` |  | variable |  |
| `hors_appelant` | `outside_caller` |  | variable |  |
| `hors_bornes` | `out_of_range` |  | variable |  |
| `hors_de_leur_place` | `out_of_place` |  | variable |  |
| `hors_monde_` | `outside_count_` |  | variable |  |
| `HorsBornes` | `OutOfRange` |  | valeur |  |
| `huit` | `eight` |  | variable |  |
| `huit_threads_` | `eight_threads_` |  | variable |  |
| `i` | `i` |  | variable |  |
| `ici` | `here` |  | variable |  |
| `id` | `id` |  | variable |  |
| `identifiants` | `ids` |  | variable |  |
| `identifiants_de` | `ids_of` |  | fonction |  |
| `identiques` | `identical` |  | variable |  |
| `IdEntite` | `EntityId` |  | type |  |
| `ignore` | `ignored` |  | variable |  |
| `illisible` | `unreadable` |  | variable |  |
| `imbriquee` | `nested_loops` |  | fonction |  |
| `immense` | `huge` |  | variable |  |
| `impact` | `hit` |  | variable |  |
| `impacts` | `hits` |  | variable |  |
| `incomplete` | `finding_count` |  | variable |  |
| `inconnu` | `unknown` |  | variable |  |
| `inconnu_du_compilateur` | `hide_from_compiler` |  | fonction |  |
| `Inconnue` | `Unknown` |  | valeur |  |
| `increment` | `increment` |  | variable |  |
| `increment_0` | `increment_0` |  | variable |  |
| `increment_1` | `increment_1` |  | variable |  |
| `Index` | `SpatialIndex` |  | type |  |
| `index` | `spatial_index` |  | variable |  |
| `index_` | `spatial_index_` |  | variable |  |
| `index_vide` | `empty_index` |  | fonction |  |
| `indexer` | `rebuild_index` |  | fonction |  |
| `indice` | `index` |  | variable | fusion : même sens que rang |
| `indices_` | `indices_` |  | variable |  |
| `inf` | `has_less` |  | variable |  |
| `inferieur` | `less_than` |  | type, variable |  |
| `infini` | `infinity` |  | variable |  |
| `infini_f` | `infinity_f` |  | variable |  |
| `infini_positif` | `positive_infinity` |  | variable |  |
| `inhabituel` | `unusual` |  | variable |  |
| `Inscription` | `Registration` |  | type |  |
| `inscription` | `registration` |  | fonction, variable |  |
| `inscription_` | `registration_` |  | variable |  |
| `inscrire` | `register_system` |  | variable |  |
| `Inscrit` | `Registered` |  | type |  |
| `inscrit` | `registered_system` |  | variable |  |
| `inscrit_avant` | `registered_before` |  | variable |  |
| `inscrits` | `registered_systems` |  | variable |  |
| `insister` | `retry` |  | fonction |  |
| `Instant` | `Instant` |  | type |  |
| `instant` | `instant` |  | variable |  |
| `instants_` | `instants_` |  | variable |  |
| `Intentions` | `Intentions` |  | type |  |
| `intentions` | `intentions` |  | variable |  |
| `interdire_les_fenetres_d_erreur` | `disable_error_dialogs` |  | fonction |  |
| `Interne` | `Impl` |  | type |  |
| `interne` | `impl` |  | variable |  |
| `interne_` | `impl_` |  | variable |  |
| `internes` | `inner` |  | variable |  |
| `internes_faits` | `inner_done` |  | variable |  |
| `interroger` | `query_into` |  | variable |  |
| `intrus` | `intruder` |  | variable |  |
| `Inventaire` | `Inventory` |  | type |  |
| `inventaire` | `inventory` |  | variable |  |
| `inventorier` | `take_inventory` |  | fonction |  |
| `inversions_sans_effet` | `swaps_without_effect` |  | fonction |  |
| `isoles` | `isolated` |  | variable |  |
| `Issue` | `Outcome` |  | type |  |
| `issue` | `outcome` |  | variable |  |
| `ix` | `ix` |  | variable |  |
| `iy` | `iy` |  | variable |  |
| `j` | `j` |  | variable |  |
| `jamais` | `never` |  | variable |  |
| `jamais_inscrit` | `never_registered` |  | variable |  |
| `jeu` | `seed_set` |  | variable |  |
| `jeux` | `seeds_directory` |  | variable |  |
| `JOINDRE` | `JOIN` |  | valeur |  |
| `joindre` | `join` |  | fonction |  |
| `Joule` | `Joule` |  | type |  |
| `joules` | `joules` |  | variable |  |
| `jour` | `day` |  | variable |  |
| `jour_de_l_annee` | `day_of_year` |  | variable |  |
| `jour_max` | `max_day` |  | variable |  |
| `jour_reel` | `real_day` |  | variable |  |
| `journal` | `journal` |  | fonction, variable |  |
| `journal_` | `journal_` |  | variable |  |
| `journal_de` | `journal_of` |  | fonction |  |
| `journal_de_la_table_j` | `table_j_journal` |  | variable |  |
| `jours` | `days` |  | variable |  |
| `jours_par_an` | `days_per_year` |  | fonction |  |
| `jours_par_an_` | `days_per_year_` |  | variable |  |
| `jours_par_saison` | `days_per_season` |  | variable |  |
| `jours_reels_par_an` | `real_days_per_year` |  | variable |  |
| `jthread` | `jthread` |  | type, fonction |  |
| `juger` | `evaluate` |  | fonction |  |
| `juger_a` | `evaluate_at` |  | variable |  |
| `juger_la_derniere` | `evaluate_last` |  | fonction |  |
| `Jumeaux` | `Twins` |  | type |  |
| `jumeaux` | `twins` |  | variable |  |
| `jumelle` | `twin` |  | variable |  |
| `juste` | `is_correct` |  | variable |  |
| `juste` | `valid_setup` | `libs/world/tests/test_setup.cpp` | variable |  |
| `juste_apres` | `just_after` |  | fonction |  |
| `juste_au_dela_du_seuil` | `just_past_threshold` |  | fonction |  |
| `juste_au_dessus` | `just_above` |  | fonction |  |
| `juste_au_dessus_de_zero` | `just_above_zero` |  | variable |  |
| `juste_sous` | `just_below` |  | fonction |  |
| `juste_sous_zero` | `just_below_zero` |  | variable |  |
| `juste_trop` | `just_too_many` |  | variable |  |
| `justes` | `correct_count` |  | variable |  |
| `K` | `K` |  | type |  |
| `k` | `k` |  | variable |  |
| `k_plus_proches` | `k_nearest` |  | fonction |  |
| `khi_deux` | `chi_squared` |  | fonction |  |
| `kolmogorov_smirnov` | `kolmogorov_smirnov` |  | fonction |  |
| `KPlusProches` | `KNearest` |  | valeur |  |
| `L` | `L` |  | type, variable |  |
| `l` | `l` |  | variable |  |
| `l_lf` | `l_lf` |  | variable |  |
| `laisser_en_place` | `leave_in_place` |  | fonction |  |
| `lancer` | `run` |  | fonction, variable |  |
| `lancer` | `launch` | `libs/command/tests/test_dates.cpp` | fonction, variable |  |
| `lancer_a` | `launch_at` |  | variable |  |
| `lancer_ensemble` | `run_together` |  | variable |  |
| `lancer_vers` | `run_into` |  | fonction |  |
| `largeur` | `width` |  | variable |  |
| `largeurs` | `widths` |  | variable |  |
| `le_plus_petit` | `smallest_value` |  | variable |  |
| `le_sien` | `own_directory` |  | variable |  |
| `lec` | `read_clock` |  | variable |  |
| `Lecteur` | `Reader` |  | type |  |
| `lecteur` | `reader` |  | variable |  |
| `Lecture` | `Read` |  | type |  |
| `lecture` | `read_lines` |  | variable |  |
| `lecture` | `read_error` | `apps/headless/src/result_directory.cpp` | variable |  |
| `lent` | `slow` |  | variable | fusion : accord avec lente |
| `lente` | `slow` |  | variable | fusion : accord avec lent |
| `les_deux_formes` | `both_topologies` |  | variable | fusion : même sens que deux_topologies |
| `lettre` | `letter` |  | variable |  |
| `lettre` | `is_letter` | `libs/scenario/src/section.cpp` | variable | fusion : même sens que est_lettre |
| `leurs_fichiers` | `their_files` |  | variable |  |
| `leve` | `threw` |  | variable |  |
| `Levee` | `Thrown` |  | type |  |
| `levee` | `thrown` |  | variable |  |
| `levee_par` | `thrown_by` |  | fonction |  |
| `lever` | `throw_error` |  | variable |  |
| `Lf` | `Lf` |  | type |  |
| `lf_l` | `lf_l` |  | variable |  |
| `lf_lf` | `lf_lf` |  | variable |  |
| `liberer` | `release` |  | fonction |  |
| `lien` | `link` |  | variable |  |
| `lieu` | `where` |  | variable | fusion : même sens que ou |
| `Ligne` | `Row` |  | type |  |
| `ligne` | `line` |  | variable |  |
| `ligne` | `row` | `apps/headless/tests/test_outputs.cpp` | variable |  |
| `ligne` | `row` | `libs/command/tests/test_dates.cpp` | variable |  |
| `ligne` | `row` | `libs/core/tests/` | variable |  |
| `ligne` | `row` | `libs/metrics/tests/test_export.cpp` | variable |  |
| `ligne` | `row` | `libs/metrics/tests/test_series.cpp` | variable |  |
| `ligne` | `row` | `libs/scenario/tests/test_evaluation.cpp` | variable |  |
| `ligne` | `row` | `libs/sched/tests/test_chunks.cpp` | variable |  |
| `ligne` | `row` | `libs/sched/tests/test_scheduler.cpp` | variable |  |
| `ligne` | `row` | `libs/spatial/src/spatial_index.cpp` | variable |  |
| `ligne` | `row` | `libs/spatial/tests/test_space.cpp` | variable |  |
| `ligne` | `row` | `libs/world/tests/test_exchange.cpp` | variable |  |
| `ligne` | `row` | `libs/world/tests/test_movement.cpp` | variable |  |
| `ligne_` | `line_` |  | variable |  |
| `ligne_autour` | `line_around` |  | fonction |  |
| `ligne_de` | `line_starting_with` |  | variable |  |
| `ligne_de_l_en_tete` | `header_line` |  | variable |  |
| `LigneD` | `RowD` |  | type |  |
| `LigneDate` | `DateRow` |  | type |  |
| `LigneJ` | `RowJ` |  | type |  |
| `LigneM` | `RowM` |  | type |  |
| `LigneQ` | `RowQ` |  | type |  |
| `Lignes` | `Lines` |  | type |  |
| `lignes` | `lines` |  | variable |  |
| `lignes` | `rows` | `libs/spatial/src/spatial_index.cpp` | variable |  |
| `lignes_` | `rows_` |  | variable |  |
| `lignes_de` | `lines_of` |  | fonction |  |
| `limite` | `limit` |  | variable |  |
| `limite` | `deadline` | `apps/headless/src/files.cpp` | variable | fusion : même sens que echeance |
| `LimiteDeTaille` | `FileSizeLimit` |  | type |  |
| `Limites` | `Limits` |  | type |  |
| `lire` | `read` |  | fonction, variable | fusion : même sens que lus |
| `lire_ajout` | `read_addition` |  | fonction |  |
| `lire_arguments` | `parse_arguments` |  | fonction |  |
| `lire_bloc` | `read_block` |  | fonction |  |
| `lire_commande` | `read_command` |  | fonction |  |
| `lire_critere` | `read_criterion` |  | fonction |  |
| `lire_criteres` | `read_criteria` |  | fonction |  |
| `lire_date` | `read_time` |  | fonction |  |
| `lire_depart` | `read_setup` |  | fonction |  |
| `lire_en_tete` | `read_header` |  | fonction |  |
| `lire_espace` | `read_space` |  | fonction |  |
| `lire_evenements` | `read_events` |  | fonction |  |
| `lire_graines` | `read_seeds` |  | fonction |  |
| `lire_jeu` | `read_seed_set` |  | fonction |  |
| `lire_liste` | `read_list` |  | fonction |  |
| `lire_modification` | `read_parameter_change` |  | fonction |  |
| `lire_monde` | `read_world` |  | fonction |  |
| `lire_octets` | `read_bytes` |  | fonction |  |
| `lire_periode` | `read_period` |  | fonction |  |
| `lire_population` | `read_population` |  | fonction |  |
| `lire_position` | `read_position` |  | fonction |  |
| `lire_racine` | `read_root` |  | fonction |  |
| `lire_retrait` | `read_removal` |  | fonction |  |
| `lire_scenario` | `read_scenario` |  | fonction |  |
| `lire_threads` | `read_threads` |  | fonction |  |
| `lisible` | `readable` |  | fonction |  |
| `Liste` | `List` |  | type |  |
| `liste` | `list` |  | variable |  |
| `liste_` | `list_` |  | variable |  |
| `LitUnVoisin` | `ReadsNeighbor` |  | valeur |  |
| `load` | `load` |  | fonction |  |
| `LocaleGlobale` | `GlobalLocale` |  | type |  |
| `lock` | `lock` |  | fonction | fusion : même sens que verrou |
| `Logique` | `Logic` |  | valeur |  |
| `longue` | `long_series` |  | variable |  |
| `Longueur` | `Length` |  | type |  |
| `longueur` | `length` |  | variable |  |
| `longueur_max` | `max_length` |  | variable |  |
| `longueur_max_nom` | `max_name_length` |  | variable |  |
| `Lot` | `Chunk` |  | type |  |
| `lot` | `chunk` |  | fonction, variable |  |
| `lot_de_l_appelant` | `caller_chunk` |  | variable |  |
| `lot_fautif` | `faulty_chunk` |  | variable |  |
| `lots` | `chunks` |  | variable |  |
| `lots_` | `chunks_` |  | variable |  |
| `lots_attendus` | `expected_chunks` |  | variable |  |
| `lots_conformes` | `matching_chunks` |  | variable |  |
| `lots_de_reference` | `reference_chunk_size` |  | variable |  |
| `lots_de_resoudre` | `resolve_chunks` |  | variable |  |
| `lots_essayes` | `tried_chunks` |  | variable |  |
| `lots_externes` | `outer_chunks` |  | variable |  |
| `lots_faits` | `chunks_done` |  | variable |  |
| `lots_internes` | `inner_chunks` |  | variable |  |
| `lots_max` | `max_chunks` |  | variable |  |
| `lu` | `parsed` |  | variable | fusion : accord avec lue |
| `lu` | `read_value` | `sandbox/` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `lu_par_e` | `read_by_e` |  | variable |  |
| `lue` | `parsed` |  | variable | fusion : accord avec lu |
| `lues` | `parsed_values` |  | variable |  |
| `lus` | `read` |  | variable | fusion : même sens que lire |
| `lus` | `actual_bytes` | `libs/metrics/tests/metrics_helpers.hpp` | variable |  |
| `lx` | `lx` |  | variable |  |
| `ly` | `ly` |  | variable |  |
| `M` | `M` |  | variable |  |
| `m` | `m` |  | variable |  |
| `m1` | `m1` |  | variable |  |
| `m2` | `m2` |  | variable |  |
| `magie` | `magic` |  | variable |  |
| `maille` | `grid_spacing` |  | variable |  |
| `main` | `main` |  | fonction |  |
| `maintenant` | `now` |  | fonction, variable |  |
| `maintenant_` | `now_` |  | variable |  |
| `maintenant_du_pas` | `step_instant` |  | variable |  |
| `mal` | `fail` |  | fonction | fusion : même sens que echec |
| `mantisse` | `mantissa` |  | variable |  |
| `marge` | `margin` |  | fonction |  |
| `masque` | `mask` |  | variable |  |
| `max_etats` | `max_states` |  | variable |  |
| `maximal` | `max_stream` |  | variable |  |
| `maximum` | `maximum` |  | variable |  |
| `MAXT` | `MAX_THREADS` |  | variable |  |
| `melange` | `mix` |  | fonction | fusion : déjà anglais : mix |
| `melange_formule` | `mix_formula` |  | fonction |  |
| `melanger` | `shuffle` |  | fonction |  |
| `meme_type` | `same_type` |  | variable |  |
| `memes_bits` | `same_bits` |  | fonction |  |
| `message` | `message` |  | variable |  |
| `message_d_essai` | `test_error_message` |  | fonction |  |
| `message_du_refus` | `rejection_message` |  | fonction |  |
| `messages` | `messages` |  | variable |  |
| `Mesure` | `Sample` |  | type |  |
| `mesure` | `sample` |  | variable |  |
| `mesure` | `measurement` | `libs/world/src/particles.cpp` | variable |  |
| `mesuree` | `recorded` |  | variable |  |
| `mesurer` | `record` |  | fonction, variable |  |
| `mesurer` | `measure` | `libs/core/tests/test_random_statistics.cpp` | fonction, variable |  |
| `mesurer_a_travers` | `measure_across` |  | fonction |  |
| `mesurer_jusqu_a` | `record_until` |  | variable |  |
| `Mesures` | `Records` |  | type |  |
| `mesures` | `samples` |  | variable |  |
| `mesures` | `records` | `libs/metrics/src/export.cpp` | variable |  |
| `mesures_de` | `samples_of` |  | fonction |  |
| `mesures_table_f` | `table_f_samples` |  | variable |  |
| `Metre` | `Meter` |  | type |  |
| `metres` | `meters` |  | variable |  |
| `metres_par_cellule` | `meters_per_cell` |  | variable |  |
| `metrics` | `metrics` |  | espace de noms |  |
| `metrique` | `metric` |  | variable |  |
| `microsecondes` | `microseconds` |  | fonction, variable |  |
| `microsecondes_` | `microseconds_` |  | variable |  |
| `microsecondes_max` | `max_microseconds` |  | variable |  |
| `microsecondes_par_jour` | `microseconds_per_day` |  | variable |  |
| `microsecondes_par_seconde` | `microseconds_per_second` |  | variable |  |
| `milieu` | `middle` |  | variable |  |
| `mille_lots` | `thousand_chunks` |  | variable |  |
| `MilleLots` | `ThousandChunks` |  | type |  |
| `million` | `million` |  | variable |  |
| `minimum` | `minimum` |  | variable |  |
| `minuit` | `midnight` |  | variable |  |
| `minuscule` | `tiny` |  | variable |  |
| `Miroir` | `Mirror` |  | type |  |
| `mix` | `mix` |  | fonction | fusion : même sens que melange |
| `modele` | `model` |  | espace de noms |  |
| `Modification` | `Change` |  | type |  |
| `modification` | `change` |  | variable | fusion : même sens que changement, changer, reglage |
| `modifiees` | `modified` |  | variable |  |
| `modifier` | `modify` |  | fonction, variable |  |
| `ModifierParametre` | `SetParameter` |  | type |  |
| `moi` | `self` |  | fonction |  |
| `moins` | `has_minus` |  | variable |  |
| `moins_egal` | `has_minus_equal` |  | variable |  |
| `moins_un` | `minus_one` |  | variable |  |
| `moitie` | `half` |  | variable |  |
| `moment` | `when` |  | fonction, variable |  |
| `Moments` | `Moments` |  | type |  |
| `moments` | `moments` |  | variable |  |
| `Monde` | `World` |  | type |  |
| `monde` | `world` |  | fonction, variable | fusion : déjà anglais : world |
| `monde_` | `world_` |  | variable |  |
| `monde_carre` | `square_world` |  | fonction |  |
| `monde_construit` | `world_builds` |  | fonction |  |
| `monde_de_dix_joules` | `ten_joule_setup` |  | fonction |  |
| `monde_de_la_table` | `table_world` |  | variable |  |
| `monde_des_regards` | `ray_world` |  | fonction |  |
| `monde_temoin` | `world_witness` |  | variable |  |
| `monde_vide` | `empty_world` |  | fonction |  |
| `MondeEnPas` | `GridWorld` |  | type |  |
| `MondeNaif` | `NaiveWorld` |  | type |  |
| `MondeParticules` | `ParticleWorld` |  | type |  |
| `MondeTire` | `DrawnWorld` |  | type |  |
| `morceau` | `piece` |  | variable |  |
| `morceaux` | `pieces` |  | variable |  |
| `MORT` | `DEAD` |  | valeur |  |
| `mot` | `word` |  | fonction, variable |  |
| `mot_de_rang` | `word_at` |  | fonction |  |
| `mot_double` | `double_word` |  | variable |  |
| `mot_formule` | `word_formula` |  | fonction |  |
| `mot_signe` | `signed_word` |  | fonction |  |
| `Mots` | `Words` |  | type |  |
| `mots` | `words` |  | variable |  |
| `mots_de_base` | `base_words` |  | variable |  |
| `mots_du_dernier_bloc` | `last_block_words` |  | variable |  |
| `mots_formule` | `words_formula` |  | fonction |  |
| `mots_par_bloc` | `words_per_block` |  | variable |  |
| `Mouvement` | `Movement` |  | valeur |  |
| `mouvement` | `movement` |  | variable |  |
| `moyen` | `medium` |  | variable | fusion : même sens que moyenne |
| `moyenne` | `mean` |  | fonction, variable |  |
| `moyenne` | `medium` | `libs/sched/bench/bench_scheduler.cpp` | fonction, variable | fusion : même sens que moyen |
| `moyenne_` | `mean_` |  | variable |  |
| `moyenne_des_mots` | `word_mean` |  | fonction |  |
| `moyenne_max` | `max_mean` |  | variable |  |
| `moyenne_poisson_max` | `max_poisson_mean` |  | variable |  |
| `moyennes_encadrees` | `means_within_bounds` |  | fonction |  |
| `multiplicateur_0` | `multiplier_0` |  | variable |  |
| `multiplicateur_1` | `multiplier_1` |  | variable |  |
| `multiplication` | `multiplication` |  | variable |  |
| `multiplication_composee` | `compound_multiplication` |  | type |  |
| `Murs` | `Walls` |  | valeur |  |
| `murs` | `walls` |  | variable |  |
| `murs_100` | `walls_100` |  | fonction |  |
| `mutex` | `mutex` |  | type |  |
| `mutex_` | `mutex_` |  | variable | fusion : même sens que verrou_ |
| `N` | `N` |  | type, variable |  |
| `n` | `n` |  | variable |  |
| `n_max` | `max_n` |  | variable |  |
| `n_min` | `min_n` |  | variable |  |
| `na` | `na` |  | variable |  |
| `Naissance` | `Birth` |  | type |  |
| `naissance` | `birth` |  | variable |  |
| `naissances` | `births` |  | variable |  |
| `naissances_` | `births_` |  | variable |  |
| `naissances_naives` | `naive_births` |  | fonction |  |
| `naissances_par_lots` | `births_by_chunks` |  | fonction |  |
| `nan_negatif` | `negative_nan` |  | fonction, variable |  |
| `nan_positif` | `positive_nan` |  | variable |  |
| `nb` | `nb` |  | variable |  |
| `nb_champs` | `field_count` |  | variable | fusion : même sens que nombre_de_champs |
| `nb_executions` | `execution_count` |  | variable |  |
| `nb_graines` | `seed_count` |  | variable | fusion : même sens que nombre_de_graines |
| `nb_refus` | `rejection_count` |  | variable | fusion : même sens que nombre_de_refus |
| `nb_series` | `series_count` |  | variable |  |
| `nb_threads` | `thread_count` |  | variable | fusion : même sens que nombre_de_threads, nombre_threads |
| `nb_threads_max` | `max_thread_count` |  | variable |  |
| `NBL` | `LOOP_COUNT` |  | macro |  |
| `NBW` | `WORKER_COUNT` |  | macro |  |
| `nc1_energie_plus_longueur` | `nc1_energy_plus_length` |  | fonction |  |
| `nc2_neuronale_plus_ecologique` | `nc2_neural_plus_ecological` |  | fonction |  |
| `nc3_puissance_fois_duree_neuronale` | `nc3_power_times_neural_duration` |  | fonction |  |
| `nc4_ecologique_depuis_neuronale` | `nc4_ecological_from_neural` |  | fonction |  |
| `nc5_energie_depuis_nombre` | `nc5_energy_from_number` |  | fonction |  |
| `nc6_nombre_depuis_energie` | `nc6_number_from_energy` |  | fonction |  |
| `negatif` | `negative` |  | variable | fusion : déjà anglais : negative |
| `negative` | `negative` |  | variable | fusion : même sens que negatif |
| `neuf` | `fresh` |  | fonction | fusion : même sens que nouveau |
| `neuf_` | `fresh_` |  | variable |  |
| `neuronale` | `neural` |  | variable |  |
| `neuves` | `fresh_runs` |  | variable |  |
| `nom` | `name` |  | fonction, variable |  |
| `nom_ascii` | `ascii_name` |  | fonction |  |
| `nom_de` | `name_of` |  | fonction |  |
| `nom_de_fichier` | `file_name` |  | fonction | fusion : même sens que nom_du_fichier |
| `nom_de_graine` | `is_seed_name` |  | fonction |  |
| `nom_de_mesures` | `is_csv_name` |  | fonction |  |
| `nom_du_fichier` | `file_name` |  | fonction | fusion : même sens que nom_de_fichier |
| `nom_long` | `long_name` |  | variable |  |
| `Nombre` | `Number` |  | type |  |
| `nombre` | `count` |  | fonction, variable |  |
| `nombre` | `number` | `apps/headless/src/command_line.cpp` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `apps/headless/src/formatting.` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `apps/headless/src/verdict.cpp` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `libs/core/include/alife/core/calendar.hpp` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `libs/core/include/alife/core/quantity.hpp` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `libs/core/tests/test_calendar.cpp` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `libs/core/tests/test_hashing.cpp` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `libs/core/tests/test_helpers.hpp` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `libs/metrics/src/export.cpp` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `libs/metrics/tests/metrics_helpers.hpp` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `libs/scenario/src/section.` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `libs/sched/tests/test_sums.cpp` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `libs/spatial/tests/test_spatial_index.cpp` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `libs/world/tests/world_helpers.hpp` | fonction, variable | fusion : même sens que numero |
| `nombre` | `number` | `libs/command/tests/command_helpers.hpp` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `nombre` | `number` | `libs/metrics/tests/test_export.cpp` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `nombre` | `number` | `libs/metrics/tests/test_read_back.cpp` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `nombre` | `number` | `libs/scenario/tests/scenario_helpers.hpp` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `nombre` | `number` | `libs/scenario/tests/test_bounds.cpp` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `nombre` | `number` | `libs/spatial/tests/spatial_helpers.hpp` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `.nombre` | `count` | `libs/metrics/src/export.cpp` | fonction, variable |  |
| `.nombre` | `count` | `libs/metrics/tests/metrics_helpers.hpp` | fonction, variable |  |
| `.nombre` | `count` | `libs/world/tests/world_helpers.hpp` | fonction, variable |  |
| `nombre_` | `count_` |  | variable |  |
| `nombre_d_avancements` | `advance_count` |  | variable |  |
| `nombre_dans` | `number_in` |  | fonction |  |
| `nombre_de_champs` | `field_count` |  | variable | fusion : même sens que nb_champs |
| `nombre_de_cles` | `key_count` |  | variable |  |
| `nombre_de_differences` | `difference_count` |  | fonction |  |
| `nombre_de_facteurs` | `factor_count` |  | variable |  |
| `nombre_de_graines` | `seed_count` |  | variable | fusion : même sens que nb_graines |
| `nombre_de_lignes` | `line_count` |  | fonction |  |
| `nombre_de_pas` | `step_count` |  | variable |  |
| `nombre_de_refus` | `rejection_count` |  | fonction | fusion : même sens que nb_refus |
| `nombre_de_sortes` | `kind_count` |  | variable |  |
| `nombre_de_threads` | `thread_count` |  | variable | fusion : même sens que nb_threads, nombre_threads |
| `nombre_elements` | `element_count` |  | variable |  |
| `nombre_elements_` | `element_count_` |  | variable |  |
| `nombre_entites` | `entity_count` |  | variable |  |
| `nombre_fini` | `finite_number` |  | variable |  |
| `nombre_interne` | `inner_number` |  | fonction |  |
| `nombre_lots` | `chunk_count` |  | fonction, variable |  |
| `nombre_lots_` | `chunk_count_` |  | variable |  |
| `nombre_par` | `number_by` |  | variable |  |
| `nombre_particules` | `particle_count` |  | variable |  |
| `nombre_particules_` | `particle_count_` |  | variable |  |
| `nombre_sous_pas` | `substep_count` |  | fonction |  |
| `nombre_sous_pas_` | `substep_count_` |  | variable |  |
| `nombre_threads` | `thread_count` |  | variable | fusion : même sens que nb_threads, nombre_de_threads |
| `nombre_voisines_` | `neighbor_counts_` |  | variable |  |
| `nombres` | `numbers` |  | variable |  |
| `nombres_de_threads` | `thread_counts` |  | variable |  |
| `nombres_meles` | `mixed_numbers` |  | fonction |  |
| `nombreux` | `many_events` |  | variable |  |
| `noms` | `names` |  | variable |  |
| `noms_cites` | `cited_names` |  | variable |  |
| `noms_des_series` | `series_names` |  | variable |  |
| `noms_des_types` | `event_names` |  | variable |  |
| `noms_refuses` | `rejected_names` |  | variable |  |
| `non_compilation` | `non_compilation` |  | espace de noms |  |
| `non_pris` | `uncaught` |  | variable |  |
| `normale` | `normal` |  | fonction, variable |  |
| `normalise` | `normalized` |  | fonction |  |
| `normalise_formule` | `normalized_formula` |  | fonction |  |
| `normaliser_direction` | `normalize_direction` |  | fonction |  |
| `norme` | `norm` |  | fonction |  |
| `norme_carree` | `squared_norm` |  | fonction |  |
| `norme_u` | `u_norm` |  | variable |  |
| `note_sur_les_dates` | `times_note` |  | fonction |  |
| `noter` | `append` |  | fonction, variable |  |
| `noter` | `store` | `apps/headless/src/arguments.cpp` | fonction, variable |  |
| `noter` | `add_file` | `apps/headless/src/campaign.cpp` | fonction, variable |  |
| `noter` | `add_error` | `libs/scenario/src/` | fonction, variable |  |
| `noter` | `log_call` | `libs/sched/tests/test_scheduler.cpp` | fonction, variable |  |
| `noter_ajout` | `log_addition` |  | fonction |  |
| `noter_e` | `note_write` |  | fonction |  |
| `noter_l` | `note_read` |  | fonction |  |
| `noter_refus` | `note_failure` |  | fonction |  |
| `noter_retrait` | `log_removal` |  | fonction |  |
| `noter_valeur` | `add_value_error` |  | fonction |  |
| `notes` | `logged` |  | variable |  |
| `NOTIF_ARRET` | `NOTIFY_STOP` |  | valeur |  |
| `notif_f` | `notif_f` |  | variable |  |
| `NOTIFIER` | `NOTIFY` |  | valeur |  |
| `notify_all` | `notify_all` |  | fonction |  |
| `notify_one` | `notify_one` |  | fonction |  |
| `nouveau` | `fresh` |  | variable | fusion : même sens que neuf |
| `nouveau` | `new_system` | `libs/sched/src/scheduler.cpp` | variable |  |
| `nouvelle` | `incoming` |  | variable |  |
| `nouvelle` | `new_registration` | `libs/sched/src/scheduler.cpp` | variable |  |
| `nul` | `zero_stream` |  | variable |  |
| `nul2` | `zero2` |  | variable |  |
| `nul3` | `zero3` |  | variable |  |
| `nulle` | `zero` |  | variable | fusion : déjà anglais : zero |
| `nuls` | `zero_count` |  | variable |  |
| `numero` | `number` |  | fonction, variable | fusion : même sens que nombre |
| `numero_` | `number_` |  | variable |  |
| `numero_du_pas` | `step_number` |  | variable | fusion : même sens que numero_pas |
| `numero_max` | `max_number` |  | variable |  |
| `numero_pas` | `step_number` |  | fonction | fusion : même sens que numero_du_pas |
| `numero_pas_valide` | `step_number_valid` |  | type |  |
| `numero_permis` | `allowed_number` |  | variable |  |
| `NumeroPas` | `StepNumber` |  | type |  |
| `nx` | `nx` |  | variable |  |
| `ny` | `ny` |  | variable |  |
| `o` | `o` |  | variable |  |
| `O_FAIRE` | `O_RUN` |  | valeur |  |
| `O_PRENDRE` | `O_TAKE` |  | valeur |  |
| `ob` | `ob` |  | variable |  |
| `Objet` | `Object` |  | type |  |
| `objet_deja_inscrit` | `object_already_registered` |  | variable |  |
| `objets` | `objects` |  | variable |  |
| `objets_vivants` | `live_objects` |  | variable |  |
| `obligatoire` | `is_required` |  | variable |  |
| `Observateur` | `Observer` |  | type |  |
| `observateur` | `observer` |  | variable |  |
| `observer` | `observe` |  | fonction |  |
| `Obstacle` | `Obstacle` |  | type |  |
| `obstacle` | `obstacle` |  | variable |  |
| `obstacles` | `obstacles` |  | variable |  |
| `obtenu` | `actual` |  | variable | fusion : accord avec obtenue |
| `obtenue` | `actual` |  | variable | fusion : accord avec obtenu |
| `obtenues` | `actual_values` |  | variable | fusion : accord avec obtenus |
| `obtenus` | `actual_values` |  | variable | fusion : accord avec obtenues |
| `octet` | `byte` |  | variable |  |
| `octet_interdit` | `forbidden_byte` |  | fonction |  |
| `octets` | `bytes` |  | variable |  |
| `oeil` | `eye` |  | variable |  |
| `olot` | `ochunk` |  | variable |  |
| `op` | `op` |  | variable |  |
| `Operation` | `Operation` |  | type |  |
| `operation` | `operation` |  | variable |  |
| `operations` | `operations` |  | variable |  |
| `oppose` | `opposite` |  | type, variable |  |
| `opt` | `options` |  | variable |  |
| `option` | `option` |  | variable |  |
| `ordinaire` | `plain` |  | variable |  |
| `Ordonnanceur` | `Scheduler` |  | type |  |
| `ordonnanceur` | `scheduler` |  | fonction, variable |  |
| `ordonnanceur_` | `scheduler_` |  | variable |  |
| `original` | `original` |  | variable | fusion : accord avec originale |
| `originale` | `original` |  | variable | fusion : accord avec original |
| `origine` | `origin` |  | variable |  |
| `ou` | `where` |  | variable | fusion : même sens que lieu |
| `ou_est_l_ancien` | `old_location` |  | variable |  |
| `oublier` | `forget` |  | fonction |  |
| `ouest` | `west` |  | variable |  |
| `ouvriers` | `workers` |  | variable |  |
| `OUVRIR` | `OPEN` |  | valeur |  |
| `ouvrir` | `open` |  | fonction |  |
| `ouvrir` | `open_stream` | `libs/core/tests/` | fonction |  |
| `ouvrir_de` | `open_from` |  | variable |  |
| `P` | `P` |  | type |  |
| `p` | `p` |  | variable |  |
| `PA` | `PA` |  | type |  |
| `pa` | `pa` |  | variable |  |
| `page_d_avant_` | `previous_code_page_` |  | variable |  |
| `Paire` | `Pair` |  | type |  |
| `paire` | `pair` |  | fonction, variable |  |
| `paires` | `pairs` |  | variable |  |
| `palier` | `is_stage` |  | variable |  |
| `par_date` | `by_time` |  | variable |  |
| `par_defaut` | `by_default` |  | variable |  |
| `par_etapes` | `stepwise` |  | variable |  |
| `par_l_espace` | `through_space` |  | variable |  |
| `par_le_monde` | `by_world` |  | variable |  |
| `par_nom` | `by_name` |  | variable |  |
| `par_nombre` | `by_number` |  | variable |  |
| `par_seconde` | `per_second` |  | variable |  |
| `Parametre` | `Parameter` |  | type |  |
| `parametre` | `parameter` |  | variable |  |
| `Parametres` | `Parameters` |  | type |  |
| `parametres` | `parameters` |  | fonction, variable |  |
| `paras` | `spurious` |  | variable | fusion : même sens que parasites |
| `parasite_seul` | `only_spurious` |  | variable |  |
| `PARASITES` | `SPURIOUS` |  | macro |  |
| `parasites` | `spurious` |  | variable | fusion : même sens que paras |
| `parasites_max` | `max_spurious` |  | variable |  |
| `parcourir` | `scan` |  | variable |  |
| `parent` | `parent` |  | variable |  |
| `parents` | `parents` |  | variable |  |
| `part` | `fraction` |  | variable | fusion : déjà anglais : fraction |
| `part_echangee` | `exchange_fraction` |  | variable |  |
| `part_exigee` | `required_fraction` |  | fonction |  |
| `Partage` | `Share` |  | type |  |
| `Partage` | `SharedObject` | `sandbox/` | type |  |
| `partage` | `share` |  | variable |  |
| `partages` | `shares` |  | variable |  |
| `PartEchangee` | `ExchangeFraction` |  | valeur |  |
| `Particule` | `Particle` |  | type |  |
| `particule` | `particle` |  | variable |  |
| `ParticuleInconnue` | `UnknownParticle` |  | valeur |  |
| `particules` | `particles` |  | fonction, variable |  |
| `particules_hors_monde_` | `particles_outside_world_` |  | variable |  |
| `particules_par_lot` | `particles_per_chunk` |  | variable |  |
| `Partiel` | `Partial` |  | type |  |
| `partiel` | `partial` |  | fonction, variable |  |
| `partiel_interne` | `inner_partial` |  | fonction |  |
| `PartielDeLot` | `ChunkPartial` |  | type |  |
| `partiels` | `partials` |  | variable |  |
| `Pas` | `Step` |  | type |  |
| `pas` | `step` |  | fonction, variable |  |
| `pas_` | `step_count_` |  | variable |  |
| `pas_apres_` | `steps_after_` |  | variable |  |
| `pas_avant_` | `steps_before_` |  | variable |  |
| `pas_d_echange_` | `exchange_steps_` |  | variable |  |
| `pas_de_mouvement_` | `movement_steps_` |  | variable |  |
| `pas_du_corps` | `body_steps` |  | variable |  |
| `pas_faits` | `steps_done` |  | variable |  |
| `pas_inferieur` | `not_less_than` |  | variable |  |
| `pas_max` | `max_step_number` |  | variable |  |
| `pas_un_nombre` | `quiet_nan` |  | variable |  |
| `pas_un_nombre_f` | `quiet_nan_f` |  | variable |  |
| `passage` | `pass` |  | variable |  |
| `passe` | `past` |  | variable |  |
| `passes` | `visited` |  | variable |  |
| `patience` | `patience` |  | variable |  |
| `pente` | `slope` |  | variable |  |
| `periode` | `period` |  | fonction, variable |  |
| `periode_` | `period_` |  | variable |  |
| `periode_connue` | `period_known` |  | variable |  |
| `periode_des_mesures` | `sampling_period` |  | variable |  |
| `periode_des_sous_pas` | `substep_period` |  | variable |  |
| `periode_du_pas` | `step_period` |  | variable |  |
| `periode_echange` | `exchange_period` |  | variable |  |
| `periode_fine` | `fine_period` |  | fonction, variable |  |
| `periode_fine_` | `fine_period_` |  | variable |  |
| `periode_mouvement` | `movement_period` |  | variable |  |
| `periodes` | `periods` |  | variable |  |
| `permettre_d_ecrire` | `allow_writing` |  | fonction |  |
| `permis` | `is_allowed` |  | variable |  |
| `permis_dans_un_nom` | `allowed_in_name` |  | fonction |  |
| `permis_dans_un_texte` | `allowed_in_text` |  | fonction |  |
| `permise` | `allowed` |  | variable |  |
| `personne` | `nobody` |  | variable |  |
| `petit` | `smaller` |  | variable | fusion : accord avec petite |
| `petit_depart` | `small_setup` |  | fonction |  |
| `petit_pas` | `small_step` |  | variable |  |
| `petite` | `smaller` |  | variable | fusion : accord avec petit |
| `petite` | `too_small` | `libs/spatial/tests/test_spatial_index.cpp` | variable | fusion : même sens que trop_petit |
| `petits_pas` | `small_steps` |  | variable |  |
| `peuple` | `populated` |  | variable |  |
| `peut_etre_ouvert` | `maybe_open` |  | variable |  |
| `Phase` | `Phase` |  | type |  |
| `phase` | `phase` |  | variable |  |
| `phase_` | `phase_` |  | variable |  |
| `phase_du_fautif` | `faulty_phase` |  | fonction |  |
| `Phases` | `Phases` |  | type |  |
| `phases` | `phases` |  | variable |  |
| `phases_` | `phases_` |  | variable |  |
| `philox4x32_10` | `philox4x32_10` |  | fonction |  |
| `pi` | `pi` |  | variable |  |
| `pile` | `stack` |  | variable |  |
| `pile_choix` | `choice_stack` |  | variable |  |
| `pire` | `worst` |  | variable |  |
| `pire_que` | `is_worse` |  | fonction |  |
| `Place` | `Placement` |  | type |  |
| `Place` | `TextSlot` | `libs/metrics/tests/test_declarations.cpp` | type |  |
| `place` | `placement` |  | variable |  |
| `place` | `slot` | `apps/headless/src/arguments.cpp` | variable |  |
| `place` | `slot` | `libs/metrics/tests/test_declarations.cpp` | variable |  |
| `place` | `position` | `libs/sched/src/scheduler.cpp` | variable | fusion : déjà anglais : position |
| `PlacementInitial` | `InitialPlacement` |  | valeur |  |
| `placer` | `place` |  | fonction |  |
| `places` | `placements` |  | variable |  |
| `places` | `slots` | `libs/metrics/tests/test_declarations.cpp` | variable | fusion : même sens que cases |
| `places` | `open_places` | `sandbox/` | variable |  |
| `places_` | `open_places_` |  | variable |  |
| `Plage` | `CellSpan` |  | type |  |
| `plage` | `cell_span` |  | fonction |  |
| `plan` | `plane` |  | variable |  |
| `plein` | `filled` |  | variable |  |
| `pleine` | `full` |  | variable |  |
| `plus` | `has_plus` |  | variable |  |
| `plus_egal` | `has_plus_equal` |  | variable |  |
| `plus_grand` | `largest` |  | variable | fusion : accord avec plus_grande |
| `plus_grande` | `largest` |  | variable | fusion : accord avec plus_grand |
| `plus_grandes` | `max_values` |  | variable |  |
| `plus_personne_` | `all_exited_` |  | variable |  |
| `plus_petit` | `smallest` |  | variable |  |
| `plus_proche` | `nearest` |  | variable |  |
| `plus_tard` | `later` |  | variable |  |
| `PO` | `PO` |  | type |  |
| `po` | `po` |  | variable |  |
| `point` | `point` |  | fonction, variable |  |
| `points` | `points` |  | variable |  |
| `poisson` | `poisson` |  | fonction, variable |  |
| `poisson_du_flux` | `stream_poisson` |  | fonction |  |
| `poisson_formule` | `poisson_formula` |  | fonction |  |
| `ponctuation` | `punctuation` |  | variable |  |
| `PonctuationFrancaise` | `FrenchPunctuation` |  | type |  |
| `Pool` | `Pool` |  | type |  |
| `pool` | `pool` |  | variable |  |
| `pool_` | `pool_` |  | variable |  |
| `Population` | `Population` |  | type |  |
| `population` | `population` |  | variable |  |
| `population_` | `population_` |  | variable |  |
| `population_initiale` | `initial_population` |  | variable |  |
| `porte_ce_nom` | `has_this_name` |  | variable |  |
| `portee` | `range` |  | variable |  |
| `portee_echange` | `exchange_range` |  | variable |  |
| `portee_indexee_` | `indexed_range_` |  | variable |  |
| `portee_max` | `max_range` |  | variable |  |
| `PorteeEchange` | `ExchangeRange` |  | valeur |  |
| `poser` | `put` |  | variable |  |
| `position` | `position` |  | variable | fusion : même sens que place |
| `position_` | `position_` |  | variable |  |
| `PositionHorsDuMonde` | `PositionOutsideWorld` |  | valeur |  |
| `positions` | `positions` |  | variable |  |
| `possibles` | `choices` |  | variable |  |
| `possibles` | `possible` | `libs/core/tests/` | variable |  |
| `pour_chaque` | `for_each` |  | fonction |  |
| `pour_chaque_lot` | `for_each_chunk` |  | fonction |  |
| `pour_chaque_paire` | `for_each_pair` |  | fonction |  |
| `pour_chaque_place` | `for_each_slot` |  | fonction |  |
| `pour_chaque_second` | `for_each_second` |  | fonction |  |
| `pourquoi` | `why` |  | fonction, variable |  |
| `pourquoi_il_reste` | `why_left_over` |  | fonction |  |
| `precedent` | `previous` |  | variable | fusion : accord avec precedente |
| `precedente` | `previous` |  | variable | fusion : accord avec precedent |
| `prefixe_` | `prefix_` |  | variable |  |
| `Premier` | `First` |  | type |  |
| `premier` | `first` |  | variable | fusion : accord avec premiere |
| `premier_bloc` | `first_block` |  | variable |  |
| `premier_ecart` | `first_difference` |  | variable | fusion : même sens que ecart |
| `premier_impact` | `first_hit` |  | fonction |  |
| `premier_refuse` | `first_rejected` |  | variable |  |
| `premiere` | `first` |  | variable | fusion : accord avec premier |
| `premiere_anomalie` | `first_anomaly` |  | variable |  |
| `premiere_graine` | `first_seed` |  | variable |  |
| `premiere_ligne_du_schema` | `schema_header` |  | variable |  |
| `premiere_somme` | `first_sum` |  | variable |  |
| `PremierEcart` | `FirstDifference` |  | type |  |
| `PremierImpact` | `FirstHit` |  | valeur |  |
| `PRENDRE` | `TAKE` |  | valeur |  |
| `prendre` | `take` |  | fonction |  |
| `preparer` | `prepare` |  | fonction |  |
| `preparer_le_dossier` | `prepare_directory` |  | fonction |  |
| `pres` | `nearby` |  | variable |  |
| `Presence` | `Presence` |  | type |  |
| `presence` | `presence` |  | variable |  |
| `presentes` | `present` |  | variable | fusion : accord avec presents |
| `presents` | `present` |  | variable | fusion : accord avec presentes |
| `presents` | `active_workers` | `sandbox/` | variable |  |
| `presents_` | `active_workers_` |  | variable |  |
| `prete` | `ready` |  | variable | fusion : accord avec prets |
| `prets` | `ready` |  | variable | fusion : accord avec prete |
| `Printemps` | `Spring` |  | valeur |  |
| `printemps` | `spring` |  | variable |  |
| `priorite` | `priority` |  | variable |  |
| `priorite_cerveaux` | `brain_priority` |  | variable |  |
| `priorite_corps` | `body_priority` |  | variable |  |
| `pris` | `taken` |  | variable |  |
| `prise` | `intake` |  | variable |  |
| `probabilite` | `probability` |  | variable |  |
| `probabilites` | `probabilities` |  | variable |  |
| `prochain` | `next` |  | variable | fusion : accord avec prochaine ; même sens que suivant, suivante |
| `prochain_` | `next_` |  | variable |  |
| `prochain_debut` | `next_start` |  | fonction |  |
| `prochaine` | `next` |  | variable | fusion : accord avec prochain ; même sens que suivant, suivante |
| `proche_de_zero` | `near_zero` |  | variable |  |
| `proches_de` | `nearest_to` |  | fonction |  |
| `produit` | `product` |  | type, variable |  |
| `produit_0` | `product_0` |  | variable |  |
| `produit_1` | `product_1` |  | variable |  |
| `produit_droite` | `product_right` |  | variable |  |
| `produit_gauche` | `product_left` |  | variable |  |
| `produit_scalaire` | `dot` |  | fonction |  |
| `produit_scalaire_valide` | `dot_valid` |  | type |  |
| `produit_vectoriel` | `cross` |  | fonction |  |
| `produit_vectoriel_valide` | `cross_valid` |  | type |  |
| `prof` | `depth` |  | variable |  |
| `prog` | `program` |  | variable |  |
| `proportion` | `proportion` |  | variable |  |
| `proportion_graines_min` | `min_seed_fraction` |  | variable |  |
| `proportions` | `proportions` |  | variable |  |
| `propriete_exhaustif` | `check_against_exhaustive` |  | fonction |  |
| `provisoire` | `staging` |  | fonction, variable |  |
| `provisoire_` | `staging_` |  | variable |  |
| `publiee` | `published` |  | variable |  |
| `publier` | `publish` |  | fonction |  |
| `publier_ensemble` | `publish_together` |  | fonction |  |
| `publier_malgre` | `publish_despite` |  | fonction |  |
| `Puissance` | `Power` |  | type |  |
| `puissance` | `power` |  | variable |  |
| `puissance_duree` | `power_duration` |  | variable |  |
| `Q` | `Q` |  | type |  |
| `q` | `q` |  | variable |  |
| `Quantite` | `Quantity` |  | type |  |
| `quantite` | `amount` |  | variable |  |
| `quantites` | `amounts` |  | variable |  |
| `quarante_elements` | `forty_elements` |  | fonction |  |
| `quatre` | `four` |  | variable |  |
| `quatre_attendus` | `four_expected` |  | fonction |  |
| `quatre_reponses` | `four_answers` |  | fonction |  |
| `quelconque` | `any_value` |  | variable |  |
| `QuelqueChose` | `Something` |  | valeur |  |
| `qui` | `label` |  | variable |  |
| `quoi` | `what` |  | variable |  |
| `quotient` | `quotient` |  | type, variable |  |
| `r` | `r` |  | variable |  |
| `r1` | `r1` |  | variable |  |
| `r2` | `r2` |  | variable |  |
| `r3` | `r3` |  | variable |  |
| `r4` | `r4` |  | variable |  |
| `raccourci` | `shortcut` |  | variable |  |
| `racine` | `root` |  | fonction, variable |  |
| `racine_` | `root_` |  | variable |  |
| `racine_du_depot` | `repository_root` |  | fonction |  |
| `raison` | `reason` |  | fonction, variable |  |
| `raison_du_refus` | `rejection_reason` |  | variable |  |
| `rang` | `index` |  | fonction, variable | fusion : même sens que indice |
| `rang_` | `index_` |  | variable |  |
| `rang_i` | `index_i` |  | variable |  |
| `rang_j` | `index_j` |  | variable |  |
| `rang_max` | `max_index` |  | variable |  |
| `Rangement` | `SortEntry` |  | type |  |
| `ranger` | `sort_entry` |  | variable |  |
| `rangs` | `indices` |  | variable |  |
| `rangs_melanges` | `shuffled_indices` |  | fonction |  |
| `rapide` | `fast` |  | variable |  |
| `rapport` | `report` |  | variable |  |
| `rapport` | `ratio` | `libs/core/tests/` | variable |  |
| `rayon` | `radius` |  | variable |  |
| `rayon_element` | `element_radius` |  | variable |  |
| `rayon_max` | `max_radius` |  | variable |  |
| `rayon_present_` | `present_radius_` |  | variable |  |
| `rayons` | `ray_count` |  | variable |  |
| `RDV` | `RENDEZVOUS` |  | macro |  |
| `rebondir` | `bounce` |  | fonction |  |
| `receveur` | `recipient` |  | variable |  |
| `Recherche` | `Lookup` |  | type |  |
| `reconstruire` | `rebuild` |  | fonction |  |
| `recu` | `received` |  | variable | fusion : accord avec recue, recues |
| `recue` | `received` |  | variable | fusion : accord avec recu, recues |
| `recues` | `received` |  | variable | fusion : accord avec recu, recue |
| `recus` | `received_counts` |  | variable |  |
| `Reel` | `Real` |  | type |  |
| `reel` | `real` |  | fonction |  |
| `reel_dans` | `real_in` |  | fonction |  |
| `reference` | `reference` |  | fonction, variable |  |
| `reference_` | `reference_` |  | variable |  |
| `Refus` | `Rejection` |  | type |  |
| `refus` | `rejection` |  | variable |  |
| `refus` | `cause` | `apps/headless/src/campaign.cpp` | variable | fusion : déjà anglais : cause |
| `refus` | `cause` | `apps/headless/src/files.cpp` | variable | fusion : déjà anglais : cause |
| `refus` | `rejections` | `apps/headless/tests/test_outputs.cpp` | variable |  |
| `refus` | `rejections` | `libs/scenario/include/alife/scenario/execution.hpp` | variable |  |
| `refus` | `rejections` | `libs/scenario/src/execution.cpp` | variable |  |
| `refus` | `rejections` | `libs/scenario/tests/test_execution.cpp` | variable |  |
| `resultat.refus` | `rejections` |  | variable |  |
| `.refus` | `rejections` | `apps/headless/tests/test_followups.cpp` | variable |  |
| `{.refus` | `rejection` | `apps/headless/tests/test_outputs.cpp` | variable |  |
| `reponse.refus` | `rejection` | `libs/scenario/src/execution.cpp` | variable |  |
| `].refus` | `rejections` | `libs/scenario/tests/test_evaluation.cpp` | variable |  |
| `reponse.refus` | `rejection` | `libs/scenario/tests/test_execution.cpp` | variable |  |
| `refus_` | `rejection_count_` |  | variable |  |
| `refus_a_l_execution` | `rejection_at_runtime` |  | fonction |  |
| `refus_de` | `rejection_from` |  | fonction |  |
| `refus_de` | `rejections_of` | `libs/scenario/src/` | fonction |  |
| `refus_de_la_table_f` | `table_f_rejections` |  | fonction |  |
| `refus_de_la_table_r` | `table_r_rejections` |  | fonction |  |
| `refus_de_retrait` | `removal_rejection` |  | fonction |  |
| `refus_du_systeme` | `os_error_text` |  | fonction |  |
| `refuse` | `rejected` |  | variable | fusion : accord avec refusee, refusees |
| `refuse` | `is_rejected` | `libs/sched/tests/test_errors.cpp` | variable |  |
| `refuse` | `is_rejected` | `libs/spatial/tests/test_spatial_index.cpp` | variable |  |
| `refuse_` | `rejected_` |  | variable |  |
| `refusee` | `rejected` |  | variable | fusion : accord avec refuse, refusees |
| `refusees` | `rejected` |  | variable | fusion : accord avec refuse, refusee |
| `refuser` | `reject` |  | fonction, variable |  |
| `refuser_a_partir_du_lot_cinq` | `reject_from_chunk_five` |  | fonction |  |
| `refuser_argument` | `reject_argument` |  | fonction |  |
| `refuser_element` | `reject_element` |  | fonction |  |
| `refuser_inconnues` | `reject_unknown_keys` |  | fonction |  |
| `refuser_moment` | `reject_timing` |  | fonction |  |
| `refuser_nom` | `reject_name` |  | fonction |  |
| `refuser_numero` | `reject_number` |  | fonction |  |
| `refuser_si_illisible` | `reject_if_unreadable` |  | fonction |  |
| `refuses` | `rejected_values` |  | variable |  |
| `Regard` | `Inspection` |  | type |  |
| `regard` | `inspection` |  | fonction, variable |  |
| `regard` | `ray` | `libs/spatial/tests/test_spatial_index_cases.cpp` | fonction, variable |  |
| `regarder` | `inspect` |  | fonction, variable |  |
| `regarder` | `view_from` | `libs/spatial/src/spatial_index.cpp` | fonction, variable |  |
| `Registre` | `Registry` |  | type |  |
| `registre` | `registry` |  | variable |  |
| `registre_` | `registry_` |  | variable |  |
| `registre_ordinaire` | `plain_registry` |  | variable |  |
| `RegistreEnService` | `RegistryInUse` |  | type |  |
| `registres` | `registries` |  | variable |  |
| `Reglage` | `ParameterSpec` |  | type |  |
| `Reglage` | `Setting` | `libs/sched/tests/` | type |  |
| `reglage` | `change` |  | variable | fusion : même sens que changement, changer, modification |
| `reglage` | `spec` | `libs/scenario/src/particles.cpp` | variable |  |
| `reglage` | `spec` | `libs/scenario/tests/test_bounds.cpp` | variable |  |
| `ReglageLecteur` | `ReaderSetting` |  | type |  |
| `Reglages` | `Settings` |  | type |  |
| `reglages` | `settings` |  | variable |  |
| `reglages` | `parameter_specs` | `libs/scenario/src/particles.cpp` | variable |  |
| `reglages` | `parameter_specs` | `libs/scenario/tests/test_bounds.cpp` | variable |  |
| `reglages_` | `settings_` |  | variable |  |
| `reglages_usuels` | `usual_settings` |  | variable |  |
| `ReglagesIndex` | `SpatialIndexSettings` |  | type |  |
| `regler` | `set_parameter` |  | fonction, variable |  |
| `Releve` | `Snapshot` |  | type |  |
| `releve` | `snapshot` |  | variable |  |
| `Releves` | `Snapshots` |  | type |  |
| `releves` | `snapshots` |  | fonction, variable |  |
| `releves_` | `snapshots_` |  | variable |  |
| `relire` | `read_back` |  | fonction | fusion : même sens que relu |
| `relu` | `read_back` |  | variable | fusion : même sens que relire |
| `remplacante` | `new_line` |  | variable |  |
| `Remplacement` | `Replacement` |  | type |  |
| `remplacement` | `replacement` |  | variable |  |
| `remplacements` | `replacements` |  | variable |  |
| `remplacer` | `replace` |  | variable |  |
| `remplacer_` | `replace_` |  | variable |  |
| `remplie` | `is_satisfied` |  | fonction |  |
| `remplir_table_x` | `fill_table_x` |  | fonction |  |
| `remplis` | `satisfied_count` |  | variable |  |
| `remplit` | `satisfies` |  | fonction |  |
| `rendez_vous` | `rendezvous` |  | fonction |  |
| `rendre` | `yield_to_scheduler` |  | fonction |  |
| `renforts` | `helper_count` |  | fonction, variable |  |
| `renommer` | `rename_with_retry` |  | fonction |  |
| `repartir` | `pack_counter` |  | fonction |  |
| `Repartition` | `Cdf` |  | type |  |
| `repartition` | `cdf` |  | variable |  |
| `repere` | `landmark` |  | variable |  |
| `replie` | `wrapped` |  | variable |  |
| `replier` | `wrap` |  | fonction |  |
| `replier_formule` | `wrap_formula` |  | fonction |  |
| `replier_sur_un_axe` | `wrap_on_axis` |  | fonction |  |
| `repond` | `check_answer` |  | fonction |  |
| `Reponse` | `Response` |  | type |  |
| `reponse` | `response` |  | variable |  |
| `reponse` | `answer` | `libs/scenario/src/section.` | variable |  |
| `reponses` | `answers` |  | variable |  |
| `Repos` | `Idle` |  | valeur |  |
| `reproduction` | `reproduction` |  | variable |  |
| `Requete` | `Query` |  | type |  |
| `requete` | `query` |  | variable |  |
| `requete_usuelle` | `usual_query` |  | variable |  |
| `requetes` | `queries` |  | variable |  |
| `requetes_par_monde` | `queries_per_world` |  | variable |  |
| `reserve` | `reserve` |  | variable |  |
| `reserve_par_windows` | `reserved_by_windows` |  | fonction |  |
| `reserves` | `reserved_names` |  | variable |  |
| `reservoir` | `reservoir` |  | fonction, variable |  |
| `ReservoirInsuffisant` | `InsufficientReservoir` |  | valeur |  |
| `resoudre` | `resolve` |  | fonction, variable |  |
| `restant` | `remaining` |  | variable | fusion : même sens que reste |
| `restaure` | `restored` |  | variable |  |
| `reste` | `remainder` |  | type, variable |  |
| `reste` | `remaining` | `apps/headless/tests/` | type, variable | fusion : même sens que restant |
| `reste` | `modulo` | `libs/core/tests/test_time_type_safety.cpp` | type, variable |  |
| `reste` | `remaining` | `libs/sched/tests/` | type, variable | fusion : même sens que restant |
| `reste_` | `remaining_` |  | variable |  |
| `Resultat` | `Result` |  | type |  |
| `resultat` | `result` |  | fonction, variable |  |
| `resultat_attendu` | `expected_result` |  | fonction |  |
| `resultat_de` | `result_in` |  | fonction |  |
| `resultat_neuf` | `fresh_result` |  | fonction |  |
| `ResultatGraine` | `SeedResult` |  | type |  |
| `resultats` | `results` |  | variable |  |
| `resultats_de` | `results_with` |  | fonction |  |
| `resultats_de_la_table_r` | `table_r_results` |  | fonction |  |
| `resultats_de_la_table_v` | `table_v_results` |  | fonction |  |
| `resume` | `digest` |  | fonction, variable |  |
| `resume` | `console` | `apps/headless/src/command_line.cpp` | variable | R4 de T0.18, repris par T0.19 : suit `console_text` |
| `resumer` | `console_text` |  | fonction |  |
| `retirer` | `remove` |  | fonction, variable |  |
| `RetirerParticule` | `RemoveParticle` |  | type |  |
| `retour` | `round_trip` |  | variable |  |
| `retour` | `backward` | `libs/spatial/tests/` | variable |  |
| `retrait` | `removal` |  | type, variable |  |
| `retrait` | `subtract_assign` | `libs/core/tests/` | type, variable |  |
| `retrait_` | `removal_` |  | variable |  |
| `retraits_` | `removals_` |  | variable |  |
| `reunir` | `merge` |  | fonction |  |
| `reunis` | `combined` |  | variable |  |
| `Reussi` | `Succeeded` |  | valeur |  |
| `reussi` | `passed` |  | variable |  |
| `reussies` | `passed_count` |  | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `reussies` | `passed_counts` | `libs/scenario/tests/test_evaluation.cpp` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `reussis` | `passed_flags` |  | variable |  |
| `reveil` | `wakeup` |  | variable |  |
| `REVEIL_F` | `AWAKE_F` |  | valeur |  |
| `REVEILLE` | `AWAKE` |  | valeur |  |
| `reveiller` | `wake` |  | fonction |  |
| `reveils_` | `wakeups_` |  | variable |  |
| `Rien` | `Nothing` |  | valeur |  |
| `rien_n_a_change` | `nothing_changed` |  | variable |  |
| `rotation_formule` | `rotation_formula` |  | fonction |  |
| `rotation_z` | `rotation_z` |  | fonction |  |
| `Rythme` | `Pace` |  | type |  |
| `rythme` | `pace` |  | variable |  |
| `S` | `S` |  | type |  |
| `s` | `s` |  | variable |  |
| `sa_priorite` | `own_priority` |  | variable |  |
| `Saison` | `Season` |  | type |  |
| `saison` | `season` |  | variable |  |
| `saisons_par_an` | `seasons_per_year` |  | variable |  |
| `sans` | `without` |  | variable |  |
| `sans_a_huit` | `without_on_eight` |  | variable |  |
| `sans_commande` | `without_commands` |  | variable |  |
| `sans_critere` | `without_criteria` |  | variable |  |
| `sans_date` | `without_date` |  | fonction |  |
| `sans_droits` | `without_permissions` |  | variable |  |
| `sans_energie` | `without_energy` |  | variable |  |
| `sans_exposant` | `without_exponent` |  | variable |  |
| `sans_exposant_max` | `max_without_exponent` |  | variable |  |
| `sans_exposant_min` | `min_without_exponent` |  | variable |  |
| `sans_fin` | `endless` |  | variable |  |
| `sans_ligne` | `without_line` |  | variable |  |
| `sans_observateur` | `without_observer` |  | variable |  |
| `sans_reponse` | `without_answer` |  | variable |  |
| `SansEspoir` | `Hopeless` |  | valeur |  |
| `sauf` | `excluded` |  | variable |  |
| `sauter` | `skip` |  | fonction |  |
| `sauvegarde` | `saved` |  | variable |  |
| `scalaire` | `dot_product` |  | variable |  |
| `scalaire_formule` | `dot_formula` |  | fonction |  |
| `Scenario` | `Scenario` |  | type |  |
| `scenario` | `scenario` |  | variable, espace de noms |  |
| `scenario_` | `scenario_` |  | variable |  |
| `scenario_anime` | `eventful_scenario` |  | fonction |  |
| `scenario_avec` | `scenario_with` |  | fonction | fusion : même sens que scenario_de |
| `scenario_complet` | `complete_scenario` |  | variable |  |
| `scenario_complet_en_desordre` | `shuffled_complete_scenario` |  | variable |  |
| `scenario_d_essai` | `test_scenario` |  | fonction |  |
| `scenario_de` | `scenario_with` |  | fonction | fusion : même sens que scenario_avec |
| `scenario_de_graines` | `scenario_with_seeds` |  | fonction |  |
| `scenario_de_la_table_r` | `table_r_scenario` |  | fonction |  |
| `scenario_de_la_table_v` | `table_v_scenario` |  | fonction |  |
| `ScenarioRefuse` | `ScenarioRejected` |  | type |  |
| `scenarios` | `scenarios` |  | variable |  |
| `sched` | `sched` |  | espace de noms |  |
| `schema` | `schema` |  | variable |  |
| `second` | `second` |  | variable |  |
| `SecondeEcologique` | `EcologicalSecond` |  | type |  |
| `SecondeNeuronale` | `NeuralSecond` |  | type |  |
| `secondes` | `seconds` |  | variable |  |
| `Seconds` | `SecondTypes` |  | type |  |
| `Section` | `Section` |  | type |  |
| `section` | `section` |  | fonction, variable |  |
| `sections` | `sections` |  | variable |  |
| `seize` | `sixteen` |  | variable |  |
| `selon_x` | `along_x` |  | variable |  |
| `sens` | `sign` |  | variable |  |
| `sens_de_l_energie` | `energy_meaning` |  | variable |  |
| `separateur` | `separator` |  | variable |  |
| `Serie` | `Series` |  | type, valeur |  |
| `serie` | `series` |  | fonction, variable |  |
| `serie_attendue` | `expected_series` |  | variable |  |
| `serie_de` | `series_of` |  | fonction |  |
| `series` | `series_list` |  | fonction, variable |  |
| `series_` | `series_` |  | variable |  |
| `series_jugees` | `evaluated_series` |  | fonction |  |
| `series_mesurees` | `recorded_series` |  | fonction |  |
| `servir` | `run_worker` |  | fonction |  |
| `seuil` | `threshold` |  | variable |  |
| `seuil_ks` | `ks_threshold` |  | variable |  |
| `seul` | `alone` |  | variable |  |
| `seule` | `single` |  | variable | fusion : même sens que un_seul |
| `showValue` | `showValue` |  | fonction |  |
| `Signal` | `Signal` |  | type |  |
| `signaler_un_changement` | `report_change` |  | fonction |  |
| `signaux` | `signals` |  | variable |  |
| `signe` | `sign_bit` |  | variable |  |
| `significatifs` | `significant` |  | variable |  |
| `simple` | `simple` |  | variable |  |
| `Simulation` | `Simulation` |  | type |  |
| `simulation` | `simulation` |  | variable |  |
| `simulation_ordinaire` | `plain_simulation` |  | fonction |  |
| `SimulationFautive` | `FaultySimulation` |  | type |  |
| `simuler` | `simulate` |  | fonction |  |
| `simuler_les_graines` | `run_all_seeds` |  | fonction |  |
| `situer` | `locate` |  | fonction |  |
| `Sommable` | `Summable` |  | type |  |
| `sommable` | `summable` |  | type |  |
| `somme` | `sum` |  | variable |  |
| `somme_` | `sum_` |  | variable |  |
| `somme_des_carres_` | `sum_of_squares_` |  | variable |  |
| `somme_des_energies` | `energy_sum` |  | fonction |  |
| `somme_des_probabilites` | `probability_sum` |  | variable |  |
| `somme_interne_attendue` | `expected_inner_sum` |  | fonction |  |
| `SommeCommune` | `SharedSum` |  | valeur |  |
| `sommer` | `sum_chunks` |  | fonction, variable |  |
| `sommes` | `sums` |  | variable |  |
| `sommes_justes` | `correct_sums` |  | variable |  |
| `Sorte` | `Kind` |  | type | fusion : même sens que Genre |
| `sorte` | `kind` |  | variable | fusion : même sens que genre |
| `sortie` | `output` |  | fonction, variable |  |
| `sortie_` | `output_` |  | variable |  |
| `sorties` | `outputs` |  | variable |  |
| `sorties_a` | `outputs_a` |  | variable |  |
| `sorties_b` | `outputs_b` |  | variable |  |
| `SORTIR` | `LEAVE` |  | valeur |  |
| `soumettre` | `submit` |  | fonction, variable |  |
| `soumettre_tout` | `submit_all` |  | fonction |  |
| `source` | `source` |  | variable |  |
| `sous_ancien` | `at_old` |  | variable |  |
| `sous_cycle` | `substepped` |  | variable |  |
| `sous_definitif` | `at_final` |  | variable |  |
| `sous_pas` | `substep` |  | fonction |  |
| `soustraction` | `subtraction` |  | type |  |
| `sp` | `sp` |  | variable |  |
| `sp_ord` | `scheduler_sp` |  | variable |  |
| `spatial` | `spatial` |  | espace de noms |  |
| `statistique` | `statistic` |  | variable |  |
| `steady_clock` | `steady_clock` |  | variable |  |
| `Structure` | `Structure` |  | type |  |
| `Suite` | `Sequence` |  | type |  |
| `suite` | `sequence` |  | fonction, variable |  |
| `suite_` | `sequence_` |  | variable |  |
| `suite_naive` | `naive_sequence` |  | fonction |  |
| `Suites` | `Aftermath` |  | type |  |
| `suites` | `completed` |  | variable |  |
| `suites` | `aftermath` | `apps/headless/tests/test_result_directory.cpp` | variable |  |
| `suivant` | `next` |  | fonction, variable | fusion : accord avec suivante ; même sens que prochain, prochaine |
| `suivante` | `next` |  | variable | fusion : accord avec suivant ; même sens que prochain, prochaine |
| `suivantes` | `next_runs` |  | variable |  |
| `suivants` | `successors` |  | fonction |  |
| `suivre` | `follow` |  | fonction, variable |  |
| `suivre_la_reference` | `follow_reference` |  | fonction |  |
| `supprimer` | `removal_advice` |  | variable |  |
| `sur_grille` | `snap_to_grid` |  | fonction |  |
| `sur_x` | `on_x` |  | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `sur_y` | `on_y` |  | variable |  |
| `surface` | `area` |  | variable |  |
| `surveillant` | `watcher` |  | variable |  |
| `sync` | `sync` |  | fonction |  |
| `syntaxe` | `syntax` |  | variable |  |
| `Systeme` | `System` |  | type |  |
| `systeme` | `system` |  | fonction, variable |  |
| `systeme_` | `system_` |  | variable |  |
| `SystemeDEssai` | `TestSystem` |  | type |  |
| `SystemeEchange` | `ExchangeSystem` |  | type |  |
| `SystemeMesure` | `MeasurementSystem` |  | type |  |
| `SystemeMouvement` | `MovementSystem` |  | type |  |
| `systemes` | `systems` |  | variable |  |
| `SystemeVide` | `EmptySystem` |  | type |  |
| `T` | `T` |  | type |  |
| `t` | `t` |  | variable |  |
| `table` | `table` |  | variable | fusion : même sens que tableau |
| `table_` | `table_` |  | variable |  |
| `table_d` | `table_d` |  | variable |  |
| `table_e` | `table_e` |  | variable |  |
| `table_g` | `table_g` |  | variable |  |
| `table_j` | `table_j` |  | fonction |  |
| `table_m` | `table_m` |  | variable |  |
| `table_q` | `table_q` |  | fonction |  |
| `table_v` | `table_v` |  | variable |  |
| `table_x` | `table_x` |  | variable |  |
| `Tableau` | `Table` |  | type |  |
| `tableau` | `table` |  | variable | fusion : déjà anglais : table |
| `tableau_des_criteres` | `criteria_table` |  | fonction |  |
| `tableau_des_graines` | `seeds_table` |  | fonction |  |
| `tableau_des_refus` | `rejections_table` |  | fonction |  |
| `tableaux` | `tables` |  | variable |  |
| `tableaux_de` | `tables_of` |  | fonction |  |
| `taille` | `size` |  | fonction, variable |  |
| `taille` | `magnitude` | `libs/scenario/src/section.cpp` | variable | fusion : même sens que grandeur |
| `taille_` | `size_` |  | variable |  |
| `taille_bloc` | `block_size` |  | variable |  |
| `taille_cellule` | `cell_size` |  | variable |  |
| `taille_du_lot` | `chunk_size` |  | variable | fusion : même sens que taille_lot |
| `taille_lot` | `chunk_size` |  | variable | fusion : même sens que taille_du_lot |
| `taille_lot_` | `chunk_size_` |  | variable |  |
| `tailles` | `sizes` |  | variable |  |
| `tampon` | `buffer` |  | variable |  |
| `tampon_` | `buffer_` |  | variable |  |
| `tard` | `late` |  | variable |  |
| `tard_` | `late_` |  | variable |  |
| `taux` | `rate` |  | variable |  |
| `Te` | `Te` |  | type |  |
| `Temoin` | `Probe` |  | type |  |
| `temoin` | `witness` |  | variable |  |
| `temoin_de_locale` | `locale_probe` |  | fonction |  |
| `temoins_` | `probes_` |  | variable |  |
| `temperature` | `temperature` |  | variable |  |
| `temporaire` | `temporary` |  | variable |  |
| `temporaire_` | `temporary_` |  | variable |  |
| `tenant` | `owner` |  | variable |  |
| `terme` | `term` |  | variable |  |
| `tests` | `tests` |  | espace de noms |  |
| `texte` | `text` |  | fonction, variable |  |
| `texte` | `error_text` | `apps/headless/tests/test_command_line.cpp` | fonction, variable |  |
| `texte` | `to_text` | `libs/core/tests/` | fonction, variable | fusion : même sens que ecrire |
| `texte` | `to_text` | `libs/metrics/tests/` | fonction, variable | fusion : même sens que ecrire |
| `texte` | `text` | `libs/metrics/tests/test_export.cpp` | fonction, variable |  |
| `texte` | `error_text` | `libs/scenario/include/` | fonction, variable |  |
| `texte` | `error_text` | `libs/scenario/src/parsing.cpp` | fonction, variable |  |
| `texte` | `error_text` | `libs/scenario/tests/` | fonction, variable |  |
| `texte` | `to_text` | `libs/sched/tests/test_scheduler.cpp` | fonction, variable | fusion : même sens que ecrire |
| `texte` | `to_text` | `libs/spatial/tests/` | fonction, variable | fusion : même sens que ecrire |
| `texte_` | `text_` |  | variable |  |
| `texte_d_aide` | `help_text` |  | fonction |  |
| `texte_rapport` | `report_text` |  | fonction |  |
| `texte_verdict` | `verdict_text` |  | fonction |  |
| `Textes` | `Texts` |  | type |  |
| `textes` | `texts` |  | variable |  |
| `textes_refuses` | `rejected_texts` |  | variable |  |
| `theorique` | `theoretical` |  | variable |  |
| `thread` | `thread` |  | variable |  |
| `threads` | `threads` |  | variable |  |
| `threads_` | `threads_` |  | variable |  |
| `threads_max` | `max_threads` |  | variable |  |
| `threads_par_graine` | `threads_per_seed` |  | variable |  |
| `threads_par_graine_` | `threads_per_seed_` |  | variable |  |
| `Tirage` | `DrawMethod` |  | type |  |
| `tirage` | `draw_method` |  | variable |  |
| `Tirages` | `Draws` |  | type |  |
| `tirages` | `draws` |  | variable |  |
| `TiragesDuGrandPas` | `LargeStepDraws` |  | valeur |  |
| `tire` | `drawn` |  | variable |  |
| `Tirer` | `Draw` |  | type |  |
| `tirer` | `draw` |  | variable |  |
| `tirer_arguments` | `draw_arguments` |  | fonction |  |
| `tirer_coordonnee` | `draw_coordinate` |  | fonction |  |
| `tirer_cote` | `draw_side` |  | fonction, variable |  |
| `tirer_dedans` | `draw_inside` |  | fonction |  |
| `tirer_deux_rangs` | `draw_two_indices` |  | fonction |  |
| `tirer_element` | `draw_element` |  | fonction |  |
| `tirer_fin` | `draw_end` |  | fonction |  |
| `tirer_graine` | `draw_seed` |  | fonction |  |
| `tirer_instant` | `draw_instant` |  | fonction |  |
| `tirer_jumeaux` | `draw_twins` |  | fonction |  |
| `tirer_monde` | `draw_world` |  | fonction |  |
| `tirer_monde_en_pas` | `draw_grid_world` |  | fonction |  |
| `tirer_nombre` | `draw_count` |  | fonction |  |
| `tirer_point_en_pas` | `draw_grid_point` |  | fonction |  |
| `tirer_position` | `draw_position` |  | fonction |  |
| `tirer_reglages` | `draw_settings` |  | fonction |  |
| `tirer_releve` | `draw_snapshot` |  | fonction |  |
| `tirer_requete` | `draw_query` |  | fonction |  |
| `tirer_sorte` | `draw_kind` |  | fonction |  |
| `tirer_suite` | `draw_sequence` |  | fonction |  |
| `tirer_vec2` | `draw_vec2` |  | fonction |  |
| `tirer_vec3` | `draw_vec3` |  | fonction |  |
| `titre_du_critere` | `criterion_title` |  | fonction |  |
| `Tn` | `Tn` |  | type |  |
| `tolerance` | `tolerance` |  | variable |  |
| `tolerance_relative` | `relative_tolerance` |  | variable |  |
| `top` | `top` |  | variable |  |
| `Topologie` | `Topology` |  | type |  |
| `topologie` | `topology` |  | fonction, variable |  |
| `topologie_` | `topology_` |  | variable |  |
| `topologies` | `topologies` |  | variable |  |
| `Tore` | `Torus` |  | valeur |  |
| `tore` | `torus` |  | variable |  |
| `tore_100` | `torus_100` |  | fonction |  |
| `tore_x` | `torus_x` |  | variable |  |
| `tore_y` | `torus_y` |  | variable |  |
| `total` | `total` |  | variable | fusion : accord avec totale |
| `total_` | `total_` |  | variable |  |
| `total_par_lots` | `total_by_chunks` |  | fonction |  |
| `totale` | `total` |  | variable | fusion : accord avec total |
| `toucher` | `touch` |  | fonction |  |
| `touches` | `hit_count` |  | variable |  |
| `tour` | `round` |  | variable |  |
| `tours` | `rounds` |  | variable |  |
| `tous` | `all` |  | variable | fusion : même sens que toutes |
| `tous` | `all_ones` | `libs/core/tests/random_helpers.hpp` | variable |  |
| `tous_ensemble` | `all_together` |  | fonction |  |
| `tous_servis` | `all_served` |  | fonction |  |
| `tout_autour` | `all_around` |  | variable |  |
| `tout_nan` | `all_nan` |  | variable |  |
| `tout_zero` | `all_zero` |  | variable |  |
| `toute` | `everything` |  | variable |  |
| `toutes` | `all` |  | variable | fusion : même sens que tous |
| `toutes_les_boucles` | `run_all_loops` |  | variable |  |
| `toutes_les_lignes` | `all_lines` |  | fonction |  |
| `toutes_les_sortes` | `all_kinds` |  | variable |  |
| `trace` | `trace` |  | variable |  |
| `tracer` | `tracing` |  | variable |  |
| `traits` | `separator_row` |  | variable |  |
| `trajet` | `path_length` |  | variable |  |
| `tranche` | `slice` |  | variable |  |
| `tranches` | `slices` |  | variable |  |
| `Transfert` | `Transfer` |  | type |  |
| `transfert` | `transfer` |  | variable |  |
| `transferts` | `transfers` |  | variable |  |
| `translate` | `translated` |  | variable |  |
| `translatee` | `translated_query` |  | variable |  |
| `travail` | `work` |  | variable | fusion : même sens que travailler |
| `travailler` | `work` |  | variable | fusion : même sens que travail |
| `tres_lente` | `very_slow` |  | variable |  |
| `tres_loin` | `very_far` |  | variable |  |
| `triees` | `sorted` |  | variable |  |
| `trier` | `sort_entries` |  | fonction |  |
| `trop` | `too_much` |  | variable |  |
| `trop_grand` | `too_large` |  | variable |  |
| `trop_petit` | `too_small` |  | variable | fusion : même sens que petite |
| `trop_tard` | `too_late` |  | variable |  |
| `trop_tot` | `too_early` |  | variable |  |
| `trop_x` | `too_far_x` |  | variable |  |
| `trop_y` | `too_far_y` |  | variable |  |
| `Troupeau` | `Herd` |  | type |  |
| `troupeau` | `herd` |  | variable |  |
| `Trouve` | `Found` |  | type |  |
| `trouve` | `found` |  | fonction, variable | fusion : accord avec trouvee |
| `trouvee` | `found` |  | variable | fusion : accord avec trouve |
| `trouves` | `found_count` |  | variable |  |
| `Type` | `Type` |  | type, valeur |  |
| `type` | `type` |  | type, variable |  |
| `type_a_champs` | `definition_with_fields` |  | fonction |  |
| `type_con` | `con_events` |  | variable |  |
| `type_difference` | `difference_type_matches` |  | variable |  |
| `type_entier` | `integer_type` |  | variable |  |
| `type_exact` | `exact_type` |  | fonction |  |
| `type_reel` | `real_type` |  | variable |  |
| `type_somme` | `sum_type_matches` |  | variable |  |
| `TypeAppel` | `CallType` |  | type |  |
| `Types` | `Types` |  | type |  |
| `types` | `types` |  | variable |  |
| `types_conformes` | `matching_types` |  | fonction |  |
| `types_possibles` | `possible_types` |  | fonction |  |
| `U` | `U` |  | type |  |
| `u` | `u` |  | variable |  |
| `u1` | `u1` |  | variable |  |
| `u2` | `u2` |  | variable |  |
| `u_long` | `u_along` |  | variable |  |
| `u_travers` | `u_cross` |  | variable |  |
| `uf` | `uf` |  | variable |  |
| `un` | `one` |  | variable |  |
| `un` | `item` | `apps/headless/tests/` | variable | fusion : accord avec une |
| `un` | `item` | `libs/scenario/tests/` | variable | fusion : accord avec une |
| `un_dossier` | `is_a_directory` |  | variable |  |
| `un_douzieme` | `one_twelfth` |  | variable |  |
| `un_element` | `pick_element` |  | variable |  |
| `un_flux` | `make_stream` |  | fonction |  |
| `un_milliard` | `one_billion` |  | variable |  |
| `un_milliard_de_secondes` | `one_billion_seconds` |  | variable |  |
| `un_million` | `one_million` |  | variable |  |
| `un_million_et_plus` | `just_over_one_million` |  | variable |  |
| `un_seul` | `single` |  | variable | fusion : même sens que seule |
| `un_thread_` | `one_thread_` |  | variable |  |
| `un_type` | `single_type` |  | variable |  |
| `une` | `item` |  | variable | fusion : accord avec un |
| `une_a_une` | `one_by_one` |  | variable |  |
| `une_boucle` | `run_one_loop` |  | variable |  |
| `une_fois_sur` | `one_in` |  | fonction |  |
| `une_microseconde` | `one_microsecond` |  | variable |  |
| `une_serie` | `single_series` |  | variable |  |
| `une_seule` | `only_one` |  | variable |  |
| `uniforme` | `uniform` |  | fonction, variable |  |
| `uniforme_du_flux` | `stream_uniform` |  | fonction |  |
| `uniforme_formule` | `uniform_formula` |  | fonction |  |
| `uniformef` | `uniformf` |  | fonction, variable |  |
| `Unite` | `Unit` |  | type |  |
| `unite` | `unit` |  | variable, espace de noms |  |
| `unite_type` | `unit_type` |  | type |  |
| `unlock` | `unlock` |  | fonction |  |
| `Usage` | `Usage` |  | type |  |
| `usage` | `usage` |  | variable |  |
| `usage_large` | `wide_usage` |  | variable |  |
| `usages` | `usages` |  | variable |  |
| `UtilisateurOrdinaire` | `OrdinaryUser` |  | type |  |
| `V` | `V` |  | type |  |
| `v` | `v` |  | variable |  |
| `v2` | `v2` |  | variable |  |
| `v3` | `v3` |  | variable |  |
| `v_apres` | `v_after` |  | variable |  |
| `v_max` | `v_max` |  | variable |  |
| `v_zero` | `v_zero` |  | variable |  |
| `Valeur` | `Value` |  | type |  |
| `valeur` | `value` |  | fonction, variable |  |
| `valeur_` | `value_` |  | variable |  |
| `valeur_a` | `value_a` |  | valeur |  |
| `valeur_de` | `value_of` |  | fonction |  |
| `valeur_recue` | `received_value` |  | fonction |  |
| `valeur_type` | `value_type` |  | type |  |
| `ValeurInvalide` | `InvalidValue` |  | valeur |  |
| `VALEURS` | `BY_VALUE` |  | macro |  |
| `valeurs` | `values` |  | variable |  |
| `valeurs_` | `values_` |  | variable |  |
| `valide` | `valid` |  | variable |  |
| `valides` | `valid_count` |  | variable |  |
| `variance` | `variance` |  | fonction, variable |  |
| `Variante` | `Variant` |  | type |  |
| `variante` | `variant` |  | variable |  |
| `VC` | `VC` |  | type |  |
| `vc` | `vc` |  | variable |  |
| `Vec2` | `Vec2` |  | type |  |
| `vec2` | `vec2` |  | fonction |  |
| `Vec3` | `Vec3` |  | type |  |
| `vec3` | `vec3` |  | fonction |  |
| `Vecteur` | `Vector` |  | type |  |
| `Vecteur` | `TestVector` | `libs/core/tests/test_random.cpp` | type |  |
| `vecteur` | `vector` |  | variable |  |
| `vecteur` | `test_vector` | `libs/core/tests/test_random.cpp` | variable |  |
| `Vecteurs` | `Vectors` |  | type |  |
| `vecteurs` | `vectors` |  | variable |  |
| `vecteurs` | `test_vectors` | `libs/core/tests/test_random.cpp` | variable |  |
| `vecteurs2` | `vectors2` |  | variable |  |
| `vecteurs3` | `vectors3` |  | variable |  |
| `vectoriel` | `cross_product` |  | variable |  |
| `verbe` | `verb` |  | variable |  |
| `verdict` | `verdict` |  | fonction, variable |  |
| `verifiee` | `checked_loop` |  | fonction |  |
| `verifier` | `check` |  | fonction, variable | fusion : même sens que controler |
| `verifier_apres_refus` | `check_after_rejection` |  | fonction, variable |  |
| `verifier_arret` | `check_stopped` |  | fonction |  |
| `verifier_champ` | `check_field` |  | fonction |  |
| `verifier_date` | `check_date` |  | fonction |  |
| `verifier_epuise` | `check_exhausted` |  | fonction |  |
| `verifier_l_echec` | `check_failure` |  | variable |  |
| `verifier_l_erreur` | `check_error` |  | fonction |  |
| `verifier_les_mesures` | `check_samples` |  | fonction |  |
| `verifier_moyenne` | `check_mean` |  | fonction |  |
| `verifier_noexcept_grandeur` | `check_quantity_noexcept` |  | fonction |  |
| `verifier_noexcept_vecteur` | `check_vector_noexcept` |  | fonction |  |
| `verifier_nom` | `check_name` |  | fonction |  |
| `verifier_nul` | `check_zero` |  | fonction |  |
| `verifier_pas` | `check_step` |  | fonction |  |
| `verifier_portee` | `check_range` |  | fonction |  |
| `verifier_proche` | `check_close` |  | fonction |  |
| `verifier_suite` | `check_sequence` |  | fonction |  |
| `verifier_texte` | `check_text` |  | fonction |  |
| `verifier_variance` | `check_variance` |  | fonction |  |
| `VERROU` | `LOCKING` |  | valeur |  |
| `verrou` | `lock` |  | variable | fusion : déjà anglais : lock |
| `verrou_` | `mutex_` |  | variable | fusion : déjà anglais : mutex_ |
| `vers` | `to` |  | variable | fusion : même sens que arrivee |
| `vers_duree` | `to_duration` |  | fonction |  |
| `vers_duree_valide` | `to_duration_valid` |  | type |  |
| `vers_ecologique` | `to_ecological` |  | fonction |  |
| `vers_ecologique_valide` | `to_ecological_valid` |  | type |  |
| `vers_neuronale` | `to_neural` |  | fonction |  |
| `vers_neuronale_valide` | `to_neural_valid` |  | type |  |
| `vers_pas` | `to_step` |  | fonction |  |
| `vers_pas_valide` | `to_step_valid` |  | type |  |
| `verser_dans` | `append_to` |  | fonction |  |
| `version` | `version` |  | fonction |  |
| `vide` | `empty` |  | variable |  |
| `Vie` | `Life` |  | type |  |
| `vie` | `life` |  | variable |  |
| `vise` | `aim` |  | variable |  |
| `visiter` | `visit` |  | fonction |  |
| `visiter_autour` | `visit_around` |  | fonction |  |
| `visiter_ligne` | `visit_row` |  | variable |  |
| `visiter_par_anneaux` | `visit_rings` |  | fonction |  |
| `visiter_trajet` | `visit_path` |  | fonction |  |
| `visiter_tranches` | `visit_slices` |  | variable |  |
| `vite` | `quickly` |  | variable |  |
| `vitesse` | `velocity` |  | fonction, variable |  |
| `vitesse_max` | `max_speed` |  | variable |  |
| `vitesse_permise` | `allowed_velocity` |  | variable |  |
| `VitesseInvalide` | `InvalidVelocity` |  | valeur |  |
| `VitesseMax` | `MaxSpeed` |  | valeur |  |
| `vivante` | `alive` |  | variable |  |
| `voisin` | `neighbor` |  | variable | fusion : accord avec voisine |
| `voisine` | `neighbor` |  | variable | fusion : accord avec voisin |
| `voisines` | `neighbors` |  | variable | fusion : accord avec voisins |
| `voisines` | `neighbor_count` | `libs/world/src/exchange.cpp` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `.voisines` | `neighbors` | `libs/world/src/exchange.cpp` | variable | fusion : R3 et R4 de T0.18, repris par T0.19 |
| `voisins` | `neighbors` |  | variable | fusion : accord avec voisines |
| `voisins_egaux` | `equal_neighbors` |  | variable |  |
| `voulues` | `wanted` |  | variable |  |
| `vrai` | `flag` |  | variable |  |
| `vrais` | `true_count` |  | variable |  |
| `vu` | `seen` |  | variable | fusion : accord avec vus |
| `Vue` | `View` |  | type |  |
| `vues` | `views` |  | variable |  |
| `vus` | `seen` |  | variable | fusion : accord avec vu |
| `vus_` | `seen_` |  | variable |  |
| `vx` | `vx` |  | variable |  |
| `vy` | `vy` |  | variable |  |
| `W` | `W` |  | variable |  |
| `w` | `w` |  | variable |  |
| `wait` | `wait` |  | fonction | fusion : même sens que attente |
| `wapiti` | `wapiti` |  | variable |  |
| `wapiti_` | `wapiti_` |  | variable |  |
| `Watt` | `Watt` |  | type |  |
| `world` | `world` |  | espace de noms | fusion : même sens que monde |
| `x` | `x` |  | type, variable |  |
| `x_a_2_5_s` | `x_at_2_5_s` |  | variable |  |
| `x_a_2_s` | `x_at_2_s` |  | variable |  |
| `x_apres` | `x_after` |  | variable |  |
| `x_de` | `x_of` |  | fonction |  |
| `x_dedans` | `x_inside` |  | variable |  |
| `xerus_` | `xerus_` |  | variable |  |
| `xf` | `xf` |  | type |  |
| `y` | `y` |  | variable |  |
| `y_dedans` | `y_inside` |  | variable |  |
| `yack` | `yak` |  | variable |  |
| `yack_` | `yak_` |  | variable |  |
| `z` | `z` |  | variable |  |
| `zebre` | `zebra` |  | variable |  |
| `zebre_` | `zebra_` |  | variable |  |
| `zero` | `zero` |  | variable | fusion : même sens que nulle |
| `zeros` | `zeros` |  | variable |  |

## Fichiers
| Ancien | Nouveau |
|---|---|
| `apps/headless/include/alife/headless/commande.hpp` | `apps/headless/include/alife/headless/command_line.hpp` |
| `apps/headless/include/alife/headless/sorties.hpp` | `apps/headless/include/alife/headless/outputs.hpp` |
| `apps/headless/src/campagne.cpp` | `apps/headless/src/campaign.cpp` |
| `apps/headless/src/campagne.hpp` | `apps/headless/src/campaign.hpp` |
| `apps/headless/src/commande.cpp` | `apps/headless/src/command_line.cpp` |
| `apps/headless/src/dossier.cpp` | `apps/headless/src/result_directory.cpp` |
| `apps/headless/src/dossier.hpp` | `apps/headless/src/result_directory.hpp` |
| `apps/headless/src/en_clair.cpp` | `apps/headless/src/formatting.cpp` |
| `apps/headless/src/en_clair.hpp` | `apps/headless/src/formatting.hpp` |
| `apps/headless/src/fichiers.cpp` | `apps/headless/src/files.cpp` |
| `apps/headless/src/fichiers.hpp` | `apps/headless/src/files.hpp` |
| `apps/headless/src/rapport.cpp` | `apps/headless/src/report.cpp` |
| `apps/headless/tests/outils_headless.hpp` | `apps/headless/tests/headless_helpers.hpp` |
| `apps/headless/tests/test_commande.cpp` | `apps/headless/tests/test_command_line.cpp` |
| `apps/headless/tests/test_dossier.cpp` | `apps/headless/tests/test_result_directory.cpp` |
| `apps/headless/tests/test_reports.cpp` | `apps/headless/tests/test_followups.cpp` |
| `apps/headless/tests/test_sorties.cpp` | `apps/headless/tests/test_outputs.cpp` |
| `libs/command/include/alife/command/commandes.hpp` | `libs/command/include/alife/command/commands.hpp` |
| `libs/command/tests/outils_command.hpp` | `libs/command/tests/command_helpers.hpp` |
| `libs/command/tests/test_rejeu.cpp` | `libs/command/tests/test_replay.cpp` |
| `libs/command/tests/test_reports.cpp` | `libs/command/tests/test_followups.cpp` |
| `libs/core/bench/bench_aleatoire.cpp` | `libs/core/bench/bench_random.cpp` |
| `libs/core/bench/zone_mesuree.hpp` | `libs/core/bench/measured_region.hpp` |
| `libs/core/include/alife/core/aleatoire.hpp` | `libs/core/include/alife/core/random.hpp` |
| `libs/core/include/alife/core/calendrier.hpp` | `libs/core/include/alife/core/calendar.hpp` |
| `libs/core/include/alife/core/hachage.hpp` | `libs/core/include/alife/core/hashing.hpp` |
| `libs/core/include/alife/core/identifiant.hpp` | `libs/core/include/alife/core/entity_id.hpp` |
| `libs/core/include/alife/core/quantite.hpp` | `libs/core/include/alife/core/quantity.hpp` |
| `libs/core/include/alife/core/temps.hpp` | `libs/core/include/alife/core/time.hpp` |
| `libs/core/include/alife/core/vecteur.hpp` | `libs/core/include/alife/core/vector.hpp` |
| `libs/core/src/aleatoire.cpp` | `libs/core/src/random.cpp` |
| `libs/core/src/calendrier.cpp` | `libs/core/src/calendar.cpp` |
| `libs/core/src/hachage.cpp` | `libs/core/src/hashing.cpp` |
| `libs/core/src/identifiant.cpp` | `libs/core/src/entity_id.cpp` |
| `libs/core/src/quantite.cpp` | `libs/core/src/quantity.cpp` |
| `libs/core/src/temps.cpp` | `libs/core/src/time.cpp` |
| `libs/core/src/vecteur.cpp` | `libs/core/src/vector.cpp` |
| `libs/core/tests/outils_aleatoire.hpp` | `libs/core/tests/random_helpers.hpp` |
| `libs/core/tests/outils_temps.hpp` | `libs/core/tests/time_helpers.hpp` |
| `libs/core/tests/outils_tests.hpp` | `libs/core/tests/test_helpers.hpp` |
| `libs/core/tests/test_aleatoire.cpp` | `libs/core/tests/test_random.cpp` |
| `libs/core/tests/test_aleatoire_ordre.cpp` | `libs/core/tests/test_random_order.cpp` |
| `libs/core/tests/test_aleatoire_reports.cpp` | `libs/core/tests/test_random_followups.cpp` |
| `libs/core/tests/test_aleatoire_statistiques.cpp` | `libs/core/tests/test_random_statistics.cpp` |
| `libs/core/tests/test_aleatoire_tirages.cpp` | `libs/core/tests/test_random_draws.cpp` |
| `libs/core/tests/test_calendrier.cpp` | `libs/core/tests/test_calendar.cpp` |
| `libs/core/tests/test_hachage.cpp` | `libs/core/tests/test_hashing.cpp` |
| `libs/core/tests/test_identifiant.cpp` | `libs/core/tests/test_entity_id.cpp` |
| `libs/core/tests/test_quantite.cpp` | `libs/core/tests/test_quantity.cpp` |
| `libs/core/tests/test_temps.cpp` | `libs/core/tests/test_time.cpp` |
| `libs/core/tests/test_temps_reports.cpp` | `libs/core/tests/test_time_followups.cpp` |
| `libs/core/tests/test_typage.cpp` | `libs/core/tests/test_type_safety.cpp` |
| `libs/core/tests/test_typage_temps.cpp` | `libs/core/tests/test_time_type_safety.cpp` |
| `libs/core/tests/test_vecteur.cpp` | `libs/core/tests/test_vector.cpp` |
| `libs/core/tests/test_vecteur_debordement.cpp` | `libs/core/tests/test_vector_overflow.cpp` |
| `libs/core/tests/test_vecteur_proprietes.cpp` | `libs/core/tests/test_vector_properties.cpp` |
| `libs/metrics/include/alife/metrics/evenements.hpp` | `libs/metrics/include/alife/metrics/events.hpp` |
| `libs/metrics/include/alife/metrics/registre.hpp` | `libs/metrics/include/alife/metrics/registry.hpp` |
| `libs/metrics/include/alife/metrics/serie.hpp` | `libs/metrics/include/alife/metrics/series.hpp` |
| `libs/metrics/src/evenements.cpp` | `libs/metrics/src/events.cpp` |
| `libs/metrics/src/registre.cpp` | `libs/metrics/src/registry.cpp` |
| `libs/metrics/src/regles.cpp` | `libs/metrics/src/rules.cpp` |
| `libs/metrics/src/regles.hpp` | `libs/metrics/src/rules.hpp` |
| `libs/metrics/src/serie.cpp` | `libs/metrics/src/series.cpp` |
| `libs/metrics/tests/outils_metrics.hpp` | `libs/metrics/tests/metrics_helpers.hpp` |
| `libs/metrics/tests/test_evenements.cpp` | `libs/metrics/tests/test_events.cpp` |
| `libs/metrics/tests/test_relecture.cpp` | `libs/metrics/tests/test_read_back.cpp` |
| `libs/scenario/include/alife/scenario/lecture.hpp` | `libs/scenario/include/alife/scenario/parsing.hpp` |
| `libs/scenario/src/graines.cpp` | `libs/scenario/src/seeds.cpp` |
| `libs/scenario/src/graines.hpp` | `libs/scenario/src/seeds.hpp` |
| `libs/scenario/src/lecture.cpp` | `libs/scenario/src/parsing.cpp` |
| `libs/scenario/src/particules.cpp` | `libs/scenario/src/particles.cpp` |
| `libs/scenario/src/particules.hpp` | `libs/scenario/src/particles.hpp` |
| `libs/scenario/tests/outils_scenario.hpp` | `libs/scenario/tests/scenario_helpers.hpp` |
| `libs/scenario/tests/test_bornes.cpp` | `libs/scenario/tests/test_bounds.cpp` |
| `libs/scenario/tests/test_graines.cpp` | `libs/scenario/tests/test_seeds.cpp` |
| `libs/scenario/tests/test_jugement.cpp` | `libs/scenario/tests/test_evaluation.cpp` |
| `libs/scenario/tests/test_lecture.cpp` | `libs/scenario/tests/test_parsing.cpp` |
| `libs/scenario/tests/test_reports.cpp` | `libs/scenario/tests/test_followups.cpp` |
| `libs/sched/bench/bench_ordonnanceur.cpp` | `libs/sched/bench/bench_scheduler.cpp` |
| `libs/sched/bench/zone_mesuree.hpp` | `libs/sched/bench/measured_region.hpp` |
| `libs/sched/include/alife/sched/lots.hpp` | `libs/sched/include/alife/sched/chunks.hpp` |
| `libs/sched/include/alife/sched/ordonnanceur.hpp` | `libs/sched/include/alife/sched/scheduler.hpp` |
| `libs/sched/include/alife/sched/systeme.hpp` | `libs/sched/include/alife/sched/system.hpp` |
| `libs/sched/src/lots.cpp` | `libs/sched/src/chunks.cpp` |
| `libs/sched/src/ordonnanceur.cpp` | `libs/sched/src/scheduler.cpp` |
| `libs/sched/src/systeme.cpp` | `libs/sched/src/system.cpp` |
| `libs/sched/tests/outils_sched.hpp` | `libs/sched/tests/sched_helpers.hpp` |
| `libs/sched/tests/test_boucles.cpp` | `libs/sched/tests/test_loops.cpp` |
| `libs/sched/tests/test_determinisme.cpp` | `libs/sched/tests/test_determinism.cpp` |
| `libs/sched/tests/test_erreurs.cpp` | `libs/sched/tests/test_errors.cpp` |
| `libs/sched/tests/test_lots.cpp` | `libs/sched/tests/test_chunks.cpp` |
| `libs/sched/tests/test_observateur.cpp` | `libs/sched/tests/test_observer.cpp` |
| `libs/sched/tests/test_ordonnanceur.cpp` | `libs/sched/tests/test_scheduler.cpp` |
| `libs/sched/tests/test_reports.cpp` | `libs/sched/tests/test_followups.cpp` |
| `libs/sched/tests/test_sommes.cpp` | `libs/sched/tests/test_sums.cpp` |
| `libs/sched/tests/test_sous_cyclage.cpp` | `libs/sched/tests/test_substeps.cpp` |
| `libs/spatial/bench/bench_index.cpp` | `libs/spatial/bench/bench_spatial_index.cpp` |
| `libs/spatial/bench/zone_mesuree.hpp` | `libs/spatial/bench/measured_region.hpp` |
| `libs/spatial/include/alife/spatial/espace.hpp` | `libs/spatial/include/alife/spatial/space.hpp` |
| `libs/spatial/include/alife/spatial/index.hpp` | `libs/spatial/include/alife/spatial/spatial_index.hpp` |
| `libs/spatial/src/espace.cpp` | `libs/spatial/src/space.cpp` |
| `libs/spatial/src/index.cpp` | `libs/spatial/src/spatial_index.cpp` |
| `libs/spatial/tests/outils_spatial.hpp` | `libs/spatial/tests/spatial_helpers.hpp` |
| `libs/spatial/tests/test_espace.cpp` | `libs/spatial/tests/test_space.cpp` |
| `libs/spatial/tests/test_index.cpp` | `libs/spatial/tests/test_spatial_index.cpp` |
| `libs/spatial/tests/test_index_cas.cpp` | `libs/spatial/tests/test_spatial_index_cases.cpp` |
| `libs/spatial/tests/test_index_parallele.cpp` | `libs/spatial/tests/test_spatial_index_parallel.cpp` |
| `libs/spatial/tests/test_index_proprietes.cpp` | `libs/spatial/tests/test_spatial_index_properties.cpp` |
| `libs/world/include/alife/world/particules.hpp` | `libs/world/include/alife/world/particles.hpp` |
| `libs/world/src/echange.cpp` | `libs/world/src/exchange.cpp` |
| `libs/world/src/echange.hpp` | `libs/world/src/exchange.hpp` |
| `libs/world/src/etat.cpp` | `libs/world/src/state.cpp` |
| `libs/world/src/etat.hpp` | `libs/world/src/state.hpp` |
| `libs/world/src/mesure.cpp` | `libs/world/src/measurement.cpp` |
| `libs/world/src/mesure.hpp` | `libs/world/src/measurement.hpp` |
| `libs/world/src/mouvement.cpp` | `libs/world/src/movement.cpp` |
| `libs/world/src/mouvement.hpp` | `libs/world/src/movement.hpp` |
| `libs/world/src/particules.cpp` | `libs/world/src/particles.cpp` |
| `libs/world/tests/outils_world.hpp` | `libs/world/tests/world_helpers.hpp` |
| `libs/world/tests/reference_naive.hpp` | `libs/world/tests/naive_reference.hpp` |
| `libs/world/tests/test_depart.cpp` | `libs/world/tests/test_setup.cpp` |
| `libs/world/tests/test_echange.cpp` | `libs/world/tests/test_exchange.cpp` |
| `libs/world/tests/test_mesures.cpp` | `libs/world/tests/test_measurements.cpp` |
| `libs/world/tests/test_modifications.cpp` | `libs/world/tests/test_changes.cpp` |
| `libs/world/tests/test_mouvement.cpp` | `libs/world/tests/test_movement.cpp` |
| `libs/world/tests/test_reports.cpp` | `libs/world/tests/test_followups.cpp` |
| `sandbox/verificateur-pool/abstrait.cpp` | `sandbox/verificateur-pool/abstract.cpp` |
| `sandbox/verificateur-pool/modele.hpp` | `sandbox/verificateur-pool/model.hpp` |

## Formats
Les noms écrits dans les fichiers et sur la ligne de commande. `rename.py` ne lisait pas cette partie : une chaîne se change à la main. Seuls les noms qui changent sont ici ; la liste de ceux qui ne changent pas est dans la fiche (partie A6).

| Où | Ancien | Nouveau |
|---|---|---|
| scénario, sections | `[monde]` | `[world]` |
| | `[population_initiale]` | `[initial_population]` |
| | `[[evenements]]` | `[[events]]` |
| | `[[criteres]]` | `[[criteria]]` |
| `[scenario]` | `nom` | `name` |
| | `duree_s` | `duration_s` |
| | `graines` | `seeds` |
| `[world]` | `taille_m` | `size_m` |
| | `topologie` | `topology` |
| | `energie_totale_j` | `total_energy_j` |
| | `vitesse_max_m_s` | `max_speed_m_s` |
| | `portee_echange_m` | `exchange_range_m` |
| | `part_echangee` | `exchange_fraction` |
| | `periode_mouvement_s` | `movement_period_s` |
| | `periode_echange_s` | `exchange_period_s` |
| valeur de `type` | `particules` | `particles` |
| valeurs de `topology` | `tore` | `torus` |
| | `murs` | `walls` |
| `[initial_population]` | `nombre` | `count` |
| | `energie_max_j` | `max_energy_j` |
| `[[events]]` | `date_s` | `time_s` |
| | `vitesse_m_s` | `velocity_m_s` |
| | `energie_j` | `energy_j` |
| | `particule` | `particle` |
| | `parametre` | `parameter` |
| | `valeur` | `value` |
| valeurs de `type` | `ajouter_particule` | `add_particle` |
| | `retirer_particule` | `remove_particle` |
| | `modifier_parametre` | `set_parameter` |
| `[[criteria]]` | `metrique` | `metric` |
| | `valeur` | `value` |
| | `tolerance_relative` | `relative_tolerance` |
| | `au_s` | `at_s` |
| | `proportion_graines_min` | `min_seed_fraction` |
| valeurs de `condition` | `au_moins` | `at_least` |
| | `au_plus` | `at_most` |
| | `constant_a` | `equal_to` |
| jeu de graines | `graines` | `seeds` |
| `verdict.toml`, en tête | `reussi` | `passed` |
| | `duree_us` | `duration_us` |
| `verdict.toml`, `[[criteria]]` | `au_us` | `at_us` |
| | `graines_reussies` | `passed_seeds` |
| | `reussi` | `passed` |
| `verdict.toml`, sections | `[[graines]]` | `[[seeds]]` |
| `verdict.toml`, `[[seeds]]` | `graine` | `seed` |
| | `refus` | `rejections` |
| | `reussis` | `passed` |
| | `valeurs` | `values` |
| fichiers de mesures | `serie_<nom>.csv` | `series_<nom>.csv` |
| | `evenements_<nom>.csv` | `events_<nom>.csv` |
| colonnes d'une série | `debut_us` | `start_us` |
| | `fin_us` | `end_us` |
| | `nombre` | `count` |
| | `moyenne` | `mean` |
| colonnes d'un événement | `entite` | `entity` |
| colonnes de `schema.csv` | `fichier` | `file` |
| | `colonne` | `column` |
| | `unite` | `unit` |
| valeurs de `type` | `entier` | `integer` |
| | `reel` | `real` |
| métriques | `energie_totale` | `total_energy` |
| | `energie_reservoir` | `reservoir_energy` |
| | `particules` | `particles` |
| | `particules_hors_monde` | `particles_outside_world` |
| types d'événements | `ajout` | `added` |
| | `retrait` | `removed` |
| champ d'un événement | `energie` | `energy` |
| systèmes, cités dans les messages | `mouvement` | `movement` |
| | `echange` | `exchange` |
| | `mesure` | `measurement` |
| options de `biome-headless` | `--sortie` | `--output` |
| | `--remplacer` | `--replace` |
| | `--threads-par-graine` | `--threads-per-seed` |
| | `--aide` | `--help` |
| fichiers et dossiers de résultats | `rapport.md` | `report.md` |
| | `<nom>.ancien` | `<nom>.old` |
| `scenarios/` | `graines/` | `seeds/` |
| | `p0/particules.toml`, nom `p0_particules` | `p0/particles.toml`, nom `p0_particles` |
| | `temoins/reussi.toml`, nom `temoin_reussi` | `selfcheck/pass.toml`, nom `selfcheck_pass` |
| | `temoins/echoue.toml`, nom `temoin_echoue` | `selfcheck/fail.toml`, nom `selfcheck_fail` |
| `reference/hashes-*.toml` | `[p0_particules]` | `[p0_particles]` |

## Noms des bibliothèques
Employés par le C++ du projet, jamais déclarés par lui : mots-clés, bibliothèque standard, Catch2, RapidCheck, toml++, Windows. `rename.py` s'en sert pour reconnaître un nom oublié : tout identifiant est ici ou dans la table.

```text
CACHEGRIND_START_INSTRUMENTATION CACHEGRIND_STOP_INSTRUMENTATION CAPTURE CHECK CHECK_FALSE CHECK_NOTHROW
CHECK_THROWS_AS CP_UTF8 Catch DYNAMIC_SECTION FAIL Gen GetConsoleOutputCP INFO NOMINMAX RC_ASSERT RC_ASSERT_FALSE
RC_ASSERT_THROWS_AS RC_FAIL RC_LOG RC_PRE REQUIRE REQUIRE_FALSE RLIMIT_FSIZE SECTION SIGXFSZ SIG_IGN SKIP
STATIC_REQUIRE STATIC_REQUIRE_FALSE SetConsoleOutputCP StringMaker TEMPLATE_TEST_CASE TEST_CASE TestType UINT
UNSCOPED_INFO WIN32_LEAN_AND_MEAN _CALL_REPORTFAULT _CRTDBG_FILE_STDERR _CRTDBG_MODE_FILE _CRT_ASSERT _CRT_ERROR
_CrtSetReportFile _CrtSetReportMode _DEBUG _Exit _MSC_VER _WIN32 _WRITE_ABORT_MSG __FILE__ __builtin_memcpy
__cxa_get_globals __cxxabiv1 __has_include __linux__ _set_abort_behavior abort abs absolute add all_of any_of append
apply arbitrary array arrive_and_wait as as_array as_table asm assign at atoi atol auto back back_inserter bad
bad_alloc begin binary bit_cast bit_width bool break c_str cachegrind capacity case catch ceil cerr char char8_t
chars_format chrono chrono_literals clamp class classic clear close column compare_exchange_weak concept console const
const_cast constexpr container contains continue copy copy_options copysign cos count count_if cout create_directories
create_directory create_directory_symlink create_symlink current_exception current_path data day days decltype declval
default define defined delete denorm_min deque device_or_resource_busy directory directory_entry directory_iterator
directory_not_empty disable do double dynamic_cast ec else emplace emplace_back empty end endif ends_with enum eof
equivalent erase erfc errc error error_code exception_ptr exchange exists exit exp explicit extern false fetch_add
fflush file_exists file_size file_status file_type filename filename_too_long filesystem filesystem_error final find
find_first_not_of find_if find_last_not_of find_last_of first fixed float floating_point floor flush fmod for for_each
friend from_chars front function gcount general generic_string generic_u8string get get_as get_id get_if getenv
geteuid getline getrlimit global good hardware_concurrency has_value hh_mm_ss hours if ifdef ifndef ifstream inRange
in_range infinity initializer_list inline insert int int16_t int32_t int64_t int8_t integral invalid_argument
invocable invoke invoke_result_t io_error ios is_arithmetic_v is_constructible_v is_convertible_v is_copy_assignable_v
is_copy_constructible_v is_default_constructible_v is_directory is_empty is_move_assignable_v is_move_constructible_v
is_nothrow_constructible_v is_nothrow_default_constructible_v is_nothrow_move_assignable_v
is_nothrow_move_constructible_v is_open is_regular_file is_same_v is_string is_symlink is_table isdigit isfinite isnan
istreambuf_iterator istringstream join key latch ldexp length_error lexically_normal lexically_relative line llround
locale lock_guard log logic_error long lower_bound lowest make_error_code make_unique map max max_digits10
maybe_unused memcmp memset milliseconds min minutes month move multimap namespace native next nextafter noShrink
no_space_on_device no_such_file_or_directory node nodiscard noexcept none none_of noreturn not_a_directory
not_enough_memory not_found now npos nullopt nullptr nullptr_t numbers numeric_limits numpunct ofstream once
operation_not_permitted operator optional ostream ostringstream out_of_range overflow_error override owner_all
owner_write pair parent_path parse parse_error partial_sum path path1 perm_options permission_denied permissions perms
pi_v pop_back pop_front pop_heap pow pragma precision printf private prop protected ptr ptrdiff_t public push_back
push_heap quiet_NaN ranges rc read read_only_file_system read_symlink recursive recursive_directory_iterator regex
regex_match regular reinterpret_cast remove remove_all remove_prefix remove_suffix rename requires reset resize
resource_unavailable_try_again rethrow_exception return rfind rlim_max rlim_t rlimit runtime_error same_as scientific
seconds semiregular set seteuid setrlimit short shrink_to_fit signal signbit signed signed_integral sin size size_t
sizeof sleep_for sort sort_heap source_position span sqrt sqrt2 stable_sort starts_with static static_assert
static_cast status std stdout str streamsize string string_view strstr struct subspan substr suchThat swap switch
symlink symlink_status system_clock system_error temp_directory_path template this this_thread throw tie time_point
to_chars to_string toml transform true try type_identity_t typeid typename uid_t uint16_t uint32_t uint64_t uint8_t
uintmax_t uintptr_t underlying_type_t unique unique_lock unique_ptr unordered_set unsigned upper_bound using valgrind
value value_exact value_or variant vector virtual visit void volatile wait_until warning weightedOneOf what while
write year year_month_day yield
```

## Noms nouveaux de T1.2
Ajoutés le 2027-01-01 par [[T1.2 - Visualiseur sur le monde de particules]] (brique [[viewer]]). Ils n'ont pas d'ancien nom et ne comptent pas dans les chiffres ci-dessus.

| Français | Anglais dans le code |
|---|---|
| image (de la fenêtre) | `frame` |
| image (fichier) | `image` |
| pas à pas | `request_steps` |
| cadrer | `fit` |
| cran de molette | `notch` |
| mire | `TestCard` |
| disque à dessiner | `Disk` |
| budget | `budget` |
