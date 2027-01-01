---
tags: [reference]
statut: vérifié par les scripts de T0.19
date: 2026-12-28
---
# Noms français-anglais, outils (table du renommage de T0.19)

La table qui a servi à passer les outils en anglais ([[ADR-0054 Noms en anglais dans le code]], [[T0.19 - Noms en anglais, les outils]]) : Python de `tools/` et d'`apps/headless/tests/`, CMake, C++ des projets d'essai. Celle du C++ de Biome est [[Noms français-anglais]]. Elle sert à deux choses :
- **retrouver un nom** cité par une fiche fermée, un ADR, le journal ou un audit, qui gardent les noms de leur époque ;
- **prouver** que le renommage n'a changé que des noms : `sandbox/rename/rename_tools.py` et `prove_tools.py` la lisaient telle quelle. Ils sont supprimés depuis la clôture de T0.19 ; l'historique git les garde (`c2ebc20`). La table reste.

**En chiffres** : 1230 noms Python, dont 1035 changent ; 195 étaient déjà bons ; 64 se traduisent de plusieurs façons selon l'endroit ; 97 arrivent à un nom que porte aussi un autre. 109 noms de CMake, 64 de C++, 83 fichiers et dossiers.

**Après T0.19** : [[T1.1 - Outils, dette et CI]] a changé des noms de test trompeurs (R1 à R5 de T0.19). Douze lignes de portée le disent, marquées « T1.1 ». Elles n'ajoutent aucun ancien nom, mais font passer les façons multiples de 57 à 64 et les noms partagés de 96 à 97. Les scripts de T0.19 ne les ont pas vérifiées : elles viennent du diff `103834e`.

**Comment lire les tables de noms**
- *Ancien* : le nom d'avant. `arguments.depot` : seulement le `depot` écrit après `arguments.`, ou déclaré dans une classe de ce nom ; `.porte` : après un point, quel que soit ce qui le précède ; `Mesure(scenario` : argument nommé d'un appel de `Mesure`.
- *Nouveau* : le même nom s'il ne change pas. Tout nom déclaré par le projet est ici, pour qu'un oubli se voie.
- *Portée* : vide, partout ; sinon, les fichiers dont le chemin commence ainsi, puis, après `::`, la classe et la fonction. Nouveaux noms. La ligne la plus précise l'emporte : ce qui porte le nom d'abord, puis l'endroit.
- *Étape* : « interne », ce que rien ne voit du dehors ; « visible », ce qui suit une option, une colonne, un mot-clé ou un nom de fichier, et change plus tard.
- *Remarque* : « fusion » quand plusieurs anciens noms arrivent au même. Accord (`attendu`, `attendus`) ou même sens (`tete`, `cible`) ; `prove_tools.py` vérifiait que deux d'entre eux ne se rencontrent jamais dans une même fonction.

