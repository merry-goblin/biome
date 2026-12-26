# app-headless — instructions pour Claude

**Couche 4.** `biome-headless` : exécuter un scénario avec toutes ses graines, écrire les résultats, rendre un verdict par son code de sortie.

## Contrat
- Note de conception : `conception/02 Architecture/Briques/Applications.md`
- Spécification détaillée : `conception/05 Paliers/Palier 0 - Fondations.md`, tranche T0.12 ; fiche `conception/07 Tranches/T0.12 - Scénarios et app-headless.md` ; `conception/06 Décisions/ADR-0051 Format des scénarios et des verdicts.md`
- Interface publique : `include/alife/headless/` : `commande.hpp` (`executer_commande`, codes de sortie), `sorties.hpp` (`texte_verdict`, `texte_rapport`) ; mode d'emploi : `README.md`

## Dépendances autorisées
`core`, `metrics`, `world`, `command`, `scenario`. toml++, dans les tests seulement (relire `verdict.toml`).

## Invariants
- Mêmes octets quel que soit le nombre de threads, sauf la ligne `Date :` du rapport. Ni chemin, ni durée de calcul, ni nombre de threads dans un fichier.
- Rien d'étranger n'est jamais effacé. Un résultat est complet ou absent.
- **Aucun effacement récursif** (`std::filesystem::remove_all`) dans `src/` : tout passe par `effacer` (`fichiers.hpp`), qui n'efface que des fichiers dont le programme connaît le nom, et des dossiers vides. Un contrôle fait avant d'effacer ne protège pas de ce qui arrive après lui.
- Une fois le nouveau résultat en place, aucune erreur ne change plus le code : c'est celui du verdict.
- Aucune logique de simulation ici.
- Les ouvriers n'affichent rien ; le thread appelant écrit tout, une fois le calcul fini.

## Commandes
- Tests : `ctest --preset debug -R "^headless:"`. Ceux qui lancent le vrai programme (modules Python, étiquette `fumee`) : `ctest --preset debug -L fumee`.
- Aussi sous ThreadSanitizer (preset `tsan`) : plusieurs graines tournent à la fois.

## Pièges connus
- Un chemin reste un `std::filesystem::path` ; pour l'afficher, `generic_u8string()`. `string()` et `<<` changent l'encodage ou ajoutent des guillemets. Détail : `conception/08 Références/Programme en ligne de commande sous Linux et Windows.md`.
- Une exception qui sort d'un thread arrête le programme : chaque graine attrape les siennes.
- Prendre `<nom>.tmp` avant de regarder si `<nom>` existe, jamais l'inverse : sinon une autre exécution peut finir entre les deux.
- `std::filesystem::rename` d'un dossier vers un dossier vide réussit sous Linux et échoue sous Windows : ne viser que des noms libres, et le vérifier avant chaque essai.
- Sous Windows, un nom pris et un fichier tenu par un antivirus peuvent donner la même erreur, « accès refusé » : c'est l'absence du nom voulu, et non le code d'erreur, qui dit s'il faut réessayer. Entre deux essais, rendre la main (`sleep_for`) : une boucle serrée gêne le programme qui tient le fichier.
- **Ne parcourir que ses propres dossiers.** Windows refuse de renommer un dossier que quelqu'un parcourt : une exécution refusée qui fait l'inventaire de `<nom>.tmp` ou de `<nom>.ancien` peut empêcher l'autre de publier. Sans le verrou, regarder au plus si un nom existe (`regarder`). Linux ne le montre pas.
- `metrics::exporter` recrée les dossiers parents : si `<nom>.tmp` est supprimé pendant le calcul, il réapparaîtrait, incomplet. Créer d'abord le dossier de la graine par `create_directory`, et s'arrêter s'il existe déjà ; puis vérifier chaque fichier écrit avant de publier (`campagne.cpp`).
- Un nouveau fichier écrit par le programme, ou par `metrics`, doit être connu de `fichiers.cpp` : sinon il est pris pour un fichier étranger, et ne s'efface plus.
- « Je n'ai pas pu regarder » n'est ni « il n'y a rien » ni « le nom est pris » (`Presence`) : refuser, et dire la raison du système. Jamais `error_code::message()`, qui n'est pas en UTF-8 sous Windows (`messages.hpp`).
- `for (c : chemin.filename().native())` lit un objet déjà détruit : garder `filename()` dans une variable.
- Un réel dans `verdict.toml` doit rester un réel pour TOML : `100.0`, pas `100`.
