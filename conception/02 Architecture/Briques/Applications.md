---
tags: [brique, application]
couche: 4
statut: en cours
---
# Applications

## app-headless (palier 0)
**Livrée** par [[T0.12 - Scénarios et app-headless]]. Exécutable `biome-headless`, sans interface graphique. C'est l'outil des tests de scénario et des expériences.

```
biome-headless run <scénario.toml> [--output <dossier>] [--replace] [--threads <N>] [--threads-per-seed <M>]
biome-headless --help
```

- Lance toutes les graines d'un scénario, en parallèle, et rend un **verdict** pour chaque critère ([[scenario]]).
- Écrit `<sortie>/<nom>/` (`runs` par défaut) : `verdict.toml`, `report.md` et un dossier de CSV par graine. Des tableaux, pas de courbes.
- Codes de sortie : 0 réussi, 1 échoué, 2 demande refusée, 4 erreur en cours de route.
- Le dossier apparaît complet ou pas du tout. Rien d'étranger n'est effacé. Règles : [[ADR-0051 Format des scénarios et des verdicts]].
- Dépend de `core`, `metrics`, `world`, `command` et [[scenario]]. Une bibliothèque de couche 4, plus un `main` court.

Mode d'emploi : `apps/headless/README.md`. Format d'un scénario : `scenarios/README.md`.

## Campagne (palier 0)
**Livrée** par [[T0.13 - Acceptation du palier]]. `python tools/campaign.py` n'est pas une application C++ : c'est un script qui compile, lance les scénarios de palier avec `biome-headless`, compare les états finaux, chronomètre `scenarios/speed/crowd.toml` et écrit un rapport sous `runs/campaigns/`. Mode d'emploi : `tools/README.md` ; règles : [[ADR-0052 États de référence et campagne sur un ordinateur]].

## app-viewer (palier 1)
**Première partie livrée** par [[T1.2 - Visualiseur sur le monde de particules]] : exécutable `biome-viewer`, construit sur option (`-DBIOME_BUILD_VIEWER=ON`), mince au-dessus de [[viewer]]. Mode d'emploi, commandes et codes de sortie : `apps/viewer/README.md`. Sous Linux, il dessine dans un fichier mais n'ouvre pas de fenêtre ([[ADR-0060 Recette imgui modifiée dans le dépôt]]).

### Comment ça marche
Temps, caméra et disques : [[viewer]]. Ici, ce que fait le programme.

- **Une image** : événements, commandes, `advance_frame`, disques, dessin, panneau. Tout sur un seul thread.
- **Clavier et souris** sont lus par Dear ImGui, qui reçoit tous les événements SDL ; ils vont au panneau s'il les demande. Flèche droite : un pas ; avec Maj : 100.
- **Dessin** : la même scène pour la fenêtre et la mire (fond, sol, disques en cercles de Dear ImGui), puis SDL GPU. Aucun shader à écrire.
- **Panneau** : date du monde en secondes, « Pause » ou la vitesse choisie, vitesse obtenue, images par seconde et durée médiane (résumées toutes les 500 ms), disques dessinés, rappel des touches. En pause, la vitesse choisie n'est pas montrée ; les flèches la changent quand même.
- **Fenêtre réduite** : rien n'est dessiné, le monde continue.
- **`--measure`** : 11 000 disques, synchronisation verticale coupée si la carte l'accepte, 10 s monde arrêté puis 10 s à × 1, chacune après 1 s d'échauffement. Commandes ignorées, panneau fixe ; une ligne « Attention » signale une taille d'image qui a changé. Sur un écran à 144 Hz, un monde lourd descend à environ 70 images par seconde à cause du budget de 12 ms (estimation).
- **`--image`** : dessine la mire, pas le monde, dans un BMP, sans fenêtre ; le test `biome-viewer:image` la relit pixel par pixel. Code 5 sans carte graphique, même logicielle : ctest dit « Skipped ».

**Contrôle.** La CI n'a ni écran ni mesure de vitesse : fenêtre, textes, fluidité et vraies cartes ne sont vus que par Alexandre.

| Quoi | Fichier (`apps/viewer/src/`) | Fonction |
|---|---|---|
| Choix du mode, codes de sortie | `application.cpp` | `run_application` |
| Boucle image par image ; clavier et souris | `live_view.cpp` | `LiveView::run`, `LiveView::follow_commands` |
| Dessin commun | `scene.cpp` | `draw_scene`, `render_frame` |
| Panneau | `panel.cpp` | `draw_panel` |
| Fenêtre et carte | `window.cpp`, `gpu.cpp` | `Window`, `create_device` |
| Mesure | `measure.cpp` | `measure_smoothness`, `Measurement::add` |
| Mire dans un fichier | `test_card_image.cpp` | `draw_test_card` |

### Prévu ensuite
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
