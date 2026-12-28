# world

**Couche 3.** Composer un monde à partir des autres briques : son état, ses systèmes, leur ordre, ses mesures.

Dépend de `core`, `spatial`, `sched` et `metrics`. Les briques des modèles (`flora`, `fauna`…) s'ajouteront à partir du palier 1.

État : implémenté (tranche T0.11).

Contenu au palier 0 : le **monde de particules**, factice et sans biologie. Il sert à vérifier l'usine : même résultat quel que soit le nombre de threads, énergie conservée, rejeu exact. Aucun modèle ne s'appuie dessus.

En-tête public (`include/alife/world/`) :
- `particles.hpp` : `ParticleWorld` ; ce qu'il faut pour le créer (`Setup`, `Parameters`) ; ce qu'il contient (`Particle`) ; ce que donne une modification (`Response`, `Rejection`).

Ce qui se passe, dans l'ordre, à chaque instant :

| Ordre | Système | Horloge | Fait |
|---|---|---|---|
| — | commandes datées de cet instant | aucune | entre deux avancements, par `command` |
| 1 | mesure (s'il y a un registre) | celle du mouvement | énergie totale, réservoir, nombre de particules, particules hors du monde |
| 2 | mouvement | `movement_period`, 10 ms par défaut | la vitesse change un peu au hasard ; la particule avance ; tore ou rebond sur les murs |
| 3 | échange | `exchange_period`, 20 ms par défaut | deux particules proches s'échangent de l'énergie, selon leur différence |

Règles d'emploi :
- **Une application ne crée pas ce monde elle-même** : elle passe par `command::Simulation`, qui tient le journal et ne donne le monde qu'en lecture. `add`, `remove`, `set_parameter` et `advance_to` sont pour `command` et pour les tests de `world`.
- **L'énergie totale ne change jamais**, aux arrondis près : le réservoir paie les particules ajoutées et reçoit celles qu'on retire. Elle vaut `Setup::total_energy`.
- **Aucune énergie négative** : un ajout que le réservoir ne peut pas payer est refusé, et une particule entourée donne moins à chacune de ses voisines.
- **Une modification refusée ne change rien**, pas même le prochain identifiant. Le refus se lit dans la réponse ; ce n'est pas une exception.
- **`hash()`** résume tout ce qui change au cours du temps. Le départ (graine, espace, périodes) n'y est pas.
- Un registre de mesures par monde.

Contrat détaillé : l'en-tête, `conception/02 Architecture/Briques/world.md` et `conception/07 Tranches/T0.11 - Monde de particules, commandes, rejeu.md`.