## Python
| Ancien | Nouveau | Portée | Étape | Remarque |
|---|---|---|---|---|
| `a` | `a` |  | interne |  |
| `A5_AUTORISEES` | `A5_ALLOWED` |  | interne |  |
| `A5_REFUSEES` | `A5_REJECTED` |  | interne |  |
| `a_hooks` | `has_hooks` |  | interne |  |
| `a_noter` | `to_record` |  | interne |  |
| `abrege` | `abbreviates` |  | interne |  |
| `abreges` | `abbreviated` |  | interne |  |
| `abreviation` | `abbreviation` |  | interne |  |
| `absent` | `missing_program` |  | interne |  |
| `absente` | `missing` |  | interne | fusion : même sens que disparus, manquants |
| `absents` | `unreferenced` |  | interne |  |
| `_absolu` | `_split_absolute` |  | interne |  |
| `absolu` | `absolute` |  | interne |  |
| `ACCEPTATION` | `ACCEPTANCE` |  | interne |  |
| `Acceptation` | `Acceptance` |  | interne |  |
| `acceptee` | `accepted` |  | interne |  |
| `ACCEPTEES` | `ACCEPTED` |  | interne |  |
| `ACCEPTEES_REGLE` | `ACCEPTED_BY_RULE` |  | interne |  |
| `admises` | `allowed_quotes` |  | interne |  |
| `affiche` | `displayed` |  | interne |  |
| `AGENTS` | `AGENTS` |  | interne |  |
| `aide` | `help_text` |  | interne |  |
| `ailleurs` | `elsewhere` |  | interne |  |
| `ajoutees` | `added_count` |  | interne |  |
| `alea` | `dice` |  | interne | fusion : même sens que hasard |
| `alphabet` | `alphabet` |  | interne |  |
| `_analyser_arguments` | `_parse_arguments` |  | interne | fusion : même sens que _lire_arguments |
| `_Analyseur` | `_Parser` |  | interne |  |
| `analyseur` | `parser` |  | interne |  |
| `ancetre` | `ancestor` |  | interne |  |
| `ancien` | `old` |  | interne |  |
| `ancien_err` | `old_stderr` |  | interne |  |
| `ancien_out` | `old_stdout` |  | interne |  |
| `annee` | `year` |  | interne |  |
| `_annoncer` | `_announce` |  | interne |  |
| `annoncer` | `announce` |  | interne |  |
| `antislash` | `backslashed` |  | interne | fusion : même sens que arriere |
| `Appel` | `Call` |  | interne |  |
| `appel` | `call` |  | interne |  |
| `appeler` | `call_hook` | `tools/tests/` | interne |  |
| `appeler` | `run_main` | `tools/tests/test_mesure_instructions.py` | interne |  |
| `appeler_main` | `call_main` |  | interne |  |
| `appels` | `calls` |  | interne |  |
| `appels_ctest` | `ctest_calls` |  | interne |  |
| `apres` | `after` |  | interne |  |
| `APRES_UNE_ETAPE` | `AFTER_A_STEP` |  | interne |  |
| `args` | `args` |  | interne |  |
| `argument` | `argument` |  | interne |  |
| `arguments` | `arguments` |  | interne |  |
| `ARGUMENTS_INVALIDES` | `INVALID_ARGUMENTS` |  | interne |  |
| `argv` | `argv` |  | interne |  |
| `arriere` | `backslashed` |  | interne | fusion : même sens que antislash |
| `attendu` | `expected` |  | interne | fusion : accord avec attendues, attendus |
| `ATTENDU_FORMAT` | `EXPECTED_FORMAT` |  | interne |  |
| `attendu_impl` | `expected_implementer` |  | interne |  |
| `attendu_red` | `expected_test_writer` |  | interne |  |
| `attendues` | `expected` |  | interne | fusion : accord avec attendu, attendus |
| `attendus` | `expected` |  | interne | fusion : accord avec attendu, attendues |
| `attendus` | `expected_presets` | `tools/tests/test_durees.py::step_defects` | interne |  |
| `attendus` | `all_expected` | `tools/tests/test_porte_fichiers.py::FrozenFilesDetected.test_C10_tous_les_changements_ensemble_tries` | interne |  |
| `au_plus` | `at_most` |  | interne |  |
| `aucune` | `no_reference` |  | interne |  |
| `_AUTORISE` | `_ALLOWED` |  | interne |  |
| `autorise` | `allowed` |  | interne |  |
| `autre` | `other` |  | interne |  |
| `AUTRE_GRAINE` | `OTHER_SEED` |  | interne |  |
| `AUTRE_SYSTEME` | `OTHER_SYSTEM` |  | interne |  |
| `autres` | `others` |  | interne |  |
| `avant` | `before` |  | interne |  |
| `avant_toute_table` | `before_any_table` |  | interne |  |
| `avec` | `with_options` |  | interne |  |
| `avec` | `with_value` | `tools/tests/test_campagne.py::History.test_C10_historique_refuse` | interne |  |
| `avec` | `with_short_name` | `tools/tests/test_garde_invariants.py::WindowsInvariants.test_P_nom_court_dans_le_depot_refuse` | interne |  |
| `avec` | `with_cut_segment` | `tools/tests/test_garde_segments_coupes.py` | interne |  |
| `avec` | `with_commands` | `tools/tests/test_style_selections.py` | interne |  |
| `avec_argument` | `with_argument` |  | interne |  |
| `avec_bash` | `with_bash` |  | interne |  |
| `b` | `b` |  | interne |  |
| `banc` | `bench` |  | interne |  |
| `basculer` | `switch` |  | interne |  |
| `BASE` | `BASE` |  | interne |  |
| `base` | `base` |  | interne |  |
| `arguments.base` | `base` |  | visible |  |
| `baseline` | `baseline` |  | interne |  |
| `BASELINE_EXEMPLE` | `EXAMPLE_BASELINE` |  | interne |  |
| `bash` | `bash` |  | interne |  |
| `benchmarks` | `benchmarks` |  | interne |  |
| `BibliothequeC` | `CRuntimeLibrary` |  | interne |  |
| `BIEN_FORMATES` | `WELL_FORMATTED` |  | interne |  |
| `bits` | `bits` |  | interne |  |
| `bloc` | `block` |  | interne |  |
| `bloc_hooks` | `hooks_block` |  | interne |  |
| `BlocageA5` | `A5Guard` |  | interne |  |
| `BlocageS10` | `S10Guard` |  | interne |  |
| `blocs` | `blocks` |  | interne |  |
| `blocs_de_premier_niveau` | `top_level_blocks` |  | interne |  |
| `bon` | `valid_hash` | `tools/tests/test_campagne.py` | interne |  |
| `bon` | `valid` | `tools/tests/test_porte_tests.py` | interne |  |
| `borne` | `limit` |  | interne | fusion : même sens que limite |
| `borne` | `with_directory` | `tools/tests/test_garde_noms_seuls.py` | interne | T1.1 (R5) |
| `BRANCHE` | `BRANCH` |  | interne |  |
| `branche` | `branch` |  | interne |  |
| `arguments.branche` | `branch` |  | visible |  |
| `branche_courante` | `current_branch` |  | interne |  |
| `branche_initiale` | `initial_branch` |  | interne |  |
| `brique` | `brick` |  | interne |  |
| `briques` | `bricks` |  | interne |  |
| `brouillon` | `draft` |  | interne |  |
| `BRUIT` | `NOISE` |  | interne |  |
| `brut` | `raw` |  | interne | fusion : accord avec brute |
| `brute` | `raw` |  | interne | fusion : accord avec brut |
| `build` | `build` |  | interne | fusion : même sens que construction |
| `arguments.build` | `build` |  | visible | fusion : même sens que construction |
| `builds` | `builds` |  | interne |  |
| `c` | `c` |  | interne |  |
| `C4_AUTORISEES` | `C4_ALLOWED` |  | interne |  |
| `ca` | `campaign_tool` |  | interne |  |
| `cache` | `cache` |  | interne |  |
| `calcul` | `computed` |  | interne |  |
| `CalculDuProjet` | `ProjectComputation` |  | interne |  |
| `_Campagne` | `_Campaign` |  | interne |  |
| `campagne` | `campaign` |  | interne |  |
| `CampagneConforme` | `PassingCampaign` |  | interne |  |
| `campagnes` | `campaigns` |  | interne |  |
| `CAMPAGNES_DE_REFERENCE` | `REFERENCE_CAMPAIGNS` |  | interne |  |
| `CampagnesARegarder` | `CampaignsToReview` |  | interne |  |
| `CampagnesConformes` | `PassingCampaigns` |  | interne |  |
| `candidat` | `candidate` |  | interne |  |
| `candidats` | `candidates` |  | interne |  |
| `capturer` | `capture` |  | interne |  |
| `caractere` | `character` |  | interne |  |
| `CAS` | `CASES` |  | interne |  |
| `cas` | `case` |  | interne |  |
| `cas` | `cases` | `apps/headless/tests/test_acceptation.py::Acceptance.test_C3_contre_epreuve` | interne |  |
| `subTest(cas` | `case` | `tools/tests/` | interne |  |
| `cas` | `cases` | `tools/tests/test_campagne.py::History.test_C10_historique_refuse` | interne |  |
| `cas` | `cases` | `tools/tests/test_garde_fonctions.py` | interne |  |
| `cas` | `cases` | `tools/tests/test_garde_implementeur.py` | interne |  |
| `cas` | `cases` | `tools/tests/test_garde_interpreteur.py` | interne |  |
| `cas` | `cases` | `tools/tests/test_garde_redacteur.py` | interne |  |
| `cas` | `cases` | `tools/tests/test_garde_refus.py` | interne |  |
| `cas` | `cases` | `tools/tests/test_garde_windows.py` | interne |  |
| `cas` | `cases` | `tools/tests/test_mesure_instructions.py` | interne |  |
| `cas` | `cases` | `tools/tests/test_perimetre.py` | interne |  |
| `cas` | `cases` | `tools/tests/test_porte_fichiers.py` | interne |  |
| `cas` | `cases` | `tools/tests/test_porte_tests.py` | interne |  |
| `cas` | `cases` | `tools/tests/test_style_reglages.py` | interne |  |
| `cas` | `cases` | `tools/tests/test_style_selections.py` | interne |  |
| `cas_core` | `core_case` |  | interne |  |
| `CasLimites` | `EdgeCases` |  | interne |  |
| `casse` | `random_case` |  | interne | fusion : même sens que casse_aleatoire |
| `casse_aleatoire` | `random_case` |  | interne | fusion : même sens que casse |
| `CeQuiResteLibre` | `WhatStaysUnfrozen` |  | interne |  |
| `champ` | `field` |  | interne |  |
| `champ` | `column` | `tools/campaign.py` | interne |  |
| `CHAMP_COMMIT` | `COMMIT_FIELD` |  | interne |  |
| `CHAMP_EXCEPTIONS` | `EXEMPTIONS_FIELD` |  | interne |  |
| `champs` | `fields` |  | interne |  |
| `champs` | `columns` | `tools/campaign.py` | interne | fusion : même sens que colonnes |
| `_CHAMPS_DE_SERIE` | `_SERIES_FIELDS` |  | interne |  |
| `CHANGEMENTS` | `CHANGES` |  | interne |  |
| `changements` | `changes` |  | interne | fusion : même sens que changes |
| `changements_aleatoires` | `random_changes` |  | interne |  |
| `changer` | `change` |  | interne |  |
| `changes` | `changes` |  | interne | fusion : même sens que changements |
| `changes` | `changed_count` | `tools/campaign.py::_compare_states` | interne |  |
| `changes` | `changes_text` | `tools/campaign.py::_conditions_section` | interne |  |
| `.changes` | `changes` | `tools/campaign.py::_conditions_section` | interne | fusion : même sens que changements |
| `check_porte2` | `check_gate` |  | visible |  |
| `chemin` | `path` |  | interne |  |
| `chemin_canonique` | `canonical_path` |  | interne |  |
| `CHEMIN_CI` | `CI_PATH` |  | interne |  |
| `chemin_dans_depot` | `path_in_repository` |  | interne |  |
| `_chemin_dans_une_racine` | `_path_in_root` |  | interne |  |
| `_chemin_git_precis` | `_is_precise_git_path` |  | interne |  |
| `chemin_normalise` | `normalized_path` |  | interne |  |
| `chemin_relatif` | `random_relative_path` |  | interne |  |
| `CHEMINS` | `PATHS` |  | interne |  |
| `chemins` | `paths` |  | interne |  |
| `chemins` | `search_path` | `tools/tests/test_campagne.py::CampaignsToReview.test_C12_ligne_de_commande` | interne |  |
| `chiffres` | `digits` |  | interne |  |
| `choix` | `choice` |  | interne |  |
| `_chronometrer` | `_measure_speed` |  | interne |  |
| `chute` | `fall_states` |  | interne |  |
| `CI_CONFORME` | `VALID_CI` |  | interne |  |
| `cible` | `head` |  | interne | fusion : même sens que courant, tete |
| `arguments.cible` | `head` |  | visible | fusion : même sens que courant, tete |
| `cible` | `target` | `tools/tests/` | interne |  |
| `CIBLES` | `TARGETS` |  | interne |  |
| `cibles` | `targets` |  | interne |  |
| `CIBLES_COMPILEES` | `COMPILED_TARGETS` |  | interne |  |
| `CIBLES_LIEES` | `LINKED_TARGETS` |  | interne |  |
| `citation` | `quoted_token` |  | interne | fusion : même sens que jeton_cite |
| `cite` | `quoted` |  | interne |  |
| `cite` | `is_quoted` | `tools/tests/test_garde_implementeur.py` | interne |  |
| `cite_obtenu` | `actual_quoted` |  | interne |  |
| `cite_texte` | `quoted_text` |  | interne |  |
| `citer` | `quote` |  | interne |  |
| `citer` | `must_quote` | `tools/tests/test_garde_windows.py` | interne |  |
| `CIWindows` | `CiWindows` |  | interne |  |
| `CLANG_FORMAT` | `CLANG_FORMAT` |  | interne |  |
| `cle` | `key` |  | interne |  |
| `CLES` | `KEYS` |  | interne |  |
| `cles` | `keys` |  | interne |  |
| `cls` | `cls` |  | interne |  |
| `CMAKE` | `CMAKE` |  | interne |  |
| `cmake` | `cmake` |  | interne |  |
| `CODE` | `CODE` |  | interne |  |
| `_code` | `_code` |  | interne |  |
| `code` | `code` |  | interne |  |
| `CODE_A_REGARDER` | `CODE_TO_REVIEW` |  | interne |  |
| `CODE_AUTORISE` | `CODE_ALLOWED` |  | interne |  |
| `CODE_CONFORME` | `CODE_PASSED` |  | interne |  |
| `CODE_ERREUR` | `CODE_ERROR` |  | interne |  |
| `CODE_IMPOSSIBLE` | `CODE_IMPOSSIBLE` |  | interne |  |
| `CODE_MANQUEMENT` | `CODE_FAILED` |  | interne | fusion : même sens que CODE_NON_CONFORME |
| `CODE_NON_CONFORME` | `CODE_FAILED` |  | interne | fusion : même sens que CODE_MANQUEMENT |
| `CODE_REFUSE` | `CODE_REJECTED` |  | interne |  |
| `CODES` | `CODES` |  | interne |  |
| `codes_presents` | `codes_found` |  | interne |  |
| `colonnes` | `columns` |  | interne | fusion : même sens que champs |
| `commande` | `command` |  | interne |  |
| `commande` | `subparser` | `tools/check_gate.py::_parse_arguments` | interne |  |
| `commande` | `subparser` | `tools/check_style.py::_parse_arguments` | interne |  |
| `commande` | `subparser` | `tools/measure_instructions.py::_parse_arguments` | interne |  |
| `_commande_comparer` | `_compare_command` |  | interne |  |
| `_commande_format` | `_format_command` |  | interne |  |
| `_commande_inclusions` | `_includes_command` |  | interne |  |
| `_commande_mesurer` | `_measure_command` |  | interne |  |
| `_commande_porte` | `_gate_command` |  | interne |  |
| `_commande_tests` | `_tests_command` |  | interne |  |
| `_commande_tidy` | `_tidy_command` |  | interne |  |
| `CommandeInclusions` | `IncludesCommand` |  | interne |  |
| `COMMANDES` | `COMMANDS` |  | interne |  |
| `commandes` | `commands` |  | interne |  |
| `COMMANDES_AUTORISEES` | `ALLOWED_COMMANDS` |  | interne |  |
| `COMMANDES_C4` | `C4_COMMANDS` |  | interne |  |
| `commandes_de_compilation` | `build_commands` |  | interne |  |
| `COMMANDES_REFUSEES` | `REJECTED_COMMANDS` |  | interne |  |
| `CommandesDuRedacteur` | `TestWriterCommands` |  | interne |  |
| `CommandesImplementeur` | `ImplementerCommands` |  | interne |  |
| `CommandeTidy` | `TidyCommand` |  | interne |  |
| `commit` | `commit` |  | interne |  |
| `commit_court` | `short_commit` |  | interne |  |
| `commun` | `common` |  | visible |  |
| `commune` | `shared` |  | interne |  |
| `communs` | `common_values` |  | interne |  |
| `Comparaison` | `Comparison` |  | interne |  |
| `Comparaison` | `ComparisonTests` | `tools/tests/test_mesure_instructions.py` | interne |  |
| `comparaison` | `comparison` |  | interne |  |
| `ComparaisonDesTests` | `ComparisonOfTests` |  | interne |  |
| `ComparaisonTests` | `TestComparison` |  | interne |  |
| `comparer` | `compare` |  | interne |  |
| `_comparer_les_etats` | `_compare_states` |  | interne |  |
| `comparer_tests` | `compare_tests` |  | interne |  |
| `compares` | `compared_count` |  | interne |  |
| `compilateur` | `compiler` |  | visible |  |
| `compilateur` | `compiler_name` | `tools/campaign.py` | interne |  |
| `.compilateur` | `compiler` | `tools/campaign.py` | visible |  |
| `Mesure(compilateur` | `compiler` | `tools/campaign.py` | visible |  |
| `Mesure.compilateur` | `compiler` | `tools/campaign.py` | visible |  |
| `_Campagne.compilateur` | `compiler` | `tools/campaign.py` | visible |  |
| `ca.compilateur` | `compiler_name` | `tools/tests/` | interne |  |
| `compilation` | `build_text` | `tools/campaign.py::_conditions_section` | interne |  |
| `compilation` | `build_index` | `tools/tests/test_mesure_instructions.py` | interne |  |
| `compilation` | `compile_tokens` | `tools/tests/test_options.py` | interne |  |
| `compilation` | `build_step` | `tools/tests/test_mesure_instructions.py::CiStep.test_C19_controle_du_controle` | interne | T1.1 (R3) |
| `compilations` | `build_indices` | `tools/tests/test_mesure_instructions.py` | interne |  |
| `_compiler` | `_build` |  | interne |  |
| `.compiler` | `compile` | `tools/tests/` | interne |  |
| `compiler` | `build_command` | `tools/tests/test_campagne.py` | interne |  |
| `_compiles` | `_compiled` |  | interne |  |
| `COMPTE` | `COUNT` |  | interne |  |
| `compte` | `count` |  | interne | fusion : même sens que nombre |
| `_compter` | `_count_text` |  | interne |  |
| `comptes` | `counts` |  | interne | fusion : même sens que nombres |
| `conclusion` | `conclusion` |  | interne |  |
| `condition` | `condition` |  | interne |  |
| `condition_admise` | `is_allowed_condition` |  | interne |  |
| `CONDITION_MATRICE` | `MATRIX_CONDITION` |  | interne |  |
| `CONDITION_PORTE` | `GATE_CONDITION` |  | interne |  |
| `CONDITIONS_COMMUNES` | `COMMON_CONDITIONS` |  | interne |  |
| `CONDITIONS_DE_JOB` | `JOB_CONDITIONS` |  | interne |  |
| `conditions_du_job` | `job_conditions` |  | interne |  |
| `CONDITIONS_LINUX` | `LINUX_CONDITIONS` |  | interne |  |
| `ConditionsCI` | `CiConditions` |  | interne |  |
| `_config_git_vide` | `_empty_git_config` |  | interne |  |
| `CONFIGURATION` | `CONFIGURATION` |  | interne |  |
| `configuration` | `configuration` |  | interne |  |
| `CONFIGURATIONS` | `CONFIGURATIONS` |  | interne |  |
| `configurations` | `configurations` |  | interne |  |
| `configurer` | `configure` |  | interne |  |
| `configurer` | `configure_command` | `tools/tests/test_campagne.py` | interne |  |
| `conforme` | `passed` |  | interne | fusion : même sens que reussi |
| `conformes` | `matching` |  | interne |  |
| `connus` | `known` |  | interne |  |
| `conseil` | `advice` |  | interne | fusion : même sens que suite |
| `CONSEIL_FULL_DIFF` | `FULL_DIFF_ADVICE` |  | interne |  |
| `_conseil_full_diff` | `_full_diff_is_cause` |  | interne |  |
| `CONSEIL_GENERAL` | `GENERAL_ADVICE` |  | interne |  |
| `ConseilFullDiff` | `FullDiffAdvice` |  | interne |  |
| `constat` | `finding` |  | interne |  |
| `CONSTRUCTION` | `BUILD` |  | interne |  |
| `construction` | `build` |  | interne | fusion : même sens que build |
| `_construire_et_lancer` | `_build_and_run` |  | interne |  |
| `contenu` | `content` |  | interne |  |
| `contenu` | `shows_content` | `tools/hooks/guard_paths.py::_recursive_search_in_segment` | interne |  |
| `contenu` | `content` | `tools/tests/test_campagne.py` | interne |  |
| `contenus` | `contents` |  | interne |  |
| `_controler_outils` | `_check_tools` |  | interne |  |
| `copie` | `copy` |  | interne |  |
| `core` | `core` |  | interne |  |
| `corps` | `body` |  | interne |  |
| `correspond` | `matches` |  | interne |  |
| `_correspond_segments` | `_segments_match` |  | interne |  |
| `_correspond_un` | `_matches_any` |  | interne |  |
| `cote` | `side` |  | interne |  |
| `coupe` | `cut_segment` |  | interne |  |
| `courant` | `head` |  | interne | fusion : même sens que cible, tete |
| `courant` | `current` | `tools/tests/test_ci.py` | interne | fusion : accord avec courante ; T1.1 (R2) |
| `arguments.courant` | `head` |  | visible | fusion : même sens que cible, tete |
| `courante` | `current` |  | interne | fusion : accord avec courant |
| `courbe` | `curly` |  | interne |  |
| `court` | `short` |  | interne |  |
| `courts` | `short_name_paths` |  | interne |  |
| `cp` | `gate_tool` |  | interne |  |
| `CPP` | `CPP` |  | interne |  |
| `creer` | `create` |  | interne |  |
| `critere` | `criterion` |  | interne |  |
| `CTEST` | `CTEST` |  | interne |  |
| `ctest` | `ctest` |  | interne |  |
| `ctrl_c` | `ctrl_c` |  | interne |  |
| `cwd` | `cwd` |  | interne |  |
| `CWDS` | `CWDS` |  | interne |  |
| `CXX` | `CXX` |  | interne |  |
| `CXX_FRONTEND` | `CXX_FRONTEND` |  | interne |  |
| `CXX_ID` | `CXX_ID` |  | interne |  |
| `d` | `d` |  | interne |  |
| `dans_une_table` | `inside_a_table` |  | interne |  |
| `date` | `date` |  | interne |  |
| `DATE_FIXE` | `FIXED_DATE` |  | interne |  |
| `debug` | `debug` |  | interne |  |
| `debut` | `start` |  | interne | fusion : même sens que depart |
| `debut` | `start_position` | `tools/campaign.py::_run` | interne |  |
| `debut` | `beginning` | `tools/campaign.py::_threads_text` | interne |  |
| `debut` | `verdict_start` | `tools/tests/test_campagne.py::PureFunctions` | interne |  |
| `debut` | `beginning` | `tools/tests/test_campagne.py::PureFunctions.test_C9_lignes_refusees` | interne |  |
| `debut` | `beginning` | `tools/tests/test_mesure_instructions.py` | interne |  |
| `debut_du_journal` | `log_start` |  | interne |  |
| `_decider` | `_decide` |  | interne |  |
| `decider` | `decide` |  | interne |  |
| `Decision` | `Decision` |  | interne |  |
| `decision` | `decision` |  | interne |  |
| `DeclarationDesBlocages` | `GuardDeclaration` |  | interne |  |
| `decouper` | `split` |  | interne |  |
| `defaut` | `default` |  | interne |  |
| `defauts` | `defects` |  | interne |  |
| `defauts_agent` | `agent_defects` |  | interne |  |
| `defauts_ci` | `ci_defects` |  | interne |  |
| `defauts_conditions` | `condition_defects` |  | interne |  |
| `defauts_cout` | `cost_defects` |  | interne |  |
| `defauts_delais` | `timeout_defects` |  | interne |  |
| `defauts_etapes` | `step_defects` |  | interne |  |
| `defauts_jobs` | `job_defects` |  | interne |  |
| `defauts_marqueurs` | `marker_defects` |  | interne |  |
| `defauts_presets` | `preset_defects` |  | interne |  |
| `defauts_structure_agent` | `agent_structure_defects` |  | interne |  |
| `defauts_structure_skill` | `skill_structure_defects` |  | interne |  |
| `defauts_windows` | `windows_defects` |  | interne |  |
| `definition` | `definition` |  | interne |  |
| `definition_synthetique` | `synthetic_definition` |  | interne |  |
| `definitions` | `definitions` |  | interne |  |
| `dehors` | `outside` |  | interne |  |
| `DELAI` | `TIMEOUT` |  | interne |  |
| `delai` | `timeout` |  | interne |  |
| `delai` | `timeout` | `tools/tests/common.py` | interne |  |
| `DELAI_S` | `TIMEOUT_S` |  | interne |  |
| `DelaiParBrique` | `BrickTestTimeout` |  | interne |  |
| `delais_du_job` | `job_timeouts` |  | interne |  |
| `demande` | `requested` |  | interne |  |
| `demander` | `query` |  | interne | fusion : même sens que requete |
| `depart` | `start` | `tools/campaign.py::_run` | interne | fusion : même sens que debut |
| `depart` | `start` | `tools/campaign.py::run_campaign` | interne | fusion : même sens que debut |
| `depot` | `repository` |  | interne |  |
| `arguments.depot` | `repository` |  | visible |  |
| `DepotGit` | `GitRepository` |  | interne |  |
| `depuis` | `since` |  | interne |  |
| `depuis_racine` | `from_root` |  | interne |  |
| `derange` | `disturbed` |  | interne |  |
| `dernier` | `last` |  | interne |  |
| `dernier` | `last` | `tools/campaign.py::_threads_text` | interne |  |
| `dernier_reglage` | `last_settings` |  | interne |  |
| `_derniere_ligne` | `_last_line` |  | interne |  |
| `descendant` | `descendant` |  | interne |  |
| `description` | `description` |  | interne |  |
| `detail` | `detail` |  | interne | fusion : même sens que precision |
| `deux_points` | `colon` |  | interne |  |
| `deux_sens` | `both_bases` |  | interne |  |
| `differences` | `differences` |  | interne | fusion : même sens que ecarts |
| `differentes` | `different` |  | interne |  |
| `_dire_l_ecart` | `_difference_text` |  | interne |  |
| `dire_l_echec` | `failure_text` |  | interne |  |
| `_dire_le_commit` | `_commit_text` |  | interne |  |
| `directive` | `directive` |  | interne |  |
| `_DIRECTIVE_INCLUDE` | `_INCLUDE_DIRECTIVE` |  | interne |  |
| `disparus` | `missing` |  | interne | fusion : même sens que absente, manquants |
| `donnees` | `data` |  | interne | fusion : même sens que objet, octets |
| `donnees` | `data` | `tools/check_gate.py::read_ctest_tests` | interne | fusion : même sens que objet, octets |
| `dossier` | `directory` |  | interne |  |
| `DOSSIER_FICHES` | `NOTES_DIRECTORY` |  | interne |  |
| `dossier_neuf` | `fresh_directory` |  | interne |  |
| `DOSSIER_OUTILS` | `TOOLS_DIRECTORY` |  | interne |  |
| `_DOSSIER_OUTILS` | `_TOOLS_DIRECTORY` |  | interne |  |
| `dossier_precis` | `precise_directory` |  | interne |  |
| `DOSSIER_TESTS` | `TESTS_DIRECTORY` |  | interne |  |
| `dossiers` | `directories` |  | interne |  |
| `_duree` | `_duration_text` |  | interne |  |
| `duree` | `duration` |  | interne |  |
| `duree_compilation` | `build_duration` |  | interne |  |
| `DureeDesTests` | `TestDuration` |  | interne |  |
| `DUREES` | `DURATIONS` |  | interne |  |
| `durees` | `durations` |  | interne |  |
| `e` | `e` |  | interne |  |
| `ecart` | `difference` |  | interne |  |
| `ecart` | `difference_text` | `apps/headless/tests/test_acceptation.py` | interne |  |
| `ecart` | `difference` | `tools/campaign.py::_difference_text` | interne |  |
| `ecarts` | `differences` |  | interne | fusion : même sens que differences |
| `ecarts` | `difference_count` | `tools/tests/test_debug_release.py::MathFunctions.test_C12_bloc_2` | interne | T1.1 (R5) : le nombre seul ; la liste, dans la même méthode, reste `differences` |
| `echappee` | `escaped` |  | interne |  |
| `_echec` | `_failure_reason` |  | interne |  |
| `_echec` | `_failure` | `tools/tests/test_debug_release.py` | interne |  |
| `_echecs` | `_failures` |  | interne |  |
| `echecs` | `failures` |  | interne |  |
| `Ecran` | `Screen` |  | interne |  |
| `ecran` | `screen` |  | interne |  |
| `_ecrire` | `_write_line` |  | interne |  |
| `ecrire` | `write_files` |  | interne |  |
| `ecrire_commit` | `print_commit` |  | interne |  |
| `ecrire_historique` | `history_text` |  | interne |  |
| `ecrire_json` | `write_json` |  | interne |  |
| `ecrire_mesures` | `measurements_text` |  | interne |  |
| `_ecrire_refus` | `_write_rejection` |  | interne |  |
| `ecrit` | `written` |  | interne |  |
| `ecrit` | `written` | `tools/campaign.py::_Campaign.without_directories` | interne |  |
| `ecriture` | `random_spelling` |  | interne |  |
| `ecriture_equivalente` | `equivalent_spelling` |  | interne |  |
| `ecritures` | `spellings` |  | interne |  |
| `ecritures_source` | `source_spellings` |  | interne |  |
| `EcrituresImplementeur` | `ImplementerWrites` |  | interne |  |
| `edition_de_liens` | `link_flags` |  | interne |  |
| `egal` | `equals` |  | interne |  |
| `element` | `item` |  | interne |  |
| `elements` | `items` |  | interne |  |
| `_empreinte` | `_fingerprint` |  | interne |  |
| `en_ligne` | `inline_items` |  | interne |  |
| `en_plus` | `extra` |  | interne | fusion : même sens que supplement |
| `_en_tete` | `_front_matter` |  | interne |  |
| `en_tete` | `is_header` |  | interne |  |
| `en_tete` | `front_matter_of` | `tools/tests/test_agents.py` | interne | T1.1 (R1) |
| `en_tete` | `front_matter_of` | `tools/tests/test_agents_textes.py` | interne | T1.1 (R1) |
| `EN_TETE_PRIVE` | `PRIVATE_HEADER` |  | interne |  |
| `en_tete_t03` | `t03_front_matter` |  | interne |  |
| `energie` | `energy` |  | interne |  |
| `enfant` | `child_program` |  | interne |  |
| `enrichie` | `enriched` |  | interne |  |
| `entete` | `front_matter` |  | interne |  |
| `entiers` | `integers` |  | interne |  |
| `entouree` | `wrapped` |  | interne |  |
| `entree` | `hook_input` |  | interne |  |
| `executer(entree` | `stdin` |  | interne |  |
| `lancer_python(entree` | `stdin` |  | interne |  |
| `entree` | `raw_input` | `tools/hooks/guard_paths.py::_main` | interne |  |
| `entree` | `raw_input` | `tools/hooks/guard_paths.py::main` | interne |  |
| `entree` | `stdin` | `tools/tests/common.py` | interne |  |
| `entree` | `hook_stdin` | `tools/tests/common.py::call_main` | interne | fusion : même sens que entree_hook |
| `entree` | `tool_input` | `tools/tests/test_garde_implementeur.py` | interne | fusion : même sens que entree_outil |
| `entree` | `full_input` | `tools/tests/test_garde_proprietes.py` | interne |  |
| `entree` | `tool_input` | `tools/tests/test_garde_redacteur.py` | interne | fusion : même sens que entree_outil |
| `entree` | `raw_input` | `tools/tests/test_garde_refus.py` | interne |  |
| `entree` | `tool_input` | `tools/tests/test_garde_windows.py` | interne | fusion : même sens que entree_outil |
| `entree` | `raw_path` | `tools/tests/test_perimetre.py` | interne |  |
| `ENTREE_FORMAT` | `FORMAT_INPUT` |  | interne |  |
| `entree_hook` | `hook_stdin` |  | interne | fusion : même sens que entree |
| `entree_outil` | `tool_input` |  | interne | fusion : même sens que entree |
| `entree_outil` | `tool_input_for` | `tools/tests/test_garde_windows.py` | interne |  |
| `entrees` | `inputs` |  | interne |  |
| `entrees` | `entries` | `tools/tests/common.py::CMakeProject.cache` | interne |  |
| `ENTREES_ILLISIBLES` | `UNREADABLE_INPUTS` |  | interne |  |
| `_env` | `_env` |  | interne |  |
| `env` | `env` |  | interne |  |
| `environ` | `environ` |  | interne |  |
| `environnement` | `environment` |  | interne |  |
| `_erreur` | `_write_error` |  | interne |  |
| `erreur` | `error` |  | interne |  |
| `.erreur` | `error_output` | `tools/tests/` | interne |  |
| `erreur` | `error_output` | `tools/tests/common.py` | interne |  |
| `erreur` | `error_output` | `tools/tests/test_mesure_instructions.py` | interne |  |
| `_ERREUR_IMPORT` | `_IMPORT_ERROR` |  | interne |  |
| `erreur_octets` | `error_bytes` |  | interne |  |
| `ErreurCampagne` | `CampaignError` |  | interne |  |
| `ErreurConfiguration` | `ConfigurationError` |  | interne |  |
| `ErreurMesure` | `MeasurementError` |  | interne |  |
| `erreurs` | `errors` |  | interne |  |
| `ErreurStyle` | `StyleError` |  | interne |  |
| `essai` | `attempt` |  | interne |  |
| `Essais` | `CampaignTestCase` |  | interne |  |
| `_ESSAIS` | `_ATTEMPTS` |  | interne |  |
| `essayer` | `try_case` | `tools/tests/test_campagne.py` | interne |  |
| `_est_absolu` | `_is_absolute` |  | interne |  |
| `est_ancetre` | `is_ancestor` |  | interne |  |
| `est_ancetre_de_sources` | `is_source_ancestor` |  | interne |  |
| `_est_gele` | `_is_frozen` |  | interne |  |
| `est_msvc` | `is_msvc` |  | interne |  |
| `est_nom_court` | `is_short_name` |  | interne |  |
| `est_protege` | `is_frozen` |  | interne |  |
| `est_source` | `is_source` |  | interne |  |
| `etape` | `stage` |  | interne |  |
| `etape` | `step` | `tools/tests/test_ci_conditions.py` | interne | T1.1 (R4) |
| `etape` | `step` | `tools/tests/test_ci_windows.py` | interne | T1.1 (R4) |
| `etape` | `step` | `tools/tests/test_durees.py` | interne | T1.1 (R4) |
| `etape` | `step` | `tools/tests/test_mesure_instructions.py` | interne | T1.1 (R4) |
| `etape_active` | `is_active_step` |  | interne |  |
| `etape_linux` | `linux_step` |  | interne |  |
| `etape_windows` | `windows_step` |  | interne |  |
| `EtapeDeCI` | `CiStep` |  | interne |  |
| `ETAPES` | `STEPS` |  | interne |  |
| `etapes` | `steps` |  | interne |  |
| `ETAPES_INTEGRITE` | `INTEGRITY_STEPS` |  | interne |  |
| `_Etat` | `_RepositoryState` |  | interne |  |
| `etat` | `state` |  | interne |  |
| `ETAT_INITIAL` | `INITIAL_STATE` |  | interne |  |
| `ETATS` | `STATES` |  | interne |  |
| `etats` | `states` |  | interne |  |
| `etats_finaux` | `final_states` |  | interne |  |
| `etiquettes` | `labels` |  | interne |  |
| `evenements` | `events` |  | interne |  |
| `examiner` | `examine` |  | interne |  |
| `_examiner_chemin` | `_examine_path` |  | interne |  |
| `_examiner_commande` | `_examine_implementer_command` |  | interne |  |
| `_examiner_commande_redacteur` | `_examine_test_writer_command` |  | interne |  |
| `examines` | `examined` |  | interne |  |
| `_exc` | `_exc` |  | interne |  |
| `exc` | `exc` |  | interne |  |
| `EXCEPTIONS` | `EXEMPTIONS` |  | interne |  |
| `Exceptions` | `Exemptions` |  | interne |  |
| `exceptions` | `exemptions` |  | interne |  |
| `exceptions_bloc` | `block_exemptions` |  | interne |  |
| `exceptions_en_ligne` | `inline_exemptions` |  | interne |  |
| `exclus` | `excluded` |  | interne |  |
| `EXCLUSION` | `EXCLUSION` |  | interne |  |
| `exclusion` | `exclusion` |  | interne |  |
| `executer` | `execute` |  | interne |  |
| `Execution` | `Execution` |  | interne |  |
| `execution` | `execution` |  | interne |  |
| `EXEMPLE_CONFORME` | `VALID_EXAMPLE` |  | interne |  |
| `exemples` | `examples` |  | interne |  |
| `expression` | `expression` |  | interne |  |
| `EXTENSIONS` | `EXTENSIONS` |  | interne |  |
| `EXTENSIONS_CPP` | `CPP_EXTENSIONS` |  | interne |  |
| `_EXTENSIONS_EN_TETE` | `_HEADER_EXTENSIONS` |  | interne |  |
| `f` | `f` |  | interne |  |
| `fausse_horloge` | `use_fake_clock` |  | interne |  |
| `fautes` | `faulty` |  | interne |  |
| `fautive` | `faulty_line` |  | interne |  |
| `fautives` | `faulty_lines` |  | interne |  |
| `FAUX` | `FAKE` |  | interne |  |
| `faux` | `wrong` |  | interne |  |
| `FAUX_BANC` | `FAKE_BENCHMARK` |  | interne |  |
| `FAUX_CMAKE` | `FAKE_CMAKE` |  | interne |  |
| `FAUX_VALGRIND` | `FAKE_VALGRIND` |  | interne |  |
| `FICHE` | `NOTE` |  | interne |  |
| `fiche` | `note` |  | interne |  |
| `arguments.fiche` | `note` |  | visible |  |
| `fichier` | `file` |  | interne |  |
| `fichier` | `replaced_file` | `tools/tests/test_campagne.py` | interne |  |
| `fichier` | `file` | `tools/tests/test_campagne.py::CampaignTestCase.calls` | interne |  |
| `fichier` | `file` | `tools/tests/test_campagne.py::fake_clock` | interne |  |
| `fichier_de_reference` | `reference_file` |  | interne | fusion : même sens que reference |
| `fichiers` | `files` |  | interne |  |
| `fichiers_modifies` | `modified_files` |  | interne |  |
| `fichiers_suivis` | `tracked_files` |  | interne |  |
| `FichiersGelesDetectes` | `FrozenFilesDetected` |  | interne |  |
| `fin` | `end` |  | interne |  |
| `fin` | `exit_request` | `tools/tests/test_campagne.py` | interne | fusion : même sens que sortie |
| `fin` | `deadline` | `tools/tests/test_campagne.py::CampaignsToReview.test_C12_interruption` | interne |  |
| `fin` | `random_ending` | `tools/tests/test_garde_mots_nus.py` | interne |  |
| `fin_precedente` | `previous_end` |  | interne |  |
| `fini` | `completed` | `tools/campaign.py::_run` | interne |  |
| `fins` | `strip_endings` |  | interne |  |
| `_flux` | `_stream` |  | interne |  |
| `flux` | `stream` |  | interne |  |
| `_flux_en_utf8` | `_use_utf8_streams` |  | interne |  |
| `fma` | `fma` |  | interne |  |
| `fonction` | `function` |  | interne |  |
| `FonctionA5` | `A5Function` |  | interne |  |
| `FONCTIONS` | `FUNCTIONS` |  | interne |  |
| `FonctionS10` | `S10Function` |  | interne |  |
| `FONCTIONS_ETAT` | `STATUS_FUNCTIONS` |  | interne |  |
| `FonctionsDeChemin` | `PathFunctions` |  | interne |  |
| `FonctionsMathematiques` | `MathFunctions` |  | interne |  |
| `FonctionsPures` | `PureFunctions` |  | interne |  |
| `FonctionsSources` | `SourceFunctions` |  | interne |  |
| `Formatage.format` | `run_format` | `tools/tests/test_style_format.py` | interne |  |
| `self.format` | `run_format` | `tools/tests/test_style_format.py` | interne |  |
| `ReglagesHorsRacine.format` | `run_format` | `tools/tests/test_style_reglages.py` | interne |  |
| `self.format` | `run_format` | `tools/tests/test_style_reglages.py` | interne |  |
| `Formatage` | `Formatting` |  | interne |  |
| `forme` | `form` |  | interne |  |
| `_forme_simple` | `_simple_form` |  | interne |  |
| `forme_simple_windows` | `simple_windows_form` |  | interne |  |
| `_formes` | `_path_forms` |  | interne |  |
| `formes` | `forms` |  | interne |  |
| `FormeSimpleWindows` | `SimpleWindowsForm` |  | interne |  |
| `FormesWindows` | `WindowsForms` |  | interne |  |
| `FOULE` | `CROWD` |  | interne |  |
| `fragment` | `fragment` |  | interne |  |
| `fragments` | `fragments` |  | interne |  |
| `full_diff` | `full_diff` |  | interne |  |
| `fusion` | `merge_base` |  | interne |  |
| `GABARIT` | `TEMPLATE` |  | interne |  |
| `gain` | `gain` |  | interne |  |
| `garde` | `guard` |  | interne |  |
| `garde_fous` | `guardrails` |  | interne |  |
| `gardees` | `kept` |  | interne | fusion : même sens que reste |
| `garder_coupes` | `keep_cut` |  | interne |  |
| `gauche` | `left` |  | interne |  |
| `gele` | `frozen_text` |  | interne |  |
| `gele` | `frozen_path` | `tools/tests/test_garde_refus.py` | interne | T1.1 (R5) |
| `GELE_AVEC_ANTISLASH` | `FROZEN_WITH_BACKSLASH` |  | interne |  |
| `GELES` | `FROZEN` |  | interne |  |
| `GELES_AVEC_CASSE_IGNOREE` | `FROZEN_IGNORING_CASE` |  | interne |  |
| `GENERATEUR` | `GENERATOR` |  | interne |  |
| `generateur` | `random_generator` |  | interne |  |
| `generateur_multi_config` | `is_multi_config_generator` |  | interne |  |
| `GIT` | `GIT` |  | interne |  |
| `_git` | `_git` |  | interne |  |
| `git` | `git` |  | interne |  |
| `git_bash` | `git_bash` |  | interne |  |
| `_git_explicite` | `_is_explicit_git` |  | interne |  |
| `GRAINE` | `SEED` |  | interne |  |
| `_graine` | `_seed` |  | interne |  |
| `graine` | `seed` |  | interne |  |
| `GRAINE_PAR_DEFAUT` | `DEFAULT_SEED` |  | interne |  |
| `_graine_reglee` | `_set_seed` |  | interne |  |
| `GraineCatch2` | `Catch2Seed` |  | interne |  |
| `GraineFixe` | `FixedSeed` |  | interne |  |
| `GraineInvalideOuNormalisee` | `InvalidOrNormalizedSeed` |  | interne |  |
| `GraineRapidCheckZerosDeTete` | `RapidCheckSeedLeadingZeros` |  | interne |  |
| `graines` | `seeds` |  | interne |  |
| `grand` | `large` |  | interne |  |
| `groupe` | `group` |  | interne |  |
| `groupes` | `groups` |  | interne |  |
| `hasard` | `dice` |  | interne | fusion : même sens que alea |
| `HASH` | `HASH` |  | interne |  |
| `hash` | `hash` |  | interne |  |
| `hashs` | `hashes` |  | interne |  |
| `heure` | `time_of_day` |  | interne |  |
| `Historique` | `History` |  | interne |  |
| `historique` | `history` |  | interne |  |
| `hooks` | `hooks` |  | interne |  |
| `hooks_forme_args` | `args_form_hooks` |  | interne |  |
| `hooks_forme_shell` | `shell_form_hooks` |  | interne |  |
| `horloge` | `fake_clock` |  | interne |  |
| `hote` | `host` |  | interne |  |
| `HygieneCI` | `CiHygiene` |  | interne |  |
| `i` | `i` |  | interne |  |
| `I1_AUTORISEES` | `I1_ALLOWED` |  | interne |  |
| `I1_REFUSEES` | `I1_REJECTED` |  | interne |  |
| `identifiant` | `identifier` |  | interne |  |
| `identifiant_tranche` | `slice_id` |  | interne |  |
| `IDENTITE_GIT` | `GIT_IDENTITY` |  | interne |  |
| `ignorer_casse` | `ignore_case` |  | interne |  |
| `illisibles` | `unreadable` |  | interne |  |
| `IMPL` | `IMPLEMENTER` |  | interne |  |
| `IMPL_AUTORISEES` | `IMPLEMENTER_ALLOWED` |  | interne |  |
| `IMPL_REFUSEES` | `IMPLEMENTER_REJECTED` |  | interne |  |
| `implicite` | `is_implicit` |  | interne |  |
| `importer` | `import_tool` |  | interne |  |
| `impossible` | `impossible` |  | interne |  |
| `inclus` | `included` |  | interne |  |
| `INCLUS_INTERDITS` | `FORBIDDEN_INCLUDES` |  | interne |  |
| `inclusions_interdites` | `forbidden_includes` |  | interne |  |
| `indentation` | `indentation` |  | interne |  |
| `indentations` | `indentations` |  | interne |  |
| `index` | `index_files` | `tools/tests/test_options.py` | interne |  |
| `indice` | `index` |  | interne | fusion : même sens que rang |
| `indices` | `indices` |  | interne |  |
| `_info` | `_info` |  | interne |  |
| `informations` | `informations` |  | interne |  |
| `initial` | `initial` |  | interne |  |
| `inscrire` | `register` |  | interne |  |
| `inserees` | `inserted` |  | interne |  |
| `instables` | `unstable` |  | interne |  |
| `_INSTALLATION` | `_INSTALLATION` |  | interne |  |
| `installations` | `install_indices` | `tools/tests/test_mesure_instructions.py` | interne |  |
| `installer` | `built_program` |  | interne |  |
| `INSTANCE` | `INSTANCE` |  | interne |  |
| `instant` | `instant` |  | interne |  |
| `IntegrationCatch2DeRapidCheck` | `RapidCheckCatch2Integration` |  | interne |  |
| `intel` | `intel` |  | interne |  |
| `interdit` | `is_forbidden` |  | interne |  |
| `interdite` | `forbidden_line` |  | interne |  |
| `INTERDITES` | `FORBIDDEN` |  | interne |  |
| `interdites` | `forbidden` |  | interne |  |
| `interdits` | `disallowed` | `tools/tests/test_agents_textes.py` | interne |  |
| `_INTERPRETEUR_AVEC_VERSION` | `_VERSIONED_INTERPRETER` |  | interne |  |
| `INTERPRETEURS` | `INTERPRETERS` |  | interne |  |
| `INVALIDES` | `INVALID` |  | interne |  |
| `INVALIDES_REGLE` | `INVALID_BY_RULE` |  | interne |  |
| `InvariantA5` | `A5Invariant` |  | interne |  |
| `InvariantS10` | `S10Invariant` |  | interne |  |
| `InvariantS12` | `S12Invariant` |  | interne |  |
| `InvariantsDecider` | `DecideInvariants` |  | interne |  |
| `InvariantsImplementeur` | `ImplementerInvariants` |  | interne |  |
| `InvariantsNormalisation` | `NormalizationInvariants` |  | interne |  |
| `InvariantsRedacteur` | `TestWriterInvariants` |  | interne |  |
| `InvariantsRefusParDefaut` | `DefaultRejectionInvariants` |  | interne |  |
| `InvariantsReglages` | `SettingsInvariants` |  | interne |  |
| `InvariantsVerifierFichiers` | `CheckFilesInvariants` |  | interne |  |
| `InvariantsWindows` | `WindowsInvariants` |  | interne |  |
| `InvariantTidy` | `TidyInvariant` |  | interne |  |
| `Issue` | `Outcome` |  | interne |  |
| `_Issue` | `_Outcome` |  | interne |  |
| `issue` | `outcome` |  | interne |  |
| `issue` | `result` | `tools/tests/test_campagne.py::CampaignsToReview.test_C12_ligne_de_commande` | interne | fusion : même sens que resultat |
| `ISSUES` | `OUTCOMES` |  | interne |  |
| `jeton` | `token` |  | interne |  |
| `jeton_cite` | `quoted_token` |  | interne | fusion : même sens que citation |
| `_JETON_COMMANDE` | `_COMMAND_TOKEN` |  | interne |  |
| `jeton_entier` | `whole_token` |  | interne |  |
| `jeton_interdit` | `forbidden_token` |  | interne |  |
| `jetons` | `tokens` |  | interne | fusion : même sens que liste |
| `jetons_de_chemin` | `path_tokens` |  | interne |  |
| `jetons_du_redacteur` | `tokens_for_test_writer` |  | interne |  |
| `_jetons_lies` | `_linked_tokens` |  | interne |  |
| `jetons_lies` | `linked_tokens` |  | interne |  |
| `JetonsDeChemin` | `PathTokens` |  | interne |  |
| `JetonsDuRedacteur` | `TestWriterTokens` |  | interne |  |
| `jeu` | `seed_set` |  | interne |  |
| `job` | `job` |  | interne |  |
| `JOBS` | `JOBS` |  | interne |  |
| `jobs` | `jobs` |  | interne |  |
| `JOBS_ATTENDUS` | `EXPECTED_JOBS` |  | interne |  |
| `_joindre` | `_join` |  | interne |  |
| `_jouer_les_scenarios` | `_run_scenarios` |  | interne |  |
| `jour` | `day` |  | interne |  |
| `journal` | `log` |  | interne |  |
| `json_ctest` | `ctest_json` |  | interne |  |
| `juger` | `judge` |  | interne |  |
| `jusqua` | `until` |  | interne |  |
| `juste` | `valid_history` |  | interne |  |
| `k` | `k` |  | interne |  |
| `l` | `l` |  | interne |  |
| `_lancer` | `_run` |  | interne |  |
| `lancer` | `run` |  | interne |  |
| `lancer` | `run_program` | `apps/headless/tests/test_temoins.py` | interne |  |
| `lancer_python` | `run_python` |  | interne |  |
| `lances` | `launched` |  | interne |  |
| `lances` | `launch_count` | `tools/tests/test_campagne.py::CampaignsToReview.test_C12_interruption` | interne |  |
| `.lances` | `launched` | `tools/tests/test_campagne.py::CampaignsToReview.test_C12_interruption` | interne |  |
| `lanceur` | `launcher` |  | interne |  |
| `lecteur` | `drive` |  | interne | fusion : même sens que tete |
| `lecteur` | `reader` | `tools/campaign.py::read_history` | interne |  |
| `lecture` | `read_decision` |  | interne |  |
| `LECTURE_AUTORISEE` | `ALLOWED_READ` |  | interne |  |
| `LectureEtMesure` | `ReadingAndMeasuring` |  | interne |  |
| `lente` | `slow` |  | interne |  |
| `LETTRES` | `LETTERS` |  | interne |  |
| `lettres` | `letters` |  | interne |  |
| `libre` | `free_path` |  | interne |  |
| `LIBRES` | `UNFROZEN` |  | interne |  |
| `lie` | `linked` |  | interne |  |
| `liens` | `links` |  | interne |  |
| `LIGNE` | `LINE` |  | interne |  |
| `ligne` | `line` |  | interne |  |
| `lignes` | `lines` |  | interne |  |
| `lignes` | `output_lines` | `tools/tests/test_porte_fichiers.py` | interne |  |
| `limite` | `limit` |  | interne | fusion : même sens que borne |
| `linux` | `linux` |  | interne |  |
| `lire` | `read` |  | interne |  |
| `_lire_arguments` | `_parse_arguments` |  | interne | fusion : même sens que _analyser_arguments |
| `lire_arguments` | `parse_arguments` |  | interne |  |
| `lire_champ` | `read_field` |  | interne |  |
| `_lire_colonne` | `_read_column` |  | interne |  |
| `lire_compte` | `read_count` |  | interne |  |
| `_lire_depot` | `_read_repository` |  | interne |  |
| `_lire_fichier` | `_read_file` |  | interne |  |
| `lire_fichier` | `read_file` |  | interne |  |
| `lire_hash` | `read_hashes` |  | interne |  |
| `lire_historique` | `read_history` |  | interne |  |
| `lire_liste` | `read_list` |  | interne |  |
| `_lire_liste_json` | `_read_tests_file` |  | interne |  |
| `lire_mesures` | `read_measurements` |  | interne |  |
| `lire_reference` | `read_reference` |  | interne |  |
| `lire_references` | `read_references` |  | interne |  |
| `lire_reponse` | `capture_response` |  | interne |  |
| `lire_scenario` | `read_scenario` |  | interne |  |
| `lire_tests_ctest` | `read_ctest_tests` |  | interne |  |
| `_lire_texte` | `_read_text` |  | interne |  |
| `lire_verdict` | `read_verdict` |  | interne |  |
| `lisible` | `readable` |  | interne |  |
| `liste` | `list_match` | `apps/headless/tests/test_acceptation.py` | interne |  |
| `liste` | `list_command` | `tools/tests/test_ci_conditions.py` | interne |  |
| `liste` | `all_steps` | `tools/tests/test_ci_windows.py` | interne |  |
| `liste` | `ctest_list` | `tools/tests/test_durees.py` | interne |  |
| `liste` | `tokens` | `tools/tests/test_options.py` | interne | fusion : même sens que jetons |
| `liste` | `tests` | `tools/tests/test_porte_tests.py` | interne | fusion : même sens que tests |
| `LISTE_COMPLETE` | `FULL_LIST` |  | interne |  |
| `_liste_racines` | `_root_list` |  | interne |  |
| `listes_completes` | `full_list_count` |  | interne |  |
| `long` | `long` |  | interne |  |
| `longueur_max` | `max_length` |  | interne |  |
| `lue` | `read_back` |  | interne | fusion : accord avec lus |
| `lues` | `parsed` |  | interne |  |
| `lus` | `read_back` |  | interne | fusion : accord avec lue |
| `m` | `m` |  | interne |  |
| `magique` | `magic` |  | interne |  |
| `_main` | `_main` |  | interne |  |
| `maintenant` | `now` |  | interne |  |
| `MAKE` | `MAKE` |  | interne |  |
| `MAL_FORMATE` | `MISFORMATTED` |  | interne |  |
| `mal_formates` | `misformatted` |  | interne |  |
| `manquants` | `missing` |  | interne | fusion : même sens que absente, disparus |
| `manquement` | `failed` |  | interne |  |
| `manquements` | `failed_count` |  | interne |  |
| `marqueur` | `marker` |  | interne |  |
| `MARQUEURS` | `MARKERS` |  | interne |  |
| `marqueurs` | `markers` |  | interne |  |
| `marqueurs_manquants` | `missing_markers` |  | interne |  |
| `MarqueursDesTextes` | `TextMarkers` |  | interne |  |
| `match` | `match` |  | interne |  |
| `matrice` | `matrix` |  | interne |  |
| `median` | `median` |  | interne | fusion : accord avec mediane |
| `median_ms` | `median_ms` |  | interne |  |
| `mediane` | `median` |  | interne | fusion : accord avec median |
| `meilleur` | `best` |  | interne |  |
| `meilleur_ms` | `best_ms` |  | visible |  |
| `melange` | `shuffled` |  | interne |  |
| `melange_courant` | `shuffled_head` |  | interne |  |
| `melange_porte` | `shuffled_gate` |  | interne |  |
| `_meme_serie` | `_same_series` |  | interne |  |
| `menee` | `checked` |  | interne |  |
| `mener` | `run_campaign` |  | interne |  |
| `message` | `message` |  | interne |  |
| `Mesure` | `Measurement` |  | interne |  |
| `mesure` | `measurement` |  | interne |  |
| `mesure` | `measure_index` | `tools/tests/test_mesure_instructions.py` | interne |  |
| `mesurer` | `measure` |  | interne |  |
| `mesurer_cas` | `measure_case` |  | interne |  |
| `Mesures` | `Measurements` |  | interne |  |
| `mesures` | `measurements` |  | interne |  |
| `mesures` | `measure_indices` | `tools/tests/test_mesure_instructions.py::cost_defects` | interne | T1.1 (R3) |
| `mi` | `instructions` |  | interne |  |
| `MINIMUM` | `MINIMUM` |  | interne |  |
| `minutes` | `minutes` |  | interne |  |
| `modele` | `model` |  | interne |  |
| `ModeleCMake` | `CMakeModel` |  | interne |  |
| `modifie` | `modified` |  | visible | fusion : accord avec modifies |
| `modifies` | `modified` |  | interne | fusion : accord avec modifie |
| `_Module` | `_Module` |  | interne |  |
| `module` | `module` |  | interne |  |
| `moins` | `fewer_changes` | `tools/tests/test_porte_fichiers.py` | interne |  |
| `morceau` | `piece` |  | interne |  |
| `morceaux` | `pieces` |  | interne |  |
| `morceaux` | `pieces` | `tools/check_gate.py::_segments_match` | interne |  |
| `morceaux_racine` | `root_pieces` |  | interne |  |
| `mot` | `word` |  | interne |  |
| `motif` | `pattern` |  | interne |  |
| `_MOTIF_BRANCHE` | `_BRANCH_PATTERN` |  | interne |  |
| `motifs` | `patterns` |  | interne |  |
| `MOTIFS_EN_PLUS` | `EXTRA_PATTERNS` |  | interne |  |
| `motifs_exception` | `exemption_patterns` |  | interne |  |
| `MOTIFS_HORS_STYLE` | `UNCHECKED_PATTERNS` |  | interne |  |
| `MOTIFS_INCLUSIONS` | `INCLUDE_CHECK_PATTERNS` |  | interne |  |
| `MOTIFS_NON_PROTEGES` | `UNFROZEN_PATTERNS` |  | interne |  |
| `MOTIFS_PROTEGES` | `FROZEN_PATTERNS` |  | interne |  |
| `MOTIFS_SANS_EXCEPTION` | `NEVER_EXEMPT_PATTERNS` |  | interne |  |
| `MOTIFS_SOURCES` | `SOURCE_PATTERNS` |  | interne |  |
| `mots` | `words` |  | interne |  |
| `MOTS_C4` | `C4_WORDS` |  | interne |  |
| `multi` | `multi_config` |  | interne |  |
| `n` | `n` |  | interne |  |
| `NB_CAS` | `CASE_COUNT` |  | interne |  |
| `nb_core` | `core_count` |  | interne |  |
| `nb_courant` | `head_count` |  | interne |  |
| `nb_differents` | `rejected_count` |  | interne |  |
| `nb_outils` | `tools_count` |  | interne |  |
| `nb_porte` | `gate_count` |  | interne |  |
| `nfc` | `nfc` |  | interne |  |
| `niveau` | `level` |  | interne |  |
| `niveaux` | `levels` |  | interne |  |
| `NOM` | `NAME` |  | interne |  |
| `nom` | `name` |  | interne |  |
| `nom` | `random_name` | `tools/tests/test_garde_invariants.py` | interne |  |
| `nom` | `random_name` | `tools/tests/test_garde_mots_nus.py` | interne |  |
| `nom` | `random_name` | `tools/tests/test_garde_proprietes.py` | interne |  |
| `_NOM_COURT` | `_SHORT_NAME` |  | interne |  |
| `_nom_court_dans` | `_has_short_name` |  | interne |  |
| `nom_court_genere` | `random_short_name` |  | interne |  |
| `_nom_de_base` | `_base_name` |  | interne |  |
| `nom_outil` | `tool_name` |  | interne |  |
| `nombre` | `count` |  | interne | fusion : même sens que compte |
| `nombre` | `number_text` | `apps/headless/tests/test_acceptation.py` | interne |  |
| `nombre` | `count_text` | `tools/campaign.py::_conditions_section` | interne |  |
| `nombres` | `counts` |  | interne | fusion : même sens que comptes |
| `noms` | `names` |  | interne |  |
| `noms_courant` | `head_names` |  | interne |  |
| `NOMS_COURTS` | `SHORT_NAMES` |  | interne |  |
| `noms_des_cas` | `case_names` |  | interne |  |
| `NOMS_EXAMINES` | `EXAMINED_NAMES` |  | interne |  |
| `_NOMS_EXAMINES_MINUSCULES` | `_LOWERCASE_EXAMINED_NAMES` |  | interne |  |
| `noms_porte` | `gate_names` |  | interne |  |
| `NOMS_REGLAGES` | `SETTINGS_NAMES` |  | interne |  |
| `noms_reglages` | `settings_names` |  | interne |  |
| `NOMS_SEULS` | `NAME_ONLY` |  | interne |  |
| `NomsCourts` | `ShortNames` |  | interne |  |
| `non_compilation` | `non_compilation` |  | interne |  |
| `non_suivis` | `untracked` |  | interne |  |
| `normale` | `normal` |  | interne |  |
| `NormalisationEtMotifs` | `NormalizationAndPatterns` |  | interne |  |
| `normalise` | `normalized` |  | interne | fusion : accord avec normalisee |
| `normalisee` | `normalized` |  | interne | fusion : accord avec normalise |
| `normaliser` | `normalize` |  | interne |  |
| `normaliser_chemin` | `normalize_path` |  | interne |  |
| `note` | `note_path` |  | interne |  |
| `nouveau` | `new` |  | interne |  |
| `nouveau_err` | `new_stderr` |  | interne |  |
| `nouveau_out` | `new_stdout` |  | interne |  |
| `nouveaux` | `added` |  | interne |  |
| `nouvelle` | `new_note_path` |  | interne |  |
| `nouvelles` | `new_measurements` |  | interne |  |
| `numero` | `number` |  | interne | fusion : même sens que rang |
| `o` | `o` |  | interne |  |
| `objet` | `data` |  | interne | fusion : même sens que donnees, octets |
| `obligatoires` | `required` |  | interne |  |
| `OBLIGATOIRES_CLANG` | `CLANG_REQUIRED` |  | interne |  |
| `OBLIGATOIRES_MSVC` | `MSVC_REQUIRED` |  | interne |  |
| `obtenue` | `actual` |  | interne | fusion : accord avec obtenus |
| `obtenus` | `actual` |  | interne | fusion : accord avec obtenue |
| `octal` | `octal` |  | interne |  |
| `octets` | `data` |  | interne | fusion : même sens que donnees, objet |
| `operation` | `operation` |  | interne |  |
| `option` | `option` |  | interne |  |
| `_OPTION_AVEC_ARGUMENT` | `_OPTION_WITH_ARGUMENT` |  | interne |  |
| `option_de_contenu` | `content_option` |  | interne |  |
| `_option_log_contenu` | `_is_content_option` |  | interne |  |
| `_OPTION_SIMPLE` | `_SIMPLE_OPTION` |  | interne |  |
| `_OPTION_VERSION_PY` | `_PY_VERSION_OPTION` |  | interne |  |
| `option_werror` | `werror_option` |  | interne |  |
| `options` | `options` |  | interne | fusion : même sens que reglage |
| `OPTIONS_GIT_NOMS_SEULS` | `GIT_NAME_ONLY_OPTIONS` |  | interne |  |
| `options_recursives` | `has_recursive_option` |  | interne |  |
| `OptionsDeLInterpreteur` | `InterpreterOptions` |  | interne |  |
| `OptionsPartout` | `OptionsEverywhere` |  | interne |  |
| `ordre` | `order` |  | interne |  |
| `ou` | `where` |  | interne |  |
| `_outil` | `_find_tool` |  | interne |  |
| `outil` | `tool` |  | interne |  |
| `arguments.outil` | `tool` |  | visible |  |
| `OUTIL_INTROUVABLE` | `MISSING_TOOL` |  | interne |  |
| `outil_texte` | `tool_text` |  | interne |  |
| `OUTILS` | `TOOLS` |  | interne |  |
| `outils` | `tools` |  | interne |  |
| `OUTILS_COMMANDE` | `COMMAND_TOOLS` |  | interne |  |
| `outils_de` | `tools_of` |  | interne |  |
| `OUTILS_ECRITURE` | `WRITE_TOOLS` |  | interne |  |
| `OUTILS_REFUSES` | `REJECTED_TOOLS` |  | interne |  |
| `p` | `p` |  | interne |  |
| `paire` | `pair` |  | interne |  |
| `paires` | `pairs` |  | interne |  |
| `panne` | `base_failure` |  | interne |  |
| `PanneEtEncodage` | `BreakdownAndEncoding` |  | interne |  |
| `paquet` | `batch` |  | interne |  |
| `_PAQUET_FORMAT` | `_FORMAT_BATCH` |  | interne |  |
| `parametres` | `parameters` |  | interne |  |
| `partage` | `share` |  | interne |  |
| `_PARTAGE_ADMINISTRATIF` | `_ADMINISTRATIVE_SHARE` |  | interne |  |
| `partie` | `part` |  | interne |  |
| `parties` | `parts` |  | interne |  |
| `partis` | `launched_names` |  | interne |  |
| `pas_lances` | `rejected_first` |  | interne |  |
| `pas_un_depot` | `not_a_repository` |  | interne |  |
| `passe` | `past` |  | interne |  |
| `passee` | `known_measurement` | `tools/campaign.py` | interne |  |
| `passees` | `past_measurements` |  | interne |  |
| `.passees` | `known_measurements` | `tools/campaign.py` | interne |  |
| `_PAUSE` | `_PAUSE` |  | interne |  |
| `permutee` | `permuted` |  | interne |  |
| `pile` | `stack` |  | interne |  |
| `PLANCHER` | `FLOOR` |  | interne |  |
| `PLATEFORME` | `PLATFORM` |  | interne |  |
| `pluriel` | `plural` |  | interne |  |
| `plusieurs` | `several` |  | interne |  |
| `point` | `point` |  | interne |  |
| `points` | `points` |  | interne |  |
| `Porte` | `GatedRepository` |  | interne |  |
| `porte` | `gate` |  | interne |  |
| `arguments.porte` | `gate` |  | visible |  |
| `porte` | `gated` | `tools/tests/test_porte_fichiers.py` | interne |  |
| `.porte` | `gate` | `tools/tests/test_porte_fichiers.py` | interne |  |
| `porte2` | `other_gated` | `tools/tests/test_porte_fichiers.py` | interne |  |
| `position` | `position` |  | interne |  |
| `positions` | `positions` |  | interne |  |
| `_pour_cent` | `_percent_text` |  | interne |  |
| `powershell` | `powershell` |  | interne |  |
| `precedentes` | `previous_ids` |  | interne |  |
| `precision` | `detail` |  | interne | fusion : même sens que detail |
| `precisions` | `details` |  | interne |  |
| `prefixe` | `prefix` |  | interne |  |
| `_PREFIXE_LECTEUR` | `_DRIVE_PREFIX` |  | interne |  |
| `prefixe_racine` | `root_prefix` |  | interne |  |
| `_PREFIXE_UNC` | `_UNC_PREFIX` |  | interne |  |
| `PREFIXES` | `PREFIXES` |  | interne |  |
| `prefixes` | `prefixes` |  | interne |  |
| `_prefixes_correspondent` | `_prefixes_match` |  | interne |  |
| `premier_echec` | `first_failure` |  | interne |  |
| `premiere` | `first` |  | interne | fusion : même sens que tete |
| `premiere` | `first_line` | `tools/tests/test_garde_full_diff.py` | interne | fusion : même sens que premiere_ligne |
| `premiere` | `first_line` | `tools/tests/test_garde_noms_seuls.py` | interne | fusion : même sens que premiere_ligne |
| `premiere` | `first_line` | `tools/tests/test_garde_redacteur_commandes.py` | interne | fusion : même sens que premiere_ligne |
| `premiere` | `first_line` | `tools/tests/test_garde_segments_coupes.py` | interne | fusion : même sens que premiere_ligne |
| `premiere_ligne` | `first_line` |  | interne | fusion : même sens que premiere |
| `premiers` | `firsts` |  | interne |  |
| `preparer` | `prepare` |  | interne |  |
| `preparer_dans` | `prepare_in` |  | interne |  |
| `_preparer_import` | `_prepare_import` |  | interne |  |
| `_presents` | `_existing` |  | interne |  |
| `preset` | `preset` |  | interne |  |
| `PRESETS` | `PRESETS` |  | interne |  |
| `presets` | `presets` |  | interne |  |
| `pris` | `taken` |  | interne |  |
| `prive` | `private_text` |  | interne |  |
| `proc` | `process` |  | interne | fusion : même sens que processus |
| `PROCESSEUR` | `PROCESSOR` |  | interne |  |
| `_processeur` | `_processor_name` |  | interne |  |
| `processeur` | `processor` |  | visible |  |
| `processeurs` | `processor_count` |  | visible |  |
| `processus` | `process` |  | interne | fusion : même sens que proc |
| `ProcessusReel` | `RealProcess` |  | interne |  |
| `profondeur` | `depth` |  | interne |  |
| `PROGRAMME` | `PROGRAM` |  | interne |  |
| `programme` | `program` |  | interne |  |
| `programme` | `program_index` | `tools/hooks/guard_paths.py::_recursive_search_in_segment` | interne |  |
| `programmes` | `programs` |  | interne |  |
| `PROGRAMMES_GREP` | `GREP_PROGRAMS` |  | interne |  |
| `PROGRAMMES_RECURSIFS` | `RECURSIVE_PROGRAMS` |  | interne |  |
| `_projet` | `_project` |  | interne |  |
| `projet` | `project_directory` |  | interne |  |
| `projet` | `project` | `tools/tests/` | interne |  |
| `projet_accepte` | `accepted_project` |  | interne |  |
| `projet_defaut` | `default_project` |  | interne |  |
| `projet_reglee` | `project_with_seed` |  | interne |  |
| `projet_source` | `project_source` |  | interne |  |
| `ProjetCMake` | `CMakeProject` |  | interne |  |
| `_projets` | `_projects` |  | interne |  |
| `_propre` | `_printable` |  | interne |  |
| `propre` | `clean` |  | interne |  |
| `propres` | `specific` |  | interne |  |
| `proprietes` | `properties` |  | interne |  |
| `protege` | `frozen_name` |  | interne |  |
| `provisoire` | `staging` |  | interne |  |
| `PYTHON` | `PYTHON` |  | interne |  |
| `queue` | `tail` |  | interne |  |
| `quoi` | `when` | `tools/campaign.py` | interne |  |
| `r` | `r` |  | interne |  |
| `R1_REFUSEES` | `R1_REJECTED` |  | interne |  |
| `R2_CITATION` | `R2_QUOTED` |  | interne |  |
| `R2_REFUSEES` | `R2_REJECTED` |  | interne |  |
| `R3_REFUSEES` | `R3_REJECTED` |  | interne |  |
| `RACINE` | `ROOT` |  | interne |  |
| `racine` | `root` |  | interne |  |
| `racine_abs` | `absolute_root` |  | interne |  |
| `racine_courte` | `short_root` |  | interne |  |
| `RACINE_FICTIVE` | `FAKE_ROOT` |  | interne |  |
| `RACINE_FICTIVE_WINDOWS` | `FAKE_WINDOWS_ROOT` |  | interne |  |
| `racine_par_defaut` | `default_root` |  | interne |  |
| `RACINES` | `ROOTS` |  | interne |  |
| `racines` | `roots` |  | interne |  |
| `racines_du_depot` | `repository_roots` |  | interne |  |
| `_raison` | `_reason` |  | interne |  |
| `raison` | `reason` |  | interne |  |
| `_RAISON_NOM_COURT` | `_SHORT_NAME_REASON` |  | interne |  |
| `ralentie` | `is_slower` |  | interne |  |
| `ralentis` | `slowdowns` |  | interne |  |
| `rang` | `number` |  | interne | fusion : même sens que numero |
| `rang` | `index` | `tools/tests/test_campagne.py` | interne | fusion : même sens que indice |
| `rangs` | `indices_of` |  | interne |  |
| `rapport` | `report` |  | interne |  |
| `RC` | `SHORT_ROOT` |  | interne |  |
| `rc_params` | `rc_params` |  | interne |  |
| `read_red` | `read_by_test_writer` |  | interne |  |
| `recherche` | `search` |  | interne |  |
| `_recherche_recursive` | `_recursive_search` |  | interne |  |
| `_recherche_recursive_du_segment` | `_recursive_search_in_segment` |  | interne |  |
| `recherche_recursive_implicite` | `implicit_recursive_search` |  | interne |  |
| `RechercheRecursiveImplicite` | `ImplicitRecursiveSearch` |  | interne |  |
| `RED` | `TEST_WRITER` |  | interne |  |
| `RED_AUTORISEES` | `TEST_WRITER_ALLOWED` |  | interne |  |
| `RED_REFUSEES` | `TEST_WRITER_REJECTED` |  | interne |  |
| `redacteur` | `writer` |  | interne |  |
| `RedacteurDeTests` | `TestWriter` |  | interne |  |
| `_rediger` | `_report_text` |  | interne |  |
| `_rediger_la_vitesse` | `_speed_section` |  | interne |  |
| `_rediger_les_conditions` | `_conditions_section` |  | interne |  |
| `_rediger_les_scenarios` | `_scenarios_section` |  | interne |  |
| `reference` | `reference` |  | interne |  |
| `reference` | `reference_file` | `apps/headless/tests/test_acceptation.py` | interne | fusion : même sens que fichier_de_reference |
| `reference` | `reference_text` | `tools/tests/test_campagne.py` | interne |  |
| `reference_ms` | `reference_ms` |  | interne |  |
| `references` | `references` |  | interne |  |
| `_refus` | `_rejection` |  | interne |  |
| `refus` | `rejection` |  | interne |  |
| `REFUSEES` | `REJECTED` |  | interne |  |
| `refuser` | `reject` |  | interne |  |
| `RefusParDefaut` | `DefaultRejection` |  | interne |  |
| `regex_exacte` | `exact_regex` |  | interne |  |
| `_regex_segment` | `_segment_regex` |  | interne |  |
| `REGLAGE` | `SETTINGS_TEXT` |  | interne |  |
| `reglage` | `options` |  | interne | fusion : même sens que options |
| `reglages` | `settings` |  | interne |  |
| `reglages_hors_racine` | `settings_outside_root` |  | interne |  |
| `ReglagesHorsRacine` | `SettingsOutsideRoot` |  | interne |  |
| `regle` | `rule` |  | interne |  |
| `REGLE_GIT` | `GIT_RULE` |  | interne |  |
| `REGLE_S10` | `S10_RULE` |  | interne |  |
| `RegleDesCouches` | `LayerRule` |  | interne |  |
| `regles` | `rules` |  | interne |  |
| `relatif` | `relative_path` |  | interne |  |
| `_relatifs` | `_relative_paths` |  | interne |  |
| `relatifs` | `relative_paths` |  | interne |  |
| `_relatifs_nom_court` | `_short_name_paths` |  | interne |  |
| `release` | `release` |  | interne |  |
| `_relire_le_depot` | `_reread_repository` |  | interne |  |
| `remede` | `remedy` |  | interne |  |
| `remede_vcpkg` | `vcpkg_remedy` |  | interne |  |
| `remplace` | `replaced` |  | interne |  |
| `_remplacer` | `_replace` |  | interne |  |
| `remplacer` | `replace_once` |  | interne |  |
| `rempli` | `met` |  | interne |  |
| `_rendre_inscriptible` | `_make_writable` |  | interne |  |
| `rendu` | `returned` |  | interne |  |
| `reponse` | `response` |  | interne |  |
| `reponse` | `response` | `tools/campaign.py::_Outcome` | interne |  |
| `requete` | `query` |  | interne | fusion : même sens que demander |
| `res` | `res` |  | interne |  |
| `res_compilation` | `build_result` |  | interne |  |
| `reservoir` | `pool` |  | interne |  |
| `reste` | `rest` |  | interne |  |
| `reste` | `kept` | `tools/tests/test_ci_conditions.py` | interne | fusion : même sens que gardees |
| `reste` | `others_text` | `tools/tests/test_durees.py` | interne | fusion : même sens que suite |
| `Resultat` | `Result` |  | interne |  |
| `_resultat` | `_find_result` |  | interne |  |
| `resultat` | `result` |  | interne | fusion : même sens que issue |
| `resultats` | `results` |  | interne |  |
| `resume` | `summary` |  | interne |  |
| `retenus` | `selected` |  | interne |  |
| `retirer` | `removed` |  | interne | fusion : même sens que supprimes |
| `reussi` | `passed` |  | interne | fusion : même sens que conforme |
| `revision` | `revision` |  | interne |  |
| `revision` | `random_revision` | `tools/tests/test_garde_noms_seuls.py` | interne |  |
| `_revision_chemin` | `_is_revision_path` |  | interne |  |
| `revision_complete` | `full_revision` |  | interne |  |
| `RL` | `LINUX_ROOT` |  | interne |  |
| `ROLE` | `ROLE` |  | interne |  |
| `role` | `role` |  | interne |  |
| `role_texte` | `role_text` |  | interne |  |
| `ROLES` | `ROLES` |  | interne |  |
| `ROLES_AVEC_BASH` | `ROLES_WITH_BASH` |  | interne |  |
| `ROLES_AVEC_HOOKS` | `ROLES_WITH_HOOKS` |  | interne |  |
| `RP` | `SPACED_ROOT` |  | interne |  |
| `RW` | `WINDOWS_ROOT` |  | interne |  |
| `rw` | `windows_root` |  | interne |  |
| `s` | `s` |  | interne |  |
| `S10_AUTORISEES` | `S10_ALLOWED` |  | interne |  |
| `S10_REFUSEES` | `S10_REJECTED` |  | interne |  |
| `sanitizers` | `sanitizers` |  | interne |  |
| `sans` | `without` |  | interne |  |
| `sans_bash` | `without_bash` |  | interne |  |
| `sans_bille` | `without_marble` |  | interne |  |
| `sans_commentaires` | `without_comments` |  | interne |  |
| `sans_dossiers` | `without_directories` |  | interne |  |
| `sans_exception` | `never_exempt` |  | interne |  |
| `_sans_fins_de_segments` | `_without_segment_endings` |  | interne |  |
| `sans_redirection` | `without_redirection` |  | interne |  |
| `sans_regle` | `without_rule` |  | interne |  |
| `scenario` | `scenario` |  | interne |  |
| `Mesure(scenario` | `scenario` |  | interne |  |
| `scenario` | `scenario_text` | `apps/headless/tests/test_campagne.py` | interne |  |
| `.scenario` | `scenario` | `apps/headless/tests/test_campagne.py` | interne |  |
| `scenario` | `scenario_text` | `tools/tests/test_campagne.py` | interne |  |
| `SCENARIO_CHRONOMETRE` | `TIMED_SCENARIO` |  | interne |  |
| `SCENARIOS` | `SCENARIOS` |  | interne |  |
| `scenarios` | `scenarios` |  | interne |  |
| `SCRIPT` | `SCRIPT` |  | interne |  |
| `script` | `script` |  | interne |  |
| `script_py` | `script_path` |  | interne |  |
| `scripts` | `scripts` |  | interne |  |
| `seconde` | `second` |  | interne |  |
| `secondes` | `seconds` |  | interne |  |
| `segment` | `segment` |  | interne |  |
| `segment_racine` | `root_segment` |  | interne |  |
| `_segment_sans_fins` | `_segment_without_ending` |  | interne |  |
| `SEGMENTS` | `SEGMENTS` |  | interne |  |
| `_segments` | `_split_segments` |  | interne |  |
| `segments` | `segments` |  | interne |  |
| `_segments_correspondent` | `_segment_matches` |  | interne |  |
| `segments_racine` | `root_segments` |  | interne |  |
| `SegmentsCoupes` | `CutSegments` |  | interne |  |
| `selectionner_pour_format` | `select_for_format` |  | interne |  |
| `selectionner_pour_inclusions` | `select_for_includes` |  | interne |  |
| `selectionner_pour_tidy` | `select_for_tidy` |  | interne |  |
| `Selections` | `Selections` |  | interne |  |
| `sens` | `meaning` |  | interne |  |
| `_SENS_DES_CODES` | `_CODE_MEANINGS` |  | interne |  |
| `sep` | `separator` |  | interne |  |
| `separateurs` | `separators` |  | interne |  |
| `_SEPARATEURS_COMMANDE` | `_COMMAND_SEPARATORS` |  | interne |  |
| `_SEPARATEURS_SEGMENTS` | `_SEGMENT_SEPARATORS` |  | interne |  |
| `serie` | `series` |  | interne |  |
| `SEUIL` | `THRESHOLD` |  | interne |  |
| `seuil` | `threshold` |  | interne |  |
| `arguments.seuil` | `threshold` |  | visible |  |
| `simple` | `simple` |  | interne |  |
| `singulier` | `singular` |  | interne |  |
| `situation` | `situation` |  | interne |  |
| `SKILL` | `SKILL` |  | interne |  |
| `skill` | `skill` |  | interne |  |
| `sorte` | `kind` |  | interne |  |
| `SORTIE` | `OUTPUT` |  | interne |  |
| `sortie` | `output` |  | interne |  |
| `).sortie` | `output` |  | visible |  |
| `arguments.sortie` | `output` |  | visible |  |
| `sortie` | `output` | `tools/tests/test_mesure_instructions.py` | interne |  |
| `sortie` | `exit_request` | `tools/tests/test_mesure_instructions.py::run_main` | interne | fusion : même sens que fin |
| `sortie_octets` | `output_bytes` |  | interne |  |
| `_sorties` | `_outputs` |  | interne |  |
| `sorties` | `outputs` |  | interne |  |
| `sorties` | `outputs` | `tools/campaign.py::_find_result` | interne |  |
| `SOURCE` | `SOURCE` |  | interne |  |
| `source` | `source` |  | interne |  |
| `_source_ou_ancetre` | `_is_source_or_ancestor` |  | interne |  |
| `SourcesPrivees` | `PrivateSources` |  | interne |  |
| `sous` | `subparsers` |  | interne |  |
| `sous_apps` | `in_apps` |  | interne |  |
| `sous_chemin` | `subpath` |  | interne |  |
| `sous_commande` | `subcommand` |  | interne |  |
| `.sous_commande` | `subcommand` |  | visible |  |
| `SOUS_COMMANDES` | `SUBCOMMANDS` |  | interne |  |
| `SOUS_COMMANDES_GIT_CONTENU` | `GIT_CONTENT_SUBCOMMANDS` |  | interne |  |
| `sous_libs_src` | `in_libs_src` |  | interne |  |
| `statut` | `status` |  | interne |  |
| `STATUTS` | `STATUSES` |  | interne |  |
| `stderr` | `stderr` |  | interne |  |
| `stdout` | `stdout` |  | interne |  |
| `StructureDesDefinitions` | `DefinitionStructure` |  | interne |  |
| `style` | `style` |  | interne | fusion : même sens que vs |
| `suffixe` | `suffix` |  | interne |  |
| `suffixes` | `suffixes` |  | interne |  |
| `_suffixes_coupes` | `_cut_suffixes` |  | interne |  |
| `suite` | `following` |  | interne |  |
| `suite` | `advice` | `tools/campaign.py::_build` | interne | fusion : même sens que conseil |
| `suite` | `others_text` | `tools/campaign.py::_reread_repository` | interne | fusion : même sens que reste |
| `suite` | `next_line` | `tools/check_gate.py::read_list` | interne |  |
| `suite` | `remaining` | `tools/tests/test_campagne.py` | interne |  |
| `suivis` | `tracked` |  | interne |  |
| `suivis_cpp` | `tracked_cpp` |  | interne |  |
| `suivis_melanges` | `shuffled_tracked` |  | interne |  |
| `SUIVIS_TIDY` | `TIDY_TRACKED` |  | interne |  |
| `supplement` | `extra` |  | interne | fusion : même sens que en_plus |
| `supprimer` | `remove` |  | interne |  |
| `supprimer` | `to_remove` | `tools/tests/test_porte_fichiers.py` | interne |  |
| `supprimer_fichier` | `remove_file` |  | interne |  |
| `supprimes` | `removed` |  | interne | fusion : même sens que retirer |
| `SYSTEME` | `SYSTEM` |  | interne |  |
| `systeme` | `system` |  | interne |  |
| `SYSTEMES` | `SYSTEMS` |  | interne |  |
| `t` | `t` |  | interne |  |
| `table` | `table` |  | interne |  |
| `table` | `table_text` | `tools/tests/test_campagne.py` | interne |  |
| `TABLE_A5` | `A5_TABLE` |  | interne |  |
| `table_des_hash` | `reference_table` |  | interne |  |
| `TABLE_S10` | `S10_TABLE` |  | interne |  |
| `TABLE_S13` | `S13_TABLE` |  | interne |  |
| `_tableau` | `_table` |  | interne |  |
| `tableaux` | `table_lines` |  | interne |  |
| `tables` | `tables` |  | interne |  |
| `TablesC9` | `C9Tables` |  | interne |  |
| `Temoins` | `SelfChecks` |  | interne |  |
| `temps` | `times` |  | interne |  |
| `temps` | `time_ms` | `tools/tests/test_campagne.py` | interne |  |
| `_tenir_l_historique` | `_update_history` |  | interne |  |
| `test` | `test` |  | interne |  |
| `TEST_A` | `TEST_A` |  | interne |  |
| `TEST_B` | `TEST_B` |  | interne |  |
| `TEST_ECHEC` | `FAILING_TEST` |  | interne |  |
| `TEST_VALEURS` | `VALUES_TEST` |  | interne |  |
| `tests` | `tests` |  | interne | fusion : même sens que liste |
| `tests` | `tests_parser` | `tools/check_gate.py::_parse_arguments` | interne |  |
| `tete` | `head` |  | interne | fusion : même sens que cible, courant |
| `arguments.tete` | `head` |  | visible | fusion : même sens que cible, courant |
| `tete` | `first` | `tools/check_gate.py::_segments_match` | interne | fusion : même sens que premiere |
| `tete` | `drive` | `tools/hooks/guard_paths.py::_cut_suffixes` | interne | fusion : même sens que lecteur |
| `tete` | `drive` | `tools/hooks/guard_paths.py::_without_segment_endings` | interne | fusion : même sens que lecteur |
| `tete` | `stem` | `tools/hooks/guard_paths.py::abbreviates` | interne |  |
| `.tete` | `preamble` | `tools/tests/test_campagne.py` | interne |  |
| `tete` | `stem` | `tools/tests/test_garde_invariants.py` | interne |  |
| `texte` | `text` |  | interne |  |
| `texte_fiche` | `note_text` |  | interne |  |
| `texte_json` | `json_text` |  | interne |  |
| `texte_porte` | `gate_text` |  | interne |  |
| `THREADS` | `THREADS` |  | interne |  |
| `_threads` | `_threads_text` |  | interne |  |
| `threads` | `threads` |  | interne |  |
| `_THREADS_MAX` | `_MAX_THREADS` |  | interne |  |
| `tirages` | `draws` |  | interne |  |
| `tirets` | `dashes` |  | interne |  |
| `titre` | `title` |  | interne |  |
| `titres` | `headers` |  | interne |  |
| `tomllib` | `tomllib` |  | interne |  |
| `TOOLSET` | `TOOLSET` |  | interne |  |
| `total` | `total` |  | interne |  |
| `totaux` | `totals` |  | interne |  |
| `tour` | `round_number` |  | interne |  |
| `TOURS` | `ROUNDS` |  | interne |  |
| `tours` | `rounds` |  | interne |  |
| `TOUS_CPP_CORE` | `ALL_CORE_CPP` |  | interne |  |
| `tout` | `all_output` |  | interne |  |
| `traduction` | `translation` |  | interne |  |
| `TRAVAIL` | `WORK_DIRECTORY` |  | interne |  |
| `trop_longue` | `timed_out` |  | interne |  |
| `trouve` | `found` |  | interne | fusion : accord avec trouvee, trouvees, trouves |
| `trouvee` | `found` |  | interne | fusion : accord avec trouve, trouvees, trouves |
| `trouvees` | `found` |  | interne | fusion : accord avec trouve, trouvee, trouves |
| `trouver_fiche` | `find_note` |  | interne |  |
| `trouves` | `found` |  | interne | fusion : accord avec trouve, trouvee, trouvees |
| `trouves` | `found_lines` | `tools/campaign.py::compiler_name` | interne |  |
| `tsan` | `tsan` |  | interne |  |
| `type_` | `type_` |  | interne |  |
| `types` | `types` |  | interne |  |
| `u` | `u` |  | interne |  |
| `un` | `one` |  | interne | fusion : accord avec une |
| `unc` | `unc` |  | interne |  |
| `une` | `one` |  | interne | fusion : accord avec un |
| `une_fois` | `once` |  | interne |  |
| `une_racine` | `one_root` |  | interne |  |
| `unites` | `units` |  | interne |  |
| `utiles` | `useful` |  | interne |  |
| `v` | `v` |  | interne |  |
| `VALEUR` | `VALUE` |  | interne |  |
| `valeur` | `value` |  | interne |  |
| `valeur` | `value_of` | `tools/tests/test_agents_textes.py` | interne |  |
| `valeur_json` | `random_json` |  | interne |  |
| `_valeur_yaml` | `_yaml_value` |  | interne |  |
| `valeurs` | `values` |  | interne |  |
| `valeurs` | `values_in` | `tools/tests/test_bibliotheque_c.py` | interne |  |
| `valeurs` | `drawn_values` | `tools/tests/test_graine.py` | interne |  |
| `VALEURS_EN_ZERO` | `VALUES_AT_ZERO` |  | interne |  |
| `ValeursEnZero` | `ValuesAtZero` |  | interne |  |
| `valgrind` | `valgrind` |  | interne |  |
| `arguments.valgrind` | `valgrind` |  | visible |  |
| `variables` | `variables` |  | interne |  |
| `variante` | `variant` |  | interne |  |
| `variante_casse` | `case_variant` |  | interne |  |
| `variantes` | `variants` |  | interne |  |
| `vcpkg` | `vcpkg` |  | interne |  |
| `VCPKG_INSTALLE` | `VCPKG_INSTALLED` |  | interne |  |
| `Verdict` | `Verdict` |  | interne |  |
| `verdict` | `verdict` |  | interne |  |
| `VERDICTS` | `VERDICTS` |  | interne |  |
| `verdicts` | `verdicts` |  | interne |  |
| `verification` | `resolved` | `tools/check_style.py::modified_files` | interne |  |
| `verifier` | `check` |  | interne |  |
| `verifier_accepte` | `check_accepted` |  | interne |  |
| `verifier_aucun` | `check_none` |  | interne |  |
| `verifier_autorise` | `check_allowed` |  | interne |  |
| `verifier_cibles_presentes` | `check_targets_present` |  | interne |  |
| `verifier_code` | `check_code` |  | interne |  |
| `_verifier_depot` | `_check_repository` |  | interne |  |
| `verifier_echec` | `check_failure` |  | interne |  |
| `verifier_fichiers` | `check_files` |  | interne |  |
| `verifier_historique` | `check_history` |  | interne |  |
| `verifier_nombres` | `check_counts` |  | interne |  |
| `verifier_ok` | `check_ok` |  | interne |  |
| `verifier_refus` | `check_rejected` |  | interne |  |
| `verifier_refus_nom_court` | `check_short_name_rejected` |  | interne |  |
| `verifier_variantes` | `check_variants` |  | interne |  |
| `verifier_verdict` | `check_verdict` |  | interne |  |
| `version` | `version` |  | interne |  |
| `vide` | `empty` |  | interne |  |
| `Violation` | `Violation` |  | interne |  |
| `violation` | `violation` |  | interne |  |
| `violations` | `violations` |  | interne |  |
| `vitesse` | `speed_calls` |  | interne |  |
| `VraiProgramme` | `RealProgram` |  | interne |  |
| `vs` | `style` |  | interne | fusion : même sens que style |
| `W1` | `W1` |  | interne |  |
| `W2` | `W2` |  | interne |  |
| `W3` | `W3` |  | interne |  |
| `W3_NOM_COURT_SEUL` | `W3_SHORT_NAME_ONLY` |  | interne |  |
| `windows` | `windows` |  | interne |  |
| `write` | `write` |  | interne |  |
| `write_impl` | `implementer_write` |  | interne |  |
| `zeros` | `zeros` |  | interne |  |

