---
tags: [brique, application]
couche: 4
statut: en cours
---
# Applications

## app-headless (palier 0)
**Livrée** par [[T0.12 - Scénarios et app-headless]]. Exécutable `biome-headless`, sans interface graphique. C'est l'outil des tests de scénario et des expériences.

```
biome-headless run <scénario.toml> [--sortie <dossier>] [--remplacer] [--threads <N>] [--threads-par-graine <M>]
biome-headless --aide
```

- Lance toutes les graines d'un scénario, en parallèle, et rend un **verdict** pour chaque critère ([[scenario]]).
- Écrit `<sortie>/<nom>/` (`runs` par défaut) : `verdict.toml`, `rapport.md` et un dossier de CSV par graine. Des tableaux, pas de courbes.
- Codes de sortie : 0 réussi, 1 échoué, 2 demande refusée, 4 erreur en cours de route.
- Le dossier apparaît complet ou pas du tout. Rien d'étranger n'est effacé. Règles : [[ADR-0051 Format des scénarios et des verdicts]].
- Dépend de `core`, `metrics`, `world`, `command` et [[scenario]]. Une bibliothèque de couche 4, plus un `main` court.

Mode d'emploi : `apps/headless/README.md`. Format d'un scénario : `scenarios/README.md`.

## Campagne (palier 0)
**Livrée** par [[T0.13 - Acceptation du palier]]. `python tools/campagne.py` n'est pas une application C++ : c'est un script qui compile, lance les scénarios de palier avec `biome-headless`, compare les états finaux, chronomètre `scenarios/vitesse/foule.toml` et écrit un rapport sous `runs/campagnes/`. Mode d'emploi : `tools/README.md` ; règles : [[ADR-0052 États de référence et campagne sur un ordinateur]].

## app-viewer (palier 1)
- SDL3 avec son **API GPU** (capable de rendu 3D au palier 10) + Dear ImGui + ImPlot.
- Rendu 2D du monde, contrôle du temps (pause, pas à pas, accéléré, vitesse maximale).
- Inspecteurs : plante (budget, allocation), animal (métabolisme, sens, **cerveau en direct**).
- Courbes de populations et de bilans ; couleur par espèce détectée ([[ADR-0032 Espèces fondatrices et pollinisation]]).
- Rendu du vent : végétation qui ondule, particules de pollen et de graines, fumée ; purement visuel ([[ADR-0039 Vent]]).
- Outils « démiurge » (modifier l'environnement, ajouter ou retirer des organismes, bifurquer). Ils passent **uniquement** par [[command]] (`Simulation`), qui ne donne le monde qu'en lecture.
- Journal des commandes écrit dans un fichier ([[ADR-0050 Commandes datées, journal et rejeu]], point 4) ; un refus s'affiche à l'utilisateur.

## app-neurolab (palier 5)
- Bac à sable pour [[neuro]] seul : un neurone ou un petit circuit.
- Protocoles de stimulation (créneaux de courant, appariements pré/post, trains à haute fréquence).
- Tracés : potentiel de membrane, calcium, vésicules, poids, neuromodulateurs.
- Sert à mettre au point les modèles **avant** de les brancher sur un animal.
