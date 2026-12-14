---
tags: [adr]
statut: acceptée
date: 2026-12-14
---
# ADR-0041 Périmètre gelé et exceptions déclarées à la porte

Complète [[ADR-0026 Méthode révisée après audit]] (§ 2 et 3) et la règle 2 de `CLAUDE.md`. Issue de la spécification de [[T0.3 - Garde-fous]], qui rend ces règles vérifiables par la machine ([[Audit 2026-12-10]], A9 et A28).

> [!note] Acceptée à la porte de T0.3 (2026-12-14)
> Alexandre a validé les options recommandées aux questions Q1 à Q4 de la fiche de T0.3 (réponses du 2026-12-13, confirmées à la porte). Proposée le 2026-12-13.
> Suivi : commit de la porte `3dd8a72494aa049c9220b8376213fe338e5e984c` (projets de test reformatés, revalidé le 2026-12-14) ; contrôle implémenté dans `tools/check_porte2.py`.

## Contexte
La règle 2 interdit de modifier un test, un critère de scénario, un fichier CMake ou `vcpkg.json` après le commit de la porte. T0.3 la fait vérifier par la CI (`tools/check_porte2.py`) et par des blocages d'agents. En la spécifiant, trois difficultés apparaissent :
1. **Certaines tranches s'implémentent dans des fichiers gelés.** C'est le cas de T0.3 : ses livrables sont surtout des modules CMake, des scripts de contrôle, le workflow de CI et les définitions d'agents. D'autres tranches d'outillage suivront.
2. **La liste des fichiers gelés est incomplète.** On peut affaiblir un test sans toucher aux tests : un filtre dans `CMakePresets.json`, une étape retirée du workflow de CI, une règle de clang-tidy désactivée, le script de contrôle lui-même, un benchmark, un jeu de graines.
3. **Le nombre de tests ne suffit pas.** Supprimer un test et en ajouter un autre le laisse constant.

Options envisagées pour la première difficulté : dispenser T0.3 du contrôle et faire vérifier les fichiers à la main par le relecteur ; ou déclarer dans la fiche, à la porte, les fichiers gelés que l'implémentation doit modifier.

## Décision
1. **Périmètre gelé** après le commit de la porte (motifs relatifs à la racine du dépôt) : `libs/*/tests/**`, `libs/*/bench/**`, `apps/*/tests/**`, `scenarios/**` sauf `scenarios/rapports/**`, `tools/**`, `cmake/**`, tout `CMakeLists.txt`, tout fichier `*.cmake`, `CMakePresets.json`, `vcpkg.json`, `vcpkg-configuration.json`, `.clang-format`, `.clang-tidy`, `.github/**`, `.claude/**`. La liste n'est définie qu'à un endroit, `tools/check_porte2.py`, que les blocages d'agents réutilisent.
2. **Exceptions déclarées à la porte.** Quand l'implémentation d'une tranche porte elle-même sur des fichiers gelés, l'architecte les liste un par un dans le champ `porte2_exceptions` de l'en-tête de la fiche, et Alexandre les valide avec la spécification. Le contrôle lit ce champ **dans la fiche telle qu'elle était au commit de la porte** : une exception ajoutée ensuite est sans effet. Un fichier de test n'est jamais une exception.
3. **Aucun test ne disparaît.** Sur chaque PR de tranche, la CI compile le commit de la porte et la tête de la branche (Linux, preset `release`) et compare les **noms** des tests découverts par ctest. Un test présent à la porte et absent ensuite fait échouer la PR, sans exception possible.
4. **On compare des états, pas un historique.** Le contrôle compare l'état au commit de la porte et l'état de la tête de la branche ; un fichier modifié puis restauré à l'identique passe. En conséquence, après la porte, on ne fusionne pas `main` dans la branche de tranche ; si la branche doit être rebasée, le nouveau commit de la porte est réinscrit dans la fiche avec l'accord d'Alexandre.
5. **Deux barrières.** Les blocages des agents (Claude Code) sont une première barrière, en partie heuristique pour les commandes shell : une commande de l'implémenteur qui cite un fichier gelé est refusée, même pour le lire. La CI fait foi.

## Conséquences
- (+) T0.3 se contrôle avec son propre outil ; le mécanisme d'exceptions resservira pour les tranches d'outillage.
- (+) Une exception ne peut pas s'étendre en silence : elle est visible à la porte, une ligne par fichier.
- (+) Un test remplacé par un autre est détecté, ce que le simple nombre de tests ne permettait pas.
- (−) Un job de CI de plus sur chaque PR de tranche, de l'ordre de deux compilations.
- (−) Toute modification imprévue d'un fichier gelé après la porte demande une nouvelle porte.
- Fait à la clôture de T0.3 (2026-12-14) : mise à jour de la règle 2 de `CLAUDE.md`, de [[Méthode de développement]], d'[[Agents et orchestration]] et du gabarit de fiche de tranche (champ `porte2_exceptions`).

## Liens
[[ADR-0008 Tests écrits avant le code par un agent distinct]] · [[ADR-0026 Méthode révisée après audit]] · [[T0.3 - Garde-fous]] · [[Audit 2026-12-10]]
