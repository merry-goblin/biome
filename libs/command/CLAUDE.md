# command — instructions pour Claude

**Couche 3.** Commandes datées, journal, rejeu : la seule voie pour agir sur un monde.

## Contrat
- Note de conception : `conception/02 Architecture/Briques/command.md`
- Spécification détaillée : `conception/05 Paliers/Palier 0 - Fondations.md`, tranche T0.11 ; fiche `conception/07 Tranches/T0.11 - Monde de particules, commandes, rejeu.md` ; `conception/06 Décisions/ADR-0050 Commandes datées, journal et rejeu.md`
- Interface publique : `include/alife/command/` : `commandes.hpp` (`AjouterParticule`, `RetirerParticule`, `ModifierParametre`, `Commande`), `simulation.hpp` (`Entree`, `Simulation`)

## Dépendances autorisées
`core`, `metrics`, `world`.

## Invariants
- Départ + journal → même simulation : même hash à chaque instant, même journal (au sens de `==`, sauf si une commande contient un NaN, jamais égal à lui-même).
- Entre deux appels, toutes les commandes datées de `maintenant()` ou d'avant sont appliquées, aucune des autres.
- Avancer en une ou en plusieurs fois donne le même résultat.
- Une commande n'est jugée que par le monde, au moment où elle s'applique. `command` ne vérifie que la date.

## Commandes de la brique
- Tests : `ctest --preset debug -R "^command:"`

## Pièges connus
- À date égale, garder l'ordre des appels : insérer **après** les commandes de même date.
- Datée de la fin de l'avancement, une commande est appliquée par cet avancement, pas par le suivant.
- L'ordre du journal est celui de l'application : le soumettre tel quel redonne le même ordre.