## Chaînes qui portent un nom
Une chaîne est un texte : elle ne change pas, sauf ici. *Portée* : le fichier où ces mots changent, partout où une chaîne les contient, docstrings comprises.

| Ancien | Nouveau | Portée | Étape | Remarque |
|---|---|---|---|---|
| `"processeur"` | `"processor"` | `tools/campaign.py` | visible |  |
| `"processeurs"` | `"processor_count"` | `tools/campaign.py` | visible |  |
| `"compilateur"` | `"compiler"` | `tools/campaign.py` | visible |  |
| `decider` | `decide` | `tools/tests/test_garde_refus.py` | interne |  |
| `"issue"` | `"outcome"` | `tools/tests/test_campagne.py` | interne |  |
| `DELAI` | `TIMEOUT` | `tools/tests/test_campagne.py` | interne |  |
| `outils, depot, sortie, cmake, programme` | `tools, repository, output, cmake, program` | `tools/tests/test_campagne.py` | interne |  |
| `sys.path.insert(0, outils)` | `sys.path.insert(0, tools)` | `tools/tests/test_campagne.py` | interne |  |
| `mener(Path(depot), Path(sortie), cmake=cmake, programme=programme` | `run_campaign(Path(repository), Path(output), cmake=cmake, program=program` | `tools/tests/test_campagne.py` | interne |  |
| `tours=3` | `rounds=3` | `tools/tests/test_campagne.py` | interne |  |
| `DELAI` | `TIMEOUT` | `tools/tests/test_mesure_instructions.py` | interne |  |
| `processeurs=1` | `processor_count=1` | `tools/tests/test_campagne.py` | visible |  |
| `"sous_commande"` | `"subcommand"` | `tools/check_gate.py` | visible |  |
| `"sous_commande"` | `"subcommand"` | `tools/measure_instructions.py` | visible |  |
| `"sous_commande"` | `"subcommand"` | `tools/check_style.py` | visible |  |

