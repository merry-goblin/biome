# scenario — instructions pour Claude

**Couche 3.** Lire un scénario TOML, le simuler avec une graine, juger ses critères.

## Contrat
- Note de conception : `conception/02 Architecture/Briques/scenario.md` (créée à la clôture de T0.12)
- Spécification détaillée : `conception/05 Paliers/Palier 0 - Fondations.md`, tranche T0.12 ; fiche `conception/07 Tranches/T0.12 - Scénarios et app-headless.md` ; `conception/06 Décisions/ADR-0051 Format des scénarios et des verdicts.md`
- Format des fichiers : `scenarios/README.md` (gelé après une porte)
- Interface publique : `include/alife/scenario/` : `scenario.hpp` (`Scenario`, `Critere`, `Condition`, `Evenement`), `lecture.hpp` (`lire_scenario`, `analyser_scenario`, `ScenarioRefuse`, `Erreur`, `texte`), `execution.hpp` (`executer_graine`, `juger`, `dresser_bilan`, `ResultatGraine`, `Constat`, `Bilan`, `BilanCritere`)

## Dépendances autorisées
`core`, `spatial`, `metrics`, `world`, `command`. toml++, dans `src/` seulement.

## Invariants
- Un scénario accepté ne fait lever aucune erreur à `command::Simulation`.
- Le hash d'une graine est celui d'une `Simulation` ordinaire avancée jusqu'à `fin` : ni les mesures, ni les dates des critères n'y changent rien.
- Un NaN ou une absence de mesure fait échouer un critère.
- Les types ne se mélangent pas : `1` convient pour un réel (comme `1.0`, arrondi au `double` le plus proche), jamais `1.0` pour un entier, ni `true` pour un nombre.
- Une position est arrondie en `float`, puis jugée, comme le fait `world`.

## Commandes de la brique
- Tests : `ctest --preset debug -R "^scenario:"`

## Pièges connus
- toml++ : `value<T>()` convertit (`true` en 1, `1.0` en 1) ; employer `value_exact<T>()`. Une table se parcourt par ordre alphabétique, pas dans l'ordre du fichier. Texte et colonne des erreurs changent d'une version à l'autre : ne tester que la ligne. Ne pas définir `TOML_HEADER_ONLY`. Détail : `conception/08 Références/TOML - lire un fichier avec tomlplusplus.md`.
- D'un `double` hors du domaine d'un `float`, la conversion est indéfinie en C++ : écarter les très grandes positions avant de convertir.
- Secondes vers microsecondes : arrondir (`std::llround`), puis vérifier que `n / 1e6` redonne la valeur lue. Tronquer refuserait des dates justes.
- Proportion : diviser (`k / n >= p`), jamais multiplier (`k >= p * n`) : `0.07 * 100` dépasse 7.
- Jeu de graines : ne remonter d'un dossier que si le fichier en est certainement absent. Un accès refusé ou un lien sans cible est une faute ; sinon, le jeu du même nom d'un dossier parent serait pris sans un mot.
- Un critère daté de `fin` : lire le hash avant la microseconde de plus.
