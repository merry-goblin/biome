# sched

**Couche 0.** Faire avancer le temps : des systèmes d'horloges différentes, exécutés dans un ordre fixe, sur un ou plusieurs threads, avec toujours le même résultat.

Dépend de `core` seulement (temps, usages aléatoires).

État : implémenté (tranche T0.9).

En-têtes publics (`include/alife/sched/`) :
- `ordonnanceur.hpp` : `Ordonnanceur` (nombre de threads, `ajouter`, `avancer_jusqua`, `maintenant`) et `Inscription` (nom, période, priorité, période fine, usages aléatoires). C'est ce qu'emploie la brique qui compose la simulation (`world`).
- `systeme.hpp` : `Systeme`, à dériver, avec ses trois phases (`preparer`, `resoudre`, `appliquer`), et `Contexte`, qui donne le pas en cours et les deux boucles parallèles : `pour_chaque_lot` et `sommer`.
- `lots.hpp` : `Decoupage` et `Lot`, les morceaux de taille fixe d'une boucle parallèle.

Privé (`src/`) : `pool.hpp` et `pool.cpp`, les threads. Ce qui les synchronise est expliqué en tête de `pool.hpp`.

Règles d'emploi :
- **Une horloge est une période**, en microsecondes de temps neuronal. Son pas n commence à n × période.
- `avancer_jusqua(T)` fait les pas qui commencent **avant** T. Une commande datée de T s'applique donc entre `avancer_jusqua(T)` et l'appel suivant.
- **À instant égal**, les systèmes passent l'un après l'autre, par priorité croissante puis dans l'ordre des inscriptions, quelles que soient leurs horloges. Chacun lit ce que les précédents viennent d'écrire.
- **Dans une boucle**, tous les lots lisent l'état d'avant la boucle, et chacun n'écrit que chez lui. Une liste (naissances, transferts) se range dans une case par lot ; `resoudre` parcourt les cases dans l'ordre et attribue les identifiants.
- **La taille de lot fait partie de la simulation** : constante du code, la même quel que soit le nombre de threads. La changer change les derniers bits des sommes, donc les hash de référence.
- **Sous-cyclage** : un système peut parcourir lui-même les N pas d'une horloge plus fine. Il passe alors en dernier ; les conditions exactes sont dans `Inscription::periode_fine`.
- Une exception sortie d'un système arrête l'ordonnanceur pour de bon.
- Le nombre de threads est choisi par l'application ; il ne change que la vitesse.

Les règles que `sched` ne peut pas vérifier sont en tête de `systeme.hpp`.

Contrat détaillé : les en-têtes, `conception/02 Architecture/Briques/sched.md`, `conception/06 Décisions/ADR-0048 Ordre des systèmes et lots de taille fixe.md` et `conception/07 Tranches/T0.9 - Horloges, phases, parallélisme.md`.
