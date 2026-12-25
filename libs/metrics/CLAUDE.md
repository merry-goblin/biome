# metrics — instructions pour Claude

**Couche 0.** Séries temporelles à mémoire bornée, événements datés, export CSV.

## Contrat
- Note de conception : `conception/02 Architecture/Briques/metrics.md`
- Spécification détaillée : `conception/05 Paliers/Palier 0 - Fondations.md`, tranche T0.10 ; fiche `conception/07 Tranches/T0.10 - Séries, événements, export.md` ; `conception/06 Décisions/ADR-0049 Format des mesures et des sorties.md`
- Interface publique : `include/alife/metrics/` : `registre.hpp` (`Registre`), `serie.hpp` (`DefinitionSerie`, `Mesure`, `Fenetre`, `Serie`), `evenements.hpp` (`Champ`, `DefinitionEvenements`, `Evenement`, `Evenements`), `export.hpp` (`exporter`)

## Dépendances autorisées
`core`. Aucune hors bibliothèque standard. Pas `sched`, même dans les tests : `world` (T0.11) relie les deux.

## Invariants
- L'observation ne modifie jamais la simulation : `metrics` ne reçoit que des valeurs, n'emploie aucun tirage, n'attribue aucun identifiant, ne change aucun réglage du programme.
- Mêmes appels, dans le même ordre : mêmes octets dans les fichiers, sous Linux et sous Windows. Ni date réelle, ni chemin, ni nom de machine.
- Une série n'a jamais plus de fenêtres que le réglage du registre ; minimum, maximum et nombre de mesures sont exacts.
- `schema.csv` présent : export complet (programme arrêté, disque plein ; pas une coupure de courant).

## Commandes de la brique
- Tests : `ctest --preset debug -R "^metrics:"`
- Aussi sous ThreadSanitizer (preset `tsan`) : des registres indépendants tournent dans plusieurs threads.

## Pièges connus
- Un nombre s'écrit par `std::to_chars`, avec `std::chars_format::general` pour un `double` ; jamais par `<<`, `std::to_string` ni `std::format`, ni par `to_chars` sans format, dont le résultat va changer. Détail : `conception/08 Références/CSV et nombres en texte.md`.
- NaN : texte écrit par le projet (`nan`), car chaque bibliothèque a le sien. `std::min` et `std::max` avec NaN dépendent de l'ordre des arguments.
- Fichier : ouvrir en `std::ios::binary`, appeler `close()`, puis tester le flux. Le destructeur avale l'erreur d'un disque plein. Détail : `conception/08 Références/Écrire des fichiers avec la bibliothèque standard.md`.
- `std::filesystem::is_empty` accepte aussi un fichier : vérifier d'abord que le chemin est un dossier.
- `std::filesystem::filesystem_error` dérive de `std::runtime_error`, `std::invalid_argument` de `std::logic_error` : un test compare le type exact.
- Durée d'une fenêtre : entier **non signé** de 64 bits ; elle peut dépasser 2^63 − 1.
- MSVC : pas de paramètre du même nom qu'une fonction membre (C4458).
