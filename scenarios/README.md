# Scénarios

Un scénario est une expérience écrite d'avance dans un fichier TOML : d'où part le monde, ce qui lui arrive et quand, combien de temps il tourne, avec quelles graines aléatoires, et **ce qu'on exige de lui**. `biome-headless` l'exécute et rend un verdict (mode d'emploi : `apps/headless/README.md`).

| Dossier | Contenu |
|---|---|
| `graines/` | jeux de graines nommés, partagés par les scénarios |
| `p0/`, puis `p1/`… | scénarios d'acceptation d'un palier : ce qu'il doit savoir faire, avec ses vingt graines |
| `reference/` | états finaux attendus des scénarios de palier, système par système (« États de référence ») |
| `temoins/` | deux scénarios qui vérifient `biome-headless` lui-même : `reussi.toml`, dont tous les critères sont remplis, doit donner « réussi » ; `echoue.toml`, qui contient exprès des critères impossibles à remplir, doit donner « échoué » |
| `vitesse/` | scénarios chronométrés par `tools/campagne.py`, qui ne jugent pas le monde |
| `rapports/` | rapports de campagne versionnés (seul dossier qui n'est pas gelé après une porte) |

Deux scénarios de ces dossiers n'ont jamais le même `nom`.

## Exemple
```toml
[scenario]
nom = "exemple"
duree_s = 5
graines = "reference_20"        # ou une liste : [1, 2, 3]

[monde]
type = "particules"
taille_m = [30, 30]
energie_totale_j = 1000

[population_initiale]
nombre = 200
energie_max_j = 4

[[evenements]]                  # autant de blocs que d'événements
date_s = 2.5
type = "ajouter_particule"
position_m = [15, 15]
energie_j = 3

[[evenements]]
date_s = 4
type = "modifier_parametre"
parametre = "agitation"
valeur = 0.5

[[criteres]]                    # autant de blocs que de critères
metrique = "energie_totale"
condition = "constant_a"
valeur = 1000
tolerance_relative = 1e-12

[[criteres]]
metrique = "particules"
condition = "au_moins"
valeur = 201
au_s = 3
proportion_graines_min = 0.95
```

## Règles générales
- **Rien n'est ignoré.** Une clé inconnue, une valeur du mauvais type ou hors de ses bornes est une erreur, citée avec sa ligne ; toutes sont dites d'un coup.
- **L'unité est à la fin du nom** de la clé : `_s` secondes, `_m` mètres, `_m_s` mètres par seconde, `_j` joules.
- **Le temps** est celui du monde (« neuronal »), en secondes depuis le début. Une durée ou une date est un nombre entier de microsecondes : six décimales au plus, 10⁹ s au plus. Il n'y a pas encore de date en jours, ni de date de départ : aucun monde ne lit le calendrier.
- **Un nombre réel** s'écrit `4`, `4.0` ou `4e0`, jamais avec une virgule : c'est le même nombre. Au-delà d'une quinzaine de chiffres, il est arrondi au plus proche, même écrit sans point (`9007199254740993` devient 9007199254740992). **Un nombre entier** s'écrit sans point, et n'est jamais arrondi. `nan` et `inf` sont refusés partout.
- **Bornes comprises**, sauf mention.
- Le fichier est en UTF-8, en TOML 1.0 : une table `{ … }` tient sur une ligne, sans virgule finale.

## Clés, pour tout monde
| Clé | Valeur | Par défaut | Sens |
|---|---|---|---|
| `scenario.nom` | minuscules sans accent, chiffres, `_` ; une lettre d'abord ; 64 caractères au plus ; pas un nom réservé par Windows (`con`, `prn`, `aux`, `nul`, `com1` à `com9`, `lpt1` à `lpt9`) | obligatoire | nom du dossier de résultats |
| `scenario.duree_s` | durée, plus que 0 | obligatoire | l'état final est mesuré et jugé |
| `scenario.graines` | nom d'un jeu, ou liste d'entiers de 0 à 2⁶³ − 1, tous différents, au moins un | obligatoire | une simulation par graine |
| `monde.type` | `"particules"`, le seul pour l'instant | obligatoire | décide des clés de `monde`, `population_initiale` et `evenements` |
| `evenements.date_s` | date, de 0 à la durée | obligatoire | instant exact où l'événement a lieu ; à date égale, ordre du fichier |
| `evenements.type` | voir plus bas | obligatoire | |
| `criteres.metrique` | nom d'une série mesurée par le monde | obligatoire | |
| `criteres.condition` | `"au_moins"`, `"au_plus"` ou `"constant_a"` | obligatoire | voir « Critères » |
| `criteres.valeur` | réel | obligatoire | |
| `criteres.tolerance_relative` | réel de 0 à 1, pour `constant_a` seulement | 0 | |
| `criteres.au_s` | date d'une mesure, de 0 à la durée | à tout instant | ne juge que cette mesure |
| `criteres.proportion_graines_min` | réel, plus que 0 et au plus 1 | 1 | part des graines qui doivent remplir le critère |

Les sections `scenario` et `monde` et un critère au moins sont obligatoires ; `population_initiale` et `evenements` sont facultatifs.

**Jeu de graines** : `graines = "reference_20"` désigne le fichier `graines/reference_20.toml`, cherché à côté du scénario, puis dans chaque dossier parent. Il contient une seule clé, `graines = [ … ]`. Même forme de nom que `scenario.nom`.

## Critères
Une série de mesures est jugée graine par graine, puis la proportion de graines décide.

| Condition | Remplie par une graine si, pour chaque mesure jugée |
|---|---|
| `au_moins` | mesure ≥ `valeur` |
| `au_plus` | mesure ≤ `valeur` |
| `constant_a` | \|mesure − `valeur`\| ≤ `tolerance_relative` × \|`valeur`\| ; sans tolérance, égalité exacte |

- Sans `au_s`, **toutes** les mesures comptent, de la date 0 à la fin comprise.
- Une mesure qui n'est pas un nombre (NaN), signe d'un calcul faux, fait échouer.
- Un événement que le monde refuse (retirer une particule qui n'existe pas) fait échouer le scénario, quels que soient ses critères.

## Clés du monde de particules (`type = "particules"`)
Un monde factice, sans biologie, qui sert à vérifier la machine (`libs/world/include/alife/world/particules.hpp`).

| Clé | Valeur | Par défaut |
|---|---|---|
| `monde.taille_m` | `[largeur, hauteur]`, chacune de 0,001 à 1 000 000 | obligatoire |
| `monde.topologie` | `"tore"` (ce qui sort d'un côté rentre par l'autre) ou `"murs"` | `"tore"` |
| `monde.energie_totale_j` | de 0 à 10¹⁰⁰ ; particules et réservoir | obligatoire |
| `monde.vitesse_max_m_s` | de 0 à 1 000 000 | 1 |
| `monde.agitation` | de 0 à 1 | 0,1 |
| `monde.portee_echange_m` | de 0 à 1 000 000 | 1 |
| `monde.part_echangee` | de 0 à 1 | 0,5 |
| `monde.periode_mouvement_s` | durée, plus que 0 ; `duree_s` en est un multiple | 0,01 |
| `monde.periode_echange_s` | durée, plus que 0 | 0,02 |
| `population_initiale.nombre` | entier de 0 à 1 000 000 | obligatoire dans sa section |
| `population_initiale.energie_max_j` | de 0 à 10¹⁰⁰ ; `nombre` × `energie_max_j` ne dépasse pas `energie_totale_j` | obligatoire dans sa section |

Sans section `population_initiale`, le monde commence vide.

Deux arrondis à connaître, tous deux ceux du monde :
- **Longueurs, positions et vitesses** y sont gardées avec 7 chiffres environ. Une position est arrondie, puis jugée : sur un côté de 8 m, `7.9999999999` devient 8, donc dehors en tore ; `8.0000000001` devient 8 aussi, donc permis entre des murs.
- **`nombre` × `energie_max_j`** se compare à `energie_totale_j` tel que la machine le calcule : 3 particules de `0.1` dépassent `0.3`, d'un cheveu. Laisser un peu de marge, ou choisir des nombres ronds.

| `evenements.type` | Autres clés |
|---|---|
| `ajouter_particule` | `position_m` : `[x, y]` dans le monde (en tore, le côté lui-même est dehors) ; `vitesse_m_s` : `[x, y]`, chacune de −1 000 000 à 1 000 000, `[0, 0]` par défaut ; `energie_j` : de 0 à 10¹⁰⁰, payée par le réservoir |
| `retirer_particule` | `particule` : son numéro, entier de 1 à 2⁶³ − 1 ; celles du départ sont numérotées à partir de 1, les suivantes à la suite |
| `modifier_parametre` | `parametre` : `"vitesse_max_m_s"`, `"agitation"`, `"portee_echange_m"` ou `"part_echangee"` ; `valeur` : mêmes bornes que la clé de `monde` |

Séries mesurées, à chaque `periode_mouvement_s` : `energie_totale` (J), `energie_reservoir` (J), `particules` (leur nombre), `particules_hors_monde` (toujours 0 si le mouvement est juste).

## États de référence
Le **hash final** d'une graine résume tout l'état du monde à la fin : un seul chiffre qui change le change. `reference/hashes-linux.toml` et `reference/hashes-windows.toml` disent celui qu'on attend, pour chaque graine de chaque scénario de palier. Si l'un d'eux change, la simulation n'est plus la même, au dernier chiffre près, même si tous ses critères sont encore remplis.

```toml
# Un commentaire dit quand, avec quel compilateur et quelle bibliothèque C ces états ont été obtenus.
[p0_particules]
1 = "0x0123456789abcdef"
2 = "0x…"
```
Une seule table par scénario, sous son `nom` ; une ligne par graine, toujours dans une table. Rien d'autre qu'une ligne vide ou un commentaire entier.

- **Qui compare** : la CI, à chaque passage (test `headless:acceptation`) ; `tools/campagne.py`, sur un ordinateur.
- **Un fichier par système** : un même résultat sous Linux et sous Windows n'est pas exigé (ADR-0025), seulement constaté, en comparant les deux fichiers.
- **Un état a changé, et la tranche ne l'avait pas annoncé** : c'est une régression. On ne touche pas à la référence, on cherche la cause.
- **La tranche change la simulation exprès** : elle l'annonce à sa porte, avec les deux fichiers de référence parmi ses `porte2_exceptions`, et Alexandre le valide. Après l'implémentation, le test échoue et affiche la table obtenue : la recopier dans le fichier de son système. Celle de Windows se lit dans le journal de la CI.
- **Quels scénarios** : seulement ceux dont le calcul n'emploie que des opérations à l'arrondi fixé par la norme (+ − × ÷, racine carrée, reste d'une division, conversions). C'est le cas des particules. Un monde qui appelle `sin` ou `exp` changerait d'état à chaque mise à jour de la bibliothèque C, sans qu'aucune erreur soit commise : pas de table pour lui (ADR-0052).

## Étages d'exécution
Voir `conception/04 Méthode/Stratégie de tests.md`.

| Étage | Quand | Quoi |
|---|---|---|
| Fumée | à chaque PR, avec les tests | les témoins ; `p0/particules.toml` avec 1, 2, 8 et 16 threads |
| Campagne | à la main, sur un ordinateur : `python tools/campagne.py` | tous les scénarios de palier, la vitesse, l'historique (`tools/README.md`) |
| Acceptation de palier | à la fin d'un palier | une campagne, et son rapport dans `rapports/` |