## CMake
| Ancien | Nouveau | Portée | Étape | Remarque |
|---|---|---|---|---|
| `alea` | `dice` | `tools/tests/projects/` | visible |  |
| `alife_bas_tests` | `alife_low_tests` | `tools/tests/projects/` | visible |  |
| `ALIFE_BRICK_COUCHE_` | `ALIFE_BRICK_LAYER_` |  | visible |  |
| `ALIFE_BRICK_COUCHE_etage` | `ALIFE_BRICK_LAYER_storey` | `tools/tests/projects/` | visible |  |
| `ALIFE_BRICK_COUCHE_patiente` | `ALIFE_BRICK_LAYER_patient` | `tools/tests/projects/` | visible |  |
| `ALIFE_BRICK_COUCHE_socle` | `ALIFE_BRICK_LAYER_base` | `tools/tests/projects/` | visible |  |
| `_alife_cibles_rapidcheck` | `_alife_rapidcheck_targets` | `cmake/AlifeBrick.cmake` | interne |  |
| `alife_etage` | `alife_storey` | `tools/tests/projects/` | visible |  |
| `_alife_graine_catch2` | `_alife_catch2_seed` | `cmake/AlifeBrick.cmake` | interne |  |
| `_alife_graine_normalisee` | `_alife_normalized_seed` | `cmake/AlifeBrick.cmake` | interne |  |
| `_alife_graine_rapidcheck` | `_alife_rapidcheck_seed` | `cmake/AlifeBrick.cmake` | interne |  |
| `_alife_graines` | `_alife_seeds` | `cmake/AlifeBrick.cmake` | interne |  |
| `alife_haut` | `alife_high` | `tools/tests/projects/` | visible |  |
| `alife_socle` | `alife_base` | `tools/tests/projects/` | visible |  |
| `alife_sommet` | `alife_top` | `tools/tests/projects/` | visible |  |
| `ARG_COUCHE` | `ARG_LAYER` |  | visible |  |
| `ARG_DELAI_TESTS` | `ARG_TEST_TIMEOUT` |  | visible |  |
| `autonome` | `standalone` | `tools/tests/projects/` | visible |  |
| `bas` | `low` | `tools/tests/projects/` | visible |  |
| `bavarde` | `talkative` | `tools/tests/projects/` | visible |  |
| `benchs` | `benchmarks` | `cmake/AlifeBrick.cmake` | interne |  |
| `_biome_graine` | `_biome_seed` | `tools/tests/CMakeLists.txt` | interne |  |
| `BIOME_GRAINE_CATCH2` | `BIOME_CATCH2_SEED` |  | visible |  |
| `BIOME_GRAINE_RAPIDCHECK` | `BIOME_RAPIDCHECK_SEED` |  | visible |  |
| `BIOME_RACINE` | `BIOME_ROOT` | `tools/tests/projects/` | visible |  |
| `_biome_travail` | `_biome_work_dir` | `tools/tests/CMakeLists.txt` | interne |  |
| `_biome_vcpkg_installe` | `_biome_vcpkg_installed` | `tools/tests/CMakeLists.txt` | interne |  |
| `bizarre` | `odd` | `tools/tests/projects/` | visible |  |
| `borne` | `limit` | `cmake/AlifeBrick.cmake` | interne |  |
| `borne_texte` | `limit_text` | `cmake/AlifeBrick.cmake` | interne |  |
| `_briques` | `_bricks` | `tools/tests/projects/` | interne |  |
| `calcul` | `arithmetic` | `tools/tests/projects/` | visible |  |
| `chiffres` | `digits` | `cmake/AlifeBrick.cmake` | interne |  |
| `cible` | `target` | `cmake/AlifeBrick.cmake` | interne |  |
| `cible` | `target` | `tools/tests/projects/` | interne |  |
| `cibles` | `targets` | `cmake/AlifeBrick.cmake` | interne |  |
| `consommateur` | `consumer` | `tools/tests/projects/` | visible |  |
| `COUCHE` | `LAYER` |  | visible |  |
| `couche_dep` | `dep_layer` | `cmake/AlifeBrick.cmake` | interne |  |
| `_couche_etage` | `_storey_layer` | `tools/tests/projects/` | interne |  |
| `_couche_socle` | `_base_layer` | `tools/tests/projects/` | interne |  |
| `declarer` | `declare` | `tools/tests/projects/` | interne |  |
| `deja_declaree` | `already_declared` | `cmake/AlifeBrick.cmake` | interne |  |
| `DELAI_TESTS` | `TEST_TIMEOUT` |  | visible |  |
| `delai_tests` | `test_timeout` | `cmake/AlifeBrick.cmake` | interne |  |
| `dep_declaree` | `dep_declared` | `cmake/AlifeBrick.cmake` | interne |  |
| `entetes` | `headers` | `tools/tests/projects/` | visible |  |
| `ESSAI` | `TRIAL` | `tools/tests/projects/` | visible |  |
| `ESSAI_ARGUMENTS` | `TRIAL_ARGUMENTS` | `tools/tests/projects/` | visible |  |
| `essai_bibliotheque_c` | `c_runtime_trial` | `tools/tests/projects/` | visible |  |
| `ESSAI_BRIQUES` | `TRIAL_BRICKS` | `tools/tests/projects/` | visible |  |
| `ESSAI_CAS` | `TRIAL_CASE` | `tools/tests/projects/` | visible |  |
| `_essai_cible` | `_trial_target` | `tools/tests/projects/` | interne |  |
| `_essai_compteur` | `_trial_counter` | `tools/tests/projects/` | interne |  |
| `essai_couches` | `layers_trial` | `tools/tests/projects/` | visible |  |
| `essai_debug_release` | `debug_release_trial` | `tools/tests/projects/` | visible |  |
| `essai_delai` | `test_timeout_trial` | `tools/tests/projects/` | visible |  |
| `_essai_dossier` | `_trial_directory` | `tools/tests/projects/` | interne |  |
| `essai_executable` | `trial_executable` | `tools/tests/projects/` | visible |  |
| `essai_graine` | `rapidcheck_seed_trial` | `tools/tests/projects/` | visible |  |
| `essai_graine_catch2` | `catch2_seed_trial` | `tools/tests/projects/` | visible |  |
| `ESSAI_INCLURE_PRIVE` | `TRIAL_INCLUDE_PRIVATE` | `tools/tests/projects/` | visible |  |
| `essai_isolement` | `isolation_trial` | `tools/tests/projects/` | visible |  |
| `_essai_nom` | `_trial_name` | `tools/tests/projects/` | interne |  |
| `essai_options` | `options_trial` | `tools/tests/projects/` | visible |  |
| `ESSAI_PROPERTIES` | `TRIAL_PROPERTIES` | `tools/tests/projects/` | visible |  |
| `ESSAI_RAPIDCHECK` | `TRIAL_RAPIDCHECK` | `tools/tests/projects/` | visible |  |
| `essai_rapidcheck_catch` | `rapidcheck_catch_trial` | `tools/tests/projects/` | visible |  |
| `essai_statique` | `trial_static` | `tools/tests/projects/` | visible |  |
| `_essai_valeur` | `_trial_value` | `tools/tests/projects/` | interne |  |
| `etage` | `storey` | `tools/tests/projects/` | visible |  |
| `fantome` | `ghost` | `tools/tests/projects/` | visible |  |
| `graine_catch2` | `catch2_seed` | `cmake/AlifeBrick.cmake` | interne |  |
| `graine_rapidcheck` | `rapidcheck_seed` | `cmake/AlifeBrick.cmake` | interne |  |
| `hasard` | `chance` | `tools/tests/projects/` | visible |  |
| `haut` | `high` | `tools/tests/projects/` | visible | fusion : accord avec haute |
| `haute` | `high` | `tools/tests/projects/` | visible | fusion : accord avec haut |
| `inconnus` | `unknown` | `cmake/AlifeBrick.cmake` | interne |  |
| `isolee` | `isolated` | `tools/tests/projects/` | visible |  |
| `jumelle` | `twin` | `tools/tests/projects/` | visible |  |
| `lente` | `slow` | `tools/tests/projects/` | visible |  |
| `longueur` | `length` | `cmake/AlifeBrick.cmake` | interne |  |
| `longueur_borne` | `limit_length` | `cmake/AlifeBrick.cmake` | interne |  |
| `maximale` | `maximal` | `tools/tests/projects/` | visible |  |
| `minimale` | `minimal` | `tools/tests/projects/` | visible |  |
| `narcisse` | `narcissus` | `tools/tests/projects/` | visible |  |
| `_nom` | `_name` | `tools/tests/CMakeLists.txt` | interne |  |
| `nom` | `name` | `cmake/AlifeBrick.cmake` | interne |  |
| `nom` | `name` | `tools/tests/projects/` | interne |  |
| `nue` | `bare` | `tools/tests/projects/` | visible |  |
| `ordinaire` | `ordinary` | `tools/tests/projects/` | visible |  |
| `pair` | `peer` | `tools/tests/projects/` | visible |  |
| `patiente` | `patient` | `tools/tests/projects/` | visible |  |
| `portee` | `visibility` | `cmake/AlifeBrick.cmake` | interne |  |
| `precoce` | `early` | `tools/tests/projects/` | visible |  |
| `PRIORITE` | `PRIORITY` | `tools/tests/projects/` | visible |  |
| `programme` | `program` | `tools/tests/projects/` | visible |  |
| `rapidcheck_cibles` | `rapidcheck_targets` | `cmake/AlifeBrick.cmake` | interne |  |
| `sanscouche` | `nolayer` | `tools/tests/projects/` | visible |  |
| `seule` | `alone` | `tools/tests/projects/` | visible |  |
| `socle` | `base` | `tools/tests/projects/` | visible |  |
| `sommet` | `top` | `tools/tests/projects/` | visible |  |
| `sortie` | `output` | `cmake/AlifeBrick.cmake` | interne |  |
| `sortie_catch2` | `catch2_output` | `cmake/AlifeBrick.cmake` | interne |  |
| `sortie_rapidcheck` | `rapidcheck_output` | `cmake/AlifeBrick.cmake` | interne |  |
| `statique` | `static` | `tools/tests/projects/` | visible |  |
| `tardive` | `late` | `tools/tests/projects/` | visible |  |
| `trophaute` | `toohigh` | `tools/tests/projects/` | visible |  |
| `valeur` | `value` | `cmake/AlifeBrick.cmake` | interne |  |
| `verifiee` | `checked` | `tools/tests/projects/` | visible |  |
| `voisin` | `neighbor` | `tools/tests/projects/` | visible |  |

