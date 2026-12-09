---
tags: [brique]
couche: 1
dépend_de: [core]
statut: à spécifier
palier: 3
---
# genetics

**But.** Représenter, muter et recombiner des génomes, sans savoir à quoi ils servent.

**Responsabilités**
- **Gènes paramétriques** : réels bornés, avec une échelle de mutation propre à chaque gène.
- **Gènes structurés** : listes de règles (pour [[neurodev]]), avec duplication et suppression.
- Mutation (gaussienne, duplication, suppression), recombinaison, distance génétique.
- Schéma de génome déclaré par la brique consommatrice : noms, bornes, échelles.
- Sérialisation versionnée.

**Invariants**
- Les bornes sont toujours respectées après mutation.
- La recombinaison de deux génomes valides donne un génome valide.

**Tests clés**
- Distribution statistique des mutations conforme aux paramètres.
- Propriétés de validité sur des milliers de génomes aléatoires.

Voir [[Modèle - Génétique et évolution]].
