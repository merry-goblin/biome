# viewer — instructions pour Claude

**Couche 4.** Logique du visualiseur, sans SDL ni Dear ImGui.

## Contrat
- Spécification : fiche `conception/07 Tranches/T1.2 - Visualiseur sur le monde de particules.md` ; `conception/06 Décisions/ADR-0057 Visualiseur séparé et facultatif.md`
- Interface publique : `include/alife/viewer/` : `camera.hpp`, `time_control.hpp`, `frame.hpp`, `disks.hpp`, `options.hpp`, `worlds.hpp`

## Dépendances autorisées
`core`, `spatial`, `world`, `command`. Jamais SDL, Dear ImGui ni ImPlot : ils restent dans `apps/viewer`.

## Invariants
- Regarder ne change rien : à un instant donné, le hash est celui d'une simulation avancée d'un coup.
- Le monde ne se lit qu'en lecture seule ; agir passe par `command`.
- Aucune lecture d'horloge ici : le temps réel est reçu en argument.

## Commandes de la brique
- Tests : `ctest --preset debug -R "^viewer:"`

## Pièges connus
- Deux temps : celui du monde (`core::Instant`, `core::Step`) et celui de la montre (`std::chrono::microseconds`).
- y monte dans le monde et descend dans l'image.
- `next_stop` n'est garanti qu'après `begin_frame` ; `advance_frame` fait les deux.
- `toggle_pause` à la reprise oublie les pas demandés.
- Visibilité des disques calculée en float, sur le centre et le rayon déjà arrondis.
