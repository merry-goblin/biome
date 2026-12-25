# world — instructions pour Claude

**Couche 3.** Compose un monde : état, systèmes et leur ordre, mesures. Au palier 0 : le monde de particules, réservé à la vérification.

## Contrat
- Note de conception : `conception/02 Architecture/Briques/world.md`
- Spécification détaillée : `conception/05 Paliers/Palier 0 - Fondations.md`, tranche T0.11 ; fiche `conception/07 Tranches/T0.11 - Monde de particules, commandes, rejeu.md` ; `conception/06 Décisions/ADR-0050 Commandes datées, journal et rejeu.md`
- Interface publique : `include/alife/world/particules.hpp` (`Particule`, `Parametres`, `Parametre`, `Depart`, `Refus`, `Reponse`, `MondeParticules`)

## Dépendances autorisées
`core`, `spatial`, `sched`, `metrics`. Jamais `command`, qui dépend de `world`.

## Invariants
- Énergie des particules + réservoir = `Depart::energie_totale`, à 10⁻¹² près en relatif, à chaque pas. Aucune énergie négative.
- Toute particule est dans l'espace du monde, à z = 0.
- Particules rangées par identifiant croissant, à tout moment.
- Même hash avec 1, 2, 8 et 16 threads, avec et sans registre, à chaque pas.
- Un refus ne change rien.

## Commandes de la brique
- Tests : `ctest --preset debug -R "^world:"`
- **Toujours aussi** sous ThreadSanitizer : preset `tsan`

## Pièges connus
- Les formules du contrat sont fixées, ordre des opérations compris : un test les recalcule et compare les hash.
- Échange : tout calculer dans `preparer` d'après les énergies d'avant, appliquer dans `resoudre`. Chaque paire une fois, i étant le plus petit identifiant. Le rang d'une voisine est `Resultat::indice`, jamais son identifiant : après un retrait, les deux diffèrent.
- Retrait : garder l'ordre des identifiants ; ne pas mettre la dernière particule à la place de la retirée.
- Échange, une case par lot, réemployée d'un pas à l'autre : `preparer` donne d'abord aux tableaux de travail la taille exacte du pas. Garder ce redimensionnement : sans lui, après des retraits, d'anciennes cases seraient relues, et aucun test ordinaire ne le voit.
- Conservation « en relatif » : un réservoir bien plus grand que l'énergie des particules cache une fuite. Dans un test, garder les deux du même ordre.
- Rien d'autre que +, −, ×, ÷, racine et `fmod` dans l'état : ni `sin`, ni `cos`, ni `exp` ; ces fonctions diffèrent d'un système à l'autre, et sous Windows entre Debug et Release.
- MSVC : pas de paramètre du même nom qu'une fonction membre (C4458) ; ici `depart`, `parametres`, `particules`, `reservoir`, `hash`.
