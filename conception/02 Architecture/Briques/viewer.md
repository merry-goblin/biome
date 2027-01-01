---
tags: [brique, application]
couche: 4
dépend_de: [core, spatial, world, command]
statut: en cours
palier: 1
---
# viewer

**But.** La logique du visualiseur, sans SDL ni Dear ImGui : compilée et testée partout ([[ADR-0057 Visualiseur séparé et facultatif]]). La fenêtre et le dessin sont dans [[Applications]] (`app-viewer`).

**Livrée** par [[T1.2 - Visualiseur sur le monde de particules]]. Ouvrir un scénario viendra en T1.3 ; sélection, courbes et commandes émises en T1.7.

**Interface publique** : `libs/viewer/include/alife/viewer/`. Les commentaires des en-têtes sont le contrat.

**Invariants**
- Regarder ne change rien : à un instant donné, le hash est celui d'une simulation avancée d'un coup.
- Le monde se lit en lecture seule ; agir passe par [[command]].
- Aucune horloge ici : le temps réel est reçu en argument.

## Comment ça marche
**Pourquoi.** Voir le monde est le seul moyen de juger les phénomènes du palier. Deux risques : que regarder change le résultat (exclu : avancer en une ou plusieurs fois revient au même, [[ADR-0050 Commandes datées, journal et rejeu]]) ; qu'un monde lourd fige la fenêtre (réglé par un budget de temps).

**Départ.** 400 particules sur 30 × 30 m, en tore, graine 1, **agitation 0** : elles vont tout droit (7,4 m en 10 s, contre 0,23 m à l'agitation 0,1 du palier 0). La mesure emploie 11 000 particules sur 100 × 100 m.

**Le temps**, à chaque image :
1. Temps dû au monde : temps réel × vitesse, en microsecondes entières ; le reste de la division sert à l'image suivante. Une image de plus de 100 ms compte pour 100 ms.
2. On avance par morceaux d'un pas de mouvement (10 ms) jusqu'à ce but.
3. Avant chaque morceau, après 12 ms réelles de simulation, on s'arrête : le retard est **oublié**, le monde ralentit, la fenêtre reste vivante.

Vitesses : × 0,1, 0,25, 0,5, 1, 2, 5, 10, 20, 50, 100, 200, 500, puis maximale (le budget seul arrête). Démarrage en marche à × 1. Un pas demandé met en pause et avance d'un pas exactement ; le budget ne le fait jamais perdre, mais **reprendre la marche oublie les pas restants**.

*À refaire à la main.* Monde à 50 ms, × 2, image précédente de 16,667 ms : but 83,334 ms, morceaux 60, 70, 80, 83,334. Si chaque morceau prend 5 ms réelles, on s'arrête à 80 ms et les 3,334 ms restantes sont oubliées.

**La caméra.** Un centre `C` et une échelle `s` en pixels par mètre : `x écran = L/2 + (x − C.x) × s`, `y écran = H/2 − (y − C.y) × s`. Cadrer : `s = 0,95 × min(L/largeur, H/hauteur)`, soit 25,33 px/m pour 1280 × 800 et 30 m ; le point (10 ; 20) est alors en (513,3 ; 273,3). Un cran de molette multiplie `s` par 1,2 et garde ce qui est sous la souris ; de 0,5 à 64 fois le cadrage. Le centre ne sort pas du monde. Une vue jamais déplacée se recadre quand la fenêtre change de taille.

**Les disques.** Rayon 0,25 m, 1,5 px au moins. Du bleu (40, 80, 200 ; 0 J) au jaune (240, 200, 40 ; 4 J) : à 1 J, (90, 110, 160). Seuls les disques visibles sont gardés. En tore, un disque au bord n'est pas répété en face. Les couleurs s'uniformisent en une trentaine de secondes du monde : les particules échangent leur énergie.

**Contrôle.** Des tests tirent au hasard vitesses, pauses et horloge, et comparent le hash à celui d'une simulation avancée d'un coup. Ils ne prouvent ni la fluidité ni la lisibilité.

**Choix** : toutes les valeurs ci-dessus ; aucune position intermédiaire entre deux pas (à × 0,1, une particule avance par petits sauts) ; simulation sur un seul thread, celui du dessin.

| Quoi | Fichier (`libs/viewer/src/`) | Fonction |
|---|---|---|
| But, morceaux, budget, pas à pas | `time_control.cpp` | `begin_frame`, `next_stop`, `request_steps` |
| Boucle qui avance la simulation ; images par seconde | `frame.cpp` | `advance_frame`, `summarize` |
| Caméra | `camera.cpp` | `to_screen`, `zoom`, `drag`, `resize` |
| Disques et couleurs | `disks.cpp` | `prepare_disks`, `energy_color` |
| Mondes de départ et mire | `worlds.cpp` | `starting_world`, `crowded_world`, `test_card` |
| Ligne de commande | `options.cpp` | `parse_options` |

**Tests clés**
- N1 : tables de la caméra, du temps et des couleurs.
- N2 : regarder ne change rien ; aller et retour de la caméra ; disques comparés à un examen un par un.

**Budgets** : 10 s de tests en `debug` ([[ADR-0045 Sobriété et durée des tests]]) ; 1 s constatée.

**Réutilisable ailleurs ?** Non.
