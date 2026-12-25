---
tags: [brique]
couche: 3
dépend_de: [core, metrics, world]
statut: en cours
palier: 0
---
# command

**But.** Offrir une voie unique pour agir sur le monde, qu'on soit l'utilisateur, un scénario ou un test.

**Responsabilités**
- Commandes : modifier un paramètre, ajouter ou retirer un organisme, déclencher un événement, sauvegarder, bifurquer.
- Scénarios déclaratifs en TOML ([[ADR-0010 Outillage de tests et format des scénarios]]) : état initial, événements datés, **critères d'acceptation**. Leur lecture vient en T0.12.
- Journal des commandes, horodaté en temps simulé, et rejeu.

**Invariants**
- Départ (graine, forme du monde, réglages) + journal → simulation identique.

**Règles** ([[ADR-0050 Commandes datées, journal et rejeu]])
- Une commande s'applique exactement à sa date, avant les pas de cet instant ; à date égale, dans l'ordre des demandes. Une date passée est une erreur.
- Une commande impossible est sans effet ; le journal garde la raison.
- Le journal est en mémoire. Un fichier viendra avec le visualiseur (palier 1).
- `command` possède le monde et ne le donne qu'en lecture seule.

**Livré au palier 0** ([[T0.11 - Monde de particules, commandes, rejeu]]) : `Simulation` et `Entree` (`simulation.hpp`) ; `AjouterParticule`, `RetirerParticule`, `ModifierParametre` (`commandes.hpp`), dans `libs/command/include/alife/command/`. Sauvegarder et bifurquer relèvent de [[persist]] (palier 3).

**Spécification détaillée** : tranche T0.11 de [[Palier 0 - Fondations]].

**Tests clés**
- Rejeu : le hash après rejeu égale le hash de l'exécution d'origine.