## C++ des projets d'essai
| Ancien | Nouveau | Portée | Étape | Remarque |
|---|---|---|---|---|
| `alea` | `dice` |  | visible |  |
| `au_dela` | `beyond` |  | interne |  |
| `autonome_valeur` | `standalone_value` |  | interne |  |
| `bas` | `low` |  | visible |  |
| `bloc` | `block` |  | interne |  |
| `bloc_calcul` | `computation_block` |  | interne |  |
| `bloc_calcul_choisi` | `chosen_computation_block` |  | interne |  |
| `bloc_fonctions` | `function_block` |  | interne |  |
| `bloc_zero` | `zero_block` |  | interne |  |
| `bloc_zero_boucle` | `zero_loop_block` |  | interne |  |
| `calcul` | `arithmetic` |  | visible |  |
| `cosinus` | `cosines` |  | interne |  |
| `cosinusf` | `cosines_f` |  | interne |  |
| `deux_pi` | `two_pi` |  | interne |  |
| `double_quelconque` | `any_double` |  | interne |  |
| `double_valeur` | `double_value` |  | interne |  |
| `ecrire` | `write` |  | interne |  |
| `entetes` | `headers` |  | visible |  |
| `entier` | `any_integer` |  | interne |  |
| `ESSAI_INCLURE_PRIVE` | `TRIAL_INCLUDE_PRIVATE` |  | visible |  |
| `essai_statique_valeur` | `static_trial_value` |  | interne |  |
| `etat_` | `state_` |  | interne |  |
| `exposant` | `exponent` |  | interne |  |
| `facteur` | `factor` |  | interne |  |
| `float_quelconque` | `any_float` |  | interne |  |
| `graine` | `seed` |  | interne |  |
| `graine_volatile` | `volatile_seed` |  | interne |  |
| `hasard` | `chance` |  | visible |  |
| `haut` | `high` |  | visible |  |
| `identite` | `identity` |  | interne |  |
| `indice` | `index` |  | interne |  |
| `mantisse` | `mantissa` |  | interne |  |
| `moins` | `minus` |  | interne |  |
| `moinsf` | `minus_f` |  | interne |  |
| `moitie` | `half` |  | interne |  |
| `nb_calcul` | `computation_count` |  | interne |  |
| `nb_choisis` | `chosen_count` |  | interne |  |
| `nb_fonctions` | `function_count` |  | interne |  |
| `nom` | `name` |  | interne |  |
| `parametres_rapidcheck` | `rapidcheck_params` |  | interne |  |
| `plusf` | `plus_f` |  | interne |  |
| `positif` | `positive` |  | interne |  |
| `positiff` | `positive_f` |  | interne |  |
| `quart` | `quarter` |  | interne |  |
| `signe` | `sign` |  | interne |  |
| `sinus` | `sines` |  | interne |  |
| `sinus_cosinus` | `sine_cosine` |  | interne |  |
| `sinusf` | `sines_f` |  | interne |  |
| `sommet` | `top` |  | visible |  |
| `Suite` | `Sequence` |  | interne |  |
| `suite` | `sequence` |  | interne |  |
| `suivant` | `next` |  | interne |  |
| `tirage` | `draw` |  | interne |  |
| `triple_valeur` | `triple_value` |  | interne |  |
| `un` | `one` |  | interne |  |
| `un_double_volatile` | `volatile_double_one` |  | interne |  |
| `un_float_volatile` | `volatile_float_one` |  | interne |  |
| `unf` | `one_f` |  | interne |  |
| `unite` | `unit` |  | interne |  |
| `valeur` | `value` |  | interne |  |
| `zero_double_volatile` | `volatile_double_zero` |  | interne |  |
| `zero_float_volatile` | `volatile_float_zero` |  | interne |  |
| `zero_negatif_double_volatile` | `volatile_double_negative_zero` |  | interne |  |
| `zero_negatif_float_volatile` | `volatile_float_negative_zero` |  | interne |  |

