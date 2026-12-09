---
tags: [brique]
couche: 3
dépend_de: [core, world]
statut: à spécifier
palier: 0
---
# command

**But.** Offrir une voie unique pour agir sur le monde, qu'on soit l'utilisateur, un scénario ou un test.

**Responsabilités**
- Commandes : modifier un paramètre, ajouter ou retirer un organisme, déclencher un événement, sauvegarder, bifurquer.
- Scénarios déclaratifs (format texte à décider, par exemple TOML) : état initial, événements datés, **critères d'acceptation**.
- Journal des commandes, horodaté en temps simulé, et rejeu.

**Invariants**
- Graine aléatoire + état initial + journal → simulation identique.

**Spécification détaillée** : tranche T0.11 de [[Palier 0 - Fondations]].

**Tests clés**
- Rejeu : le hash après rejeu égale le hash de l'exécution d'origine.
