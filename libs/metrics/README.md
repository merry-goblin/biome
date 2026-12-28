# metrics

**Couche 0.** Garder la trace d'une simulation : des courbes, des événements datés, et leur écriture en fichiers CSV. Observer ne change jamais ce qui est observé.

Dépend de `core` seulement (temps, identifiants). Ne connaît ni l'état simulé, ni `sched`.

État : implémenté (tranche T0.10).

En-têtes publics (`include/alife/metrics/`) :
- `registry.hpp` : `Registry`, toutes les mesures d'une exécution. On y ajoute des séries et des types d'événements ; on y retrouve une série par son nom. Les règles d'emploi y sont.
- `series.hpp` : `Series` (`record`, `windows`, `last`), `Window`, `SeriesDefinition`.
- `events.hpp` : `EventLog` (`append`, `count`, `event`), `EventDefinition`, `EventField`.
- `export.hpp` : `export_csv`, qui écrit les fichiers.

Privé (`src/`) : `rules.hpp` et `rules.cpp`, la forme des textes d'une déclaration, commune aux séries et aux événements. Tout ce qui touche au disque est dans `export.cpp`.

Règles d'emploi :
- **Une exécution, un registre.** Un seul thread à la fois : mesurer et noter depuis la phase `resolve` d'un système, ou entre deux avancements ; jamais depuis un lot.
- **Une mesure datée de t décrit l'état à l'instant t**, avant les pas qui commencent à t : le système qui mesure passe le premier. L'état de départ est ainsi mesuré.
- **Une série garde au plus 4 096 fenêtres** (réglable) : minimum, maximum et nombre de mesures restent exacts, quelle que soit la durée. Une valeur qui n'existe pas ne se mesure pas ; NaN, lui, est gardé et se propage : c'est le signe d'un calcul faux.
- **Tous les événements sont gardés** : la mémoire croît avec leur nombre.
- `export_csv` refuse un dossier qui contient déjà quelque chose.

## Fichiers produits
| Fichier | Une ligne par | Colonnes |
|---|---|---|
| `series_<nom>.csv` | fenêtre de temps | `start_us`, `end_us` (non comprise), `count`, `mean`, `minimum`, `maximum` |
| `events_<nom>.csv` | événement | `t_us`, `entity` (0 : aucune), puis les champs du type |
| `schema.csv` | colonne des autres fichiers | `file`, `column`, `type` (`integer` ou `real`), `unit`, `description` |

Temps en microsecondes de temps neuronal ; un jour en dure 240 000 000 avec le calendrier par défaut. Si `schema.csv` manque, l'export a été interrompu : le dossier est à jeter. S'il est là, l'export est complet, sauf après une coupure de courant, dont rien ne protège.

**Avec pandas** (sans `round_trip`, le dernier chiffre d'une valeur sur trois environ est perdu) :
```python
import pandas as pd

energy = pd.read_csv("series_energy.csv", float_precision="round_trip")
energy["day"] = energy["start_us"] / 240_000_000
mean = (energy["mean"] * energy["count"]).sum() / energy["count"].sum()  # pondérée
```

**Avec un tableur en français**, les nombres à point décimal posent problème : le tableur attend une virgule, et les prend pour du texte. Aucun des deux remèdes ci-dessous n'a été essayé.

*Google Sheets.* Constaté le 2026-12-26 : le fichier s'ouvre bien, en six colonnes ; les entiers sont des nombres, mais les réels (`mean`, `minimum`, `maximum`) restent du texte.
1. Dans une feuille de calcul vide : *Fichier* > *Paramètres* > *Paramètres régionaux*, choisir « États-Unis », enregistrer.
2. Dans cette même feuille : *Fichier* > *Importer*, et choisir le CSV.

*Excel* (d'après la documentation de Microsoft). Ne pas double-cliquer : tout resterait dans la première colonne.
1. *Données* > *À partir d'un fichier texte/CSV*, choisir le fichier, délimiteur « Virgule ».
2. Ouvrir l'éditeur Power Query (*Transformer les données*) ; à droite, dans *Étapes appliquées*, la roue dentée de l'étape *Source*.
3. Choisir des paramètres régionaux à point décimal, par exemple « Anglais (États-Unis) », valider, puis charger.

Contrat détaillé : les en-têtes, `conception/02 Architecture/Briques/metrics.md`, `conception/06 Décisions/ADR-0049 Format des mesures et des sorties.md` et `conception/07 Tranches/T0.10 - Séries, événements, export.md`.