## Fichiers et dossiers
| Avant | Après |
|---|---|
| `tools/check_porte2.py` | `tools/check_gate.py` |
| `tools/verifier_style.py` | `tools/check_style.py` |
| `tools/mesurer_instructions.py` | `tools/measure_instructions.py` |
| `tools/campagne.py` | `tools/campaign.py` |
| `tools/hooks/garde_chemins.py` | `tools/hooks/guard_paths.py` |
| `tools/gabarits` | `tools/templates` |
| `tools/gabarits/CLAUDE-brique.md` | `tools/templates/CLAUDE-brick.md` |
| `tools/tests/commun.py` | `tools/tests/common.py` |
| `tools/tests/projets` | `tools/tests/projects` |
| `tools/tests/projets/bibliotheque_c` | `tools/tests/projects/c_runtime` |
| `tools/tests/projets/bibliotheque_c/programme.cpp` | `tools/tests/projects/c_runtime/program.cpp` |
| `tools/tests/projets/bibliotheque_c/statique.cpp` | `tools/tests/projects/c_runtime/static.cpp` |
| `tools/tests/projets/couches` | `tools/tests/projects/layers` |
| `tools/tests/projets/couches/brique` | `tools/tests/projects/layers/brick` |
| `tools/tests/projets/couches/brique/include/essai_couches` | `tools/tests/projects/layers/brick/include/layers_trial` |
| `tools/tests/projets/couches/brique/include/essai_couches/vide.hpp` | `tools/tests/projects/layers/brick/include/layers_trial/empty.hpp` |
| `tools/tests/projets/couches/cas` | `tools/tests/projects/layers/cases` |
| `tools/tests/projets/couches/cas/argument_inconnu.cmake` | `tools/tests/projects/layers/cases/unknown_argument.cmake` |
| `tools/tests/projets/couches/cas/c1_couche_superieure.cmake` | `tools/tests/projects/layers/cases/c1_higher_layer.cmake` |
| `tools/tests/projets/couches/cas/c2_declaree_plus_loin.cmake` | `tools/tests/projects/layers/cases/c2_declared_later.cmake` |
| `tools/tests/projets/couches/cas/c2_elle_meme.cmake` | `tools/tests/projects/layers/cases/c2_itself.cmake` |
| `tools/tests/projets/couches/cas/c2_nom_inexistant.cmake` | `tools/tests/projects/layers/cases/c2_missing_name.cmake` |
| `tools/tests/projets/couches/cas/c3_doublon.cmake` | `tools/tests/projects/layers/cases/c3_duplicate.cmake` |
| `tools/tests/projets/couches/cas/c4_valide.cmake` | `tools/tests/projects/layers/cases/c4_valid.cmake` |
| `tools/tests/projets/couches/cas/couche_absente.cmake` | `tools/tests/projects/layers/cases/missing_layer.cmake` |
| `tools/tests/projets/couches/cas/couche_hors_bornes.cmake` | `tools/tests/projects/layers/cases/out_of_range_layer.cmake` |
| `tools/tests/projets/couches/cas/couche_non_entiere.cmake` | `tools/tests/projects/layers/cases/non_integer_layer.cmake` |
| `tools/tests/projets/couches/cas/enregistrement.cmake` | `tools/tests/projects/layers/cases/registration.cmake` |
| `tools/tests/projets/couches/cas/ordre_couche_avant_doublon.cmake` | `tools/tests/projects/layers/cases/order_layer_before_duplicate.cmake` |
| `tools/tests/projets/couches/cas/ordre_couche_avant_inconnue.cmake` | `tools/tests/projects/layers/cases/order_layer_before_unknown.cmake` |
| `tools/tests/projets/couches/cas/ordre_doublon_avant_dependance.cmake` | `tools/tests/projects/layers/cases/order_duplicate_before_dependency.cmake` |
| `tools/tests/projets/couches/cas/ordre_inconnue_avant_couche.cmake` | `tools/tests/projects/layers/cases/order_unknown_before_layer.cmake` |
| `tools/tests/projets/delai` | `tools/tests/projects/test_timeout` |
| `tools/tests/projets/delai/brique` | `tools/tests/projects/test_timeout/brick` |
| `tools/tests/projets/delai/brique/tests/test_vide.cpp` | `tools/tests/projects/test_timeout/brick/tests/test_empty.cpp` |
| `tools/tests/projets/delai/refus.cmake` | `tools/tests/projects/test_timeout/rejection.cmake` |
| `tools/tests/projets/graine` | `tools/tests/projects/rapidcheck_seed` |
| `tools/tests/projets/graine/libs/alea` | `tools/tests/projects/rapidcheck_seed/libs/dice` |
| `tools/tests/projets/graine/libs/alea/include/alife/alea` | `tools/tests/projects/rapidcheck_seed/libs/dice/include/alife/dice` |
| `tools/tests/projets/graine/libs/alea/include/alife/alea/identite.hpp` | `tools/tests/projects/rapidcheck_seed/libs/dice/include/alife/dice/identity.hpp` |
| `tools/tests/projets/graine/libs/alea/tests/test_alea.cpp` | `tools/tests/projects/rapidcheck_seed/libs/dice/tests/test_dice.cpp` |
| `tools/tests/projets/graine_catch2` | `tools/tests/projects/catch2_seed` |
| `tools/tests/projets/graine_catch2/libs/hasard` | `tools/tests/projects/catch2_seed/libs/chance` |
| `tools/tests/projets/graine_catch2/libs/hasard/include/alife/hasard` | `tools/tests/projects/catch2_seed/libs/chance/include/alife/chance` |
| `tools/tests/projets/graine_catch2/libs/hasard/include/alife/hasard/identite.hpp` | `tools/tests/projects/catch2_seed/libs/chance/include/alife/chance/identity.hpp` |
| `tools/tests/projets/graine_catch2/libs/hasard/tests/test_hasard.cpp` | `tools/tests/projects/catch2_seed/libs/chance/tests/test_chance.cpp` |
| `tools/tests/projets/isolement` | `tools/tests/projects/isolation` |
| `tools/tests/projets/isolement/libs/bas` | `tools/tests/projects/isolation/libs/low` |
| `tools/tests/projets/isolement/libs/bas/include/alife/bas` | `tools/tests/projects/isolation/libs/low/include/alife/low` |
| `tools/tests/projets/isolement/libs/bas/include/alife/bas/valeur.hpp` | `tools/tests/projects/isolation/libs/low/include/alife/low/value.hpp` |
| `tools/tests/projets/isolement/libs/bas/src/bas_interne.hpp` | `tools/tests/projects/isolation/libs/low/src/low_internal.hpp` |
| `tools/tests/projets/isolement/libs/bas/src/valeur.cpp` | `tools/tests/projects/isolation/libs/low/src/value.cpp` |
| `tools/tests/projets/isolement/libs/bas/tests/test_bas.cpp` | `tools/tests/projects/isolation/libs/low/tests/test_low.cpp` |
| `tools/tests/projets/isolement/libs/haut` | `tools/tests/projects/isolation/libs/high` |
| `tools/tests/projets/isolement/libs/haut/include/alife/haut` | `tools/tests/projects/isolation/libs/high/include/alife/high` |
| `tools/tests/projets/isolement/libs/haut/include/alife/haut/haut.hpp` | `tools/tests/projects/isolation/libs/high/include/alife/high/high.hpp` |
| `tools/tests/projets/isolement/libs/haut/src/haut.cpp` | `tools/tests/projects/isolation/libs/high/src/high.cpp` |
| `tools/tests/projets/isolement/libs/sommet` | `tools/tests/projects/isolation/libs/top` |
| `tools/tests/projets/isolement/libs/sommet/include/alife/sommet` | `tools/tests/projects/isolation/libs/top/include/alife/top` |
| `tools/tests/projets/isolement/libs/sommet/include/alife/sommet/sommet.hpp` | `tools/tests/projects/isolation/libs/top/include/alife/top/top.hpp` |
| `tools/tests/projets/isolement/libs/sommet/src/sommet.cpp` | `tools/tests/projects/isolation/libs/top/src/top.cpp` |
| `tools/tests/projets/options/autonome` | `tools/tests/projects/options/standalone` |
| `tools/tests/projets/options/autonome/autonome.cpp` | `tools/tests/projects/options/standalone/standalone.cpp` |
| `tools/tests/projets/options/libs/calcul` | `tools/tests/projects/options/libs/arithmetic` |
| `tools/tests/projets/options/libs/calcul/include/alife/calcul` | `tools/tests/projects/options/libs/arithmetic/include/alife/arithmetic` |
| `tools/tests/projets/options/libs/calcul/include/alife/calcul/calcul.hpp` | `tools/tests/projects/options/libs/arithmetic/include/alife/arithmetic/arithmetic.hpp` |
| `tools/tests/projets/options/libs/calcul/src/calcul.cpp` | `tools/tests/projects/options/libs/arithmetic/src/arithmetic.cpp` |
| `tools/tests/projets/options/libs/calcul/tests/test_calcul.cpp` | `tools/tests/projects/options/libs/arithmetic/tests/test_arithmetic.cpp` |
| `tools/tests/projets/options/libs/entetes` | `tools/tests/projects/options/libs/headers` |
| `tools/tests/projets/options/libs/entetes/include/alife/entetes` | `tools/tests/projects/options/libs/headers/include/alife/headers` |
| `tools/tests/projets/options/libs/entetes/include/alife/entetes/quart.hpp` | `tools/tests/projects/options/libs/headers/include/alife/headers/quarter.hpp` |
| `tools/tests/projets/rapidcheck_catch/libs/avec_tests` | `tools/tests/projects/rapidcheck_catch/libs/with_tests` |
| `tools/tests/projets/rapidcheck_catch/libs/avec_tests/include/essai_rapidcheck_catch` | `tools/tests/projects/rapidcheck_catch/libs/with_tests/include/rapidcheck_catch_trial` |
| `tools/tests/projets/rapidcheck_catch/libs/avec_tests/include/essai_rapidcheck_catch/vide.hpp` | `tools/tests/projects/rapidcheck_catch/libs/with_tests/include/rapidcheck_catch_trial/empty.hpp` |
| `tools/tests/projets/rapidcheck_catch/libs/avec_tests/tests/test_vide.cpp` | `tools/tests/projects/rapidcheck_catch/libs/with_tests/tests/test_empty.cpp` |
| `tools/tests/projets/rapidcheck_catch/libs/sans_tests` | `tools/tests/projects/rapidcheck_catch/libs/without_tests` |
| `tools/tests/projets/rapidcheck_catch/libs/sans_tests/include/essai_rapidcheck_catch` | `tools/tests/projects/rapidcheck_catch/libs/without_tests/include/rapidcheck_catch_trial` |
| `tools/tests/projets/rapidcheck_catch/libs/sans_tests/include/essai_rapidcheck_catch/vide.hpp` | `tools/tests/projects/rapidcheck_catch/libs/without_tests/include/rapidcheck_catch_trial/empty.hpp` |
| `libs/core/tests/non_compilation/verifier_non_compilation.cmake` | `libs/core/tests/non_compilation/check_non_compilation.cmake` |
| `scenarios/vitesse` | `scenarios/speed` |
| `scenarios/vitesse/foule.toml` | `scenarios/speed/crowd.toml` |
| `sandbox/verificateur-pool` | `sandbox/pool-checker` |
| `sandbox/verificateur-pool/lancer.sh` | `sandbox/pool-checker/run.sh` |

