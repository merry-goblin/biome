# app-headless

**Couche 4.** `biome-headless` exécute un scénario sans interface graphique, avec toutes ses graines, et dit si ses critères sont remplis. C'est l'outil des tests de simulation et des expériences.

État : implémenté (tranche T0.12).

## Emploi
```
biome-headless run <scénario.toml> [--sortie <dossier>] [--remplacer] [--threads <N>] [--threads-par-graine <M>]
biome-headless --aide
```

| Option | Sens | Par défaut |
|---|---|---|
| `--sortie <dossier>` | où écrire les résultats | `runs`, dans le dossier courant |
| `--remplacer` | remplace le résultat précédent de ce scénario ; sans elle, il n'est jamais touché | non |
| `--threads <N>` | graines simulées à la fois, de 1 à 256 | nombre de processeurs |
| `--threads-par-graine <M>` | threads de chaque simulation, de 1 à 256 ; pour une seule grosse simulation | 1 |

Le nombre de threads ne change que la vitesse, jamais un résultat.

Après compilation, le programme est dans `build/release/apps/headless/` sous Linux, et dans `build\win-release\apps\headless\Release\` sous Windows. Format d'un scénario : `scenarios/README.md`.

| Code de sortie | Sens |
|---|---|
| 0 | réussi : tous les critères sont remplis, aucun événement refusé |
| 1 | échoué |
| 2 | demande impossible : arguments, scénario mal écrit, dossier de sortie déjà occupé |
| 4 | erreur en cours de route : disque plein, mémoire, défaut du programme |

La dernière ligne affichée est `VERDICT reussi` ou `VERDICT echoue`.

## Fichiers produits
```
runs/<nom du scénario>/
├── verdict.toml        pour les programmes : verdicts, hash final de chaque graine
├── rapport.md          pour les humains ; seul fichier qui porte une date réelle
└── <graine>/           un dossier par graine : schema.csv, serie_*.csv, evenements_*.csv
```
Les CSV sont décrits dans `libs/metrics/README.md`, où se trouve aussi le mode d'emploi pour Google Sheets et pour Excel.

- Deux exécutions du même scénario donnent les mêmes fichiers, octet pour octet, sauf la ligne `Date :` du rapport.
- Le dossier apparaît d'un coup, une fois complet. Pendant le calcul, il s'appelle `<nom>.tmp`. S'il en reste un après un arrêt brutal, le programme refuse de recommencer et le dit : le supprimer à la main, s'il n'y a pas d'autre exécution en cours et s'il ne contient rien à garder.
- **Ne pas toucher à `<nom>.tmp` pendant le calcul.** S'il est supprimé, ou si des mesures y manquent à la fin, le programme rend le code 4 et ne publie rien.
- `--remplacer` refuse un dossier où se trouve autre chose que ses propres fichiers, une copie de l'un d'eux comprise. Ranger ses notes ailleurs. Un fichier posé là pendant le calcul n'est jamais effacé : le programme dit où il est resté.
- Sous Windows, un fichier resté ouvert (dans Excel, par exemple) empêche le remplacement. Le programme réessaie pendant trois secondes, puis rend le code 4 : rien n'est perdu, le message dit où est le nouveau résultat.
- Si l'ancien résultat ne s'efface pas en entier, le nouveau est tout de même en place : le code est celui du verdict, et un avertissement dit quoi garder, et quel dossier `<nom>.ancien` supprimer.
- Dans le rapport d'une simulation longue (plus de 4 096 mesures, soit 41 s avec la période par défaut), la date d'une valeur est celle du début d'une fenêtre qui en résume plusieurs ; le rapport donne la durée des fenêtres.

Pour lancer d'un coup tous les scénarios de palier et mesurer la vitesse : `python tools/campagne.py` (`tools/README.md`).

## Code
`main.cpp` ne règle que ce qui touche au système (console en UTF-8 et pas de fenêtre d'erreur sous Windows). Tout le reste est dans la bibliothèque `alife_headless` (`src/`), que les tests appellent sans lancer de processus :
- `commande.hpp` : `executer_commande`, tout le programme, et les codes de sortie ;
- `sorties.hpp` : `texte_verdict` et `texte_rapport`.

Contrat détaillé : les en-têtes, `conception/06 Décisions/ADR-0051 Format des scénarios et des verdicts.md` et `conception/07 Tranches/T0.12 - Scénarios et app-headless.md`.
