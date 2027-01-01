# viewer

**Couche 4.** La logique du visualiseur, sans SDL ni Dear ImGui : elle se compile et se teste partout. La fenêtre et le dessin sont dans `apps/viewer`.

Dépend de `core`, `spatial`, `world` et `command`.

État : spécifié (tranche T1.2), squelettes.

En-têtes publics (`include/alife/viewer/`) :
- `camera.hpp` : `Camera`, du monde en mètres à l'image en pixels, et retour ; déplacer, approcher, cadrer.
- `time_control.hpp` : `TimeControl`, jusqu'où avancer le monde pendant une image : pause, pas à pas, vitesse, budget.
- `frame.hpp` : `advance_frame`, la boucle qui avance la simulation ; `summarize`, images par seconde et durées.
- `disks.hpp` : `prepare_disks`, la liste des disques visibles, avec leur couleur.
- `options.hpp` : la ligne de commande de `biome-viewer` et ses codes de sortie.
- `worlds.hpp` : les départs que le programme sait ouvrir en attendant les scénarios (T1.3), et la mire.

Contrat détaillé : les en-têtes, `conception/06 Décisions/ADR-0057 Visualiseur séparé et facultatif.md` et `conception/07 Tranches/T1.2 - Visualiseur sur le monde de particules.md`.