## Noms nouveaux
> [!note] Reprise retirée par T1.1 (2026-12-31)
> Le code et les tests de la reprise sont partis ([[T1.1 - Outils, dette et CI]], `3df74d2`). La liste reste comme trace de T0.19. `_update_history` et `CampaignTestCase.run_campaign` existent toujours, sans la reprise ; `run_campaign` ne reçoit plus `previous`.

Écrits par T0.19 elle-même, pour la reprise de l'historique : ils n'ont pas d'ancien nom. *Quoi* : « définition », au premier niveau d'un module ; « nom », à l'intérieur de l'une d'elles ; « fonction changée », dont le corps n'est plus celui d'avant. `verify` les connaissait ; `prove_tools.py python` nommait les définitions et la fonction changée, sans les comparer.

| Nom | Fichier | Quoi | Remarque |
|---|---|---|---|
| `convert_history` | `tools/campaign.py` | définition | partie E |
| `find_previous_history` | `tools/campaign.py` | définition | partie E |
| `_PREVIOUS_COLUMNS` | `tools/campaign.py` | définition | partie E, H3 |
| `_PREVIOUS_VALUES` | `tools/campaign.py` | définition | partie E, H3 |
| `_previous_histories` | `tools/campaign.py` | définition | partie E, H2 et H8 |
| `_renaming_advice` | `tools/campaign.py` | définition | partie E, H6 et H8 |
| `_update_history` | `tools/campaign.py` | fonction changée | reprend l'ancien historique |
| `converted` | `tools/campaign.py` | nom |  |
| `previous` | `tools/campaign.py` | nom |  |
| `BEFORE` | `tools/tests/test_campagne.py` | définition | C13, C14 |
| `NOW` | `tools/tests/test_campagne.py` | définition | C13, C14 |
| `LAPTOP` | `tools/tests/test_campagne.py` | définition | C13, C14 |
| `written_history` | `tools/tests/test_campagne.py` | définition | C13, C14 |
| `PreviousHistory` | `tools/tests/test_campagne.py` | définition | C13, C14 |
| `TakenOverHistory` | `tools/tests/test_campagne.py` | définition | C13, C14 |
| `CampaignTestCase.run_campaign` | `tools/tests/test_campagne.py` | fonction changée | reçoit `previous` et `output` |
| `BEFORE_BYTES` | `tools/tests/test_campagne.py` | nom |  |
| `NOW_BYTES` | `tools/tests/test_campagne.py` | nom |  |
| `beside` | `tools/tests/test_campagne.py` | nom |  |
| `check_taken_over` | `tools/tests/test_campagne.py` | nom |  |
| `cited` | `tools/tests/test_campagne.py` | nom |  |
| `crowd` | `tools/tests/test_campagne.py` | nom |  |
| `default_output` | `tools/tests/test_campagne.py` | nom |  |
| `eighths` | `tools/tests/test_campagne.py` | nom |  |
| `era` | `tools/tests/test_campagne.py` | nom |  |
| `former` | `tools/tests/test_campagne.py` | nom |  |
| `history_bytes` | `tools/tests/test_campagne.py` | nom |  |
| `place` | `tools/tests/test_campagne.py` | nom |  |
| `previous` | `tools/tests/test_campagne.py` | nom |  |
| `runs` | `tools/tests/test_campagne.py` | nom |  |
| `same` | `tools/tests/test_campagne.py` | nom |  |

## Noms visibles
Ce qui se tape, se lit dans un fichier ou se cite dans la CI, et n'est donc pas un nom déclaré en Python. Le script ne lisait pas cette section : ces noms se sont changés à la main au commit 4 de la tranche, ou avec les noms de l'étape « visible » qui en dépendent.

**Sous-commandes et options**

| Script | Avant | Après |
|---|---|---|
| `check_gate.py` | `fichiers`, `commit`, `tests` | `files`, inchangées |
| | `--depot`, `--fiche`, `--branche`, `--cible` | `--repository`, `--note`, `--branch`, `--head` |
| | `--porte`, `--courant` | `--gate`, `--head` |
| `check_style.py` | `format`, `inclusions`, `tidy` | inchangée, `includes`, inchangée |
| | `--depot`, `--outil`, `--build`, `--base` | `--repository`, `--tool`, inchangées |
| `measure_instructions.py` | `mesurer`, `comparer` | `measure`, `compare` |
| | `--sortie`, `--tete`, `--seuil`, `--build`, `--base`, `--valgrind` | `--output`, `--head`, `--threshold`, inchangées |
| `campaign.py` | `--sortie` | `--output` |
| `guard_paths.py` | `--role`, `--racine` | inchangée, `--root` |

**Fichiers produits par une campagne et par les mesures**

| Avant | Après |
|---|---|
| `runs/campagnes/<date>/` | `runs/campaigns/<date>/` |
| `rapport.md`, `journal.txt`, `scenarios/` | `report.md`, `log.txt`, inchangé |
| `historique.csv` | `history.csv` |
| colonnes `date`, `commit`, `modifie`, `processeur`, `processeurs` | inchangées, `modified`, `processor`, `processor_count` |
| colonnes `compilateur`, `scenario`, `threads`, `meilleur_ms`, `median_ms` | `compiler`, inchangées, `best_ms`, inchangée |
| valeurs `oui`, `non` | `yes`, `no` |
| mesures d'instructions, clés JSON `comptes`, `echecs` | `counts`, `failures` |
| dossier temporaire `biome-campagne-…` | `biome-campaign-…` |

**CMake, variables d'environnement, étiquettes et codes d'erreur**

| Avant | Après |
|---|---|
| `COUCHE`, `DELAI_TESTS` | `LAYER`, `TEST_TIMEOUT` |
| propriété `ALIFE_BRICK_COUCHE_<nom>` | `ALIFE_BRICK_LAYER_<nom>` ; `ALIFE_BRICKS` inchangée |
| `BIOME_GRAINE_RAPIDCHECK`, `BIOME_GRAINE_CATCH2` | `BIOME_RAPIDCHECK_SEED`, `BIOME_CATCH2_SEED` |
| `[ALIFE-COUCHE]`, `[ALIFE-COUCHE-INVALIDE]` | `[ALIFE-LAYER]`, `[ALIFE-INVALID-LAYER]` |
| `[ALIFE-DELAI]`, `[ALIFE-DOUBLON]` | `[ALIFE-TEST-TIMEOUT]`, `[ALIFE-DUPLICATE]` |
| `[ALIFE-DEP-INCONNUE]`, `[ALIFE-GRAINE-INVALIDE]` | `[ALIFE-UNKNOWN-DEP]`, `[ALIFE-INVALID-SEED]` |
| `[ALIFE-NC-NOM]` | `[ALIFE-NC-NAME]` ; `[ALIFE-ARGUMENTS]` et `[ALIFE-RAPIDCHECK-CATCH]` inchangés |
| `BIOME_TEST_RACINE`, `…_TRAVAIL`, `…_GRAINE` | `BIOME_TEST_ROOT`, `…_WORK_DIR`, `…_SEED` |
| `BIOME_TEST_GENERATEUR`, `…_PLATEFORME`, `…_VCPKG_INSTALLE` | `BIOME_TEST_GENERATOR`, `…_PLATFORM`, `…_VCPKG_INSTALLED` ; les autres inchangées |
| projets d'essai : `BIOME_RACINE`, `ESSAI_*` | `BIOME_ROOT`, `TRIAL_*` |
| étiquettes ctest `outils`, `fumee`, `non_compilation` | `tools`, `smoke`, inchangée |

**`ci.yml`**

| Avant | Après |
|---|---|
| dossiers `tete`, `porte` | `head`, `gate` |
| variables `BRANCHE`, `TETE`, `PORTE`, `porte`, `arbre` | `BRANCH`, `HEAD_SHA`, `GATE`, `gate`, `tree` |
| identifiants d'étapes `porte`, `configuration_debug`, `compilation_debug` | `gate`, `configure_debug`, `build_debug` |
| fichiers `tests-porte.json`, `tests-tete.json`, `instructions-…` | `tests-gate.json`, `tests-head.json`, de même |

**Restent en français** : les noms de tests (`outils:…`, `headless:…`, `test_*.py`, méthodes `test_…`), les champs des fiches (`porte1`, `porte2_commit`, `porte2_exceptions`…), les noms des agents, `/tranche`, le job `integrite`, et les mots qui ouvrent un message (`OK`, `ECHEC`, `BLOQUE`…).

## Noms des bibliothèques
Employés par les outils, déclarés ailleurs.
`Any` `ArgumentParser` `AssertionError` `AttributeError` `BaseException` `BinaryIO` `BytesIO` `Callable` `Collection` `CompletedProcess` `DEVNULL` `EACCES` `EEXIST` `EISDIR` `ENOENT` `ENOSPC` `ENOTDIR` `EPERM` `EROFS` `Error` `Exception` `ExitStack` `Field` `FileExistsError` `FileNotFoundError` `I` `IGNORECASE` `ImportError` `Iterable` `Iterator` `KeyError` `KeyboardInterrupt` `M` `MULTILINE` `Mapping` `ModuleType` `Namespace` `NotImplementedError` `OSError` `PIPE` `Path` `PathLike` `Pattern` `PermissionError` `Popen` `Random` `RecursionError` `RuntimeError` `S` `SEEK_END` `SIGINT` `SIG_IGN` `STDOUT` `S_IWRITE` `Sequence` `StringIO` `SystemExit` `TemporaryDirectory` `TemporaryFile` `TestCase` `TextIOWrapper` `TimeoutExpired` `UnicodeDecodeError` `ValueError` `_testMethodName` `abc` `abs` `absolute` `abspath` `add` `addModuleCleanup` `add_argument` `add_mutually_exclusive_group` `add_parser` `add_subparsers` `admis` `agent_id` `agent_type` `all` `allow_abbrev` `annotations` `any` `append` `argparse` `as_posix` `assertCountEqual` `assertEqual` `assertFalse` `assertGreater` `assertGreaterEqual` `assertIn` `assertIs` `assertIsInstance` `assertIsNone` `assertIsNotNone` `assertLess` `assertLessEqual` `assertNotEqual` `assertNotIn` `assertNotRegex` `assertRaises` `assertRaisesRegex` `assertRegex` `assertTrue` `astuple` `bool` `buffer` `buffering` `bytearray` `bytes` `capture_output` `casefold` `changement` `check` `chmod` `choice` `choices` `chr` `classmethod` `clear` `collections` `communicate` `compile` `contextlib` `contextmanager` `copyfile` `count` `cpu_count` `csv` `dataclass` `dataclasses` `decode` `default` `default_factory` `dest` `detach` `dict` `dir` `divmod` `dumps` `encode` `encoding` `end` `endswith` `ensure_ascii` `enter_context` `enumerate` `errno` `errors` `escape` `exception` `executable` `exist_ok` `exists` `exit` `expanduser` `extend` `fail` `faute` `field` `fields` `file` `fileno` `findall` `finditer` `flags` `float` `flush` `format` `format_exc` `fromkeys` `frozen` `fsync` `fullmatch` `functools` `get` `getattr` `gettempdir` `getvalue` `glob` `group` `hasattr` `hashlib` `help` `hexdigest` `ignore_cleanup_errors` `ignore_errors` `indent` `index` `input` `insert` `int` `intersection` `io` `is_absolute` `is_dir` `is_file` `isinstance` `isprintable` `isspace` `items` `iter` `iterdir` `join` `joinpath` `json` `keepends` `key` `keys` `kill` `killpg` `len` `line_num` `lineterminator` `list` `loads` `localtime` `lower` `lru_cache` `lstrip` `machine` `map` `max` `maxsize` `maxsplit` `metavar` `min` `mkdir` `mkdtemp` `mock` `mode` `monotonic` `name` `newline` `next` `normalize` `object` `onerror` `onexc` `open` `operations` `ord` `os` `parent` `parents` `parse_args` `partition` `parts` `patch` `path` `pathlib` `pathsep` `pendant` `perf_counter` `permission_mode` `pid` `platform` `poll` `pop` `prefix` `print` `processor` `prog` `property` `randint` `random` `randrange` `range` `re` `read` `read_bytes` `read_text` `reader` `reconfigure` `redirect_stdout` `relative_to` `removeprefix` `removesuffix` `replace` `required` `resolve` `returncode` `reversed` `rfind` `rglob` `rmtree` `round` `rsplit` `rstrip` `run` `sample` `search` `seek` `set` `setdefault` `sha256` `shlex` `shuffle` `shutil` `side_effect` `signal` `skipTest` `skipUnless` `sleep` `sorted` `split` `splitlines` `start` `start_new_session` `startswith` `stat` `staticmethod` `statistics` `stdin` `stop` `str` `strerror` `strftime` `strict` `strip` `struct_time` `sub` `subTest` `subprocess` `sum` `super` `suppress` `sys` `system` `tell` `tempfile` `test_ci` `test_ci_conditions` `test_ci_windows` `test_durees` `threads_par_graine` `time` `timeout` `tool_use_id` `traceback` `transcript_path` `tuple` `type` `typing` `unicodedata` `union` `unittest` `unlink` `update` `upper` `values` `verbosity` `version_info` `which` `with_name` `write_bytes` `write_text` `write_through` `writer` `writerow` `zip`
