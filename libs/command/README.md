# command

**Couche 3.** La seule voie pour agir sur un monde : des commandes datées, appliquées exactement à leur date, et le journal de tout ce qui a été demandé.

Dépend de `core`, `metrics` (le registre, transmis au monde) et `world`.

État : implémenté (tranche T0.11).

En-têtes publics (`include/alife/command/`) :
- `simulation.hpp` : `Simulation` (`soumettre`, `avancer_jusqua`, `monde`, `journal`) et `Entree`, une ligne du journal. C'est ce qu'emploie une application.
- `commandes.hpp` : les commandes (`AjouterParticule`, `RetirerParticule`, `ModifierParametre`) et `Commande`, l'une d'elles.

Règles d'emploi :
- **Le monde ne se lit qu'en lecture seule** : `monde()` rend une référence constante. Tout changement passe donc par une commande, et figure au journal.
- **Une commande datée de t** s'applique après tous les pas qui commencent avant t, et avant tous ceux qui commencent à t, mesure comprise. Toute date convient, même entre deux pas. À date égale, l'ordre est celui des appels à `soumettre`.
- **Datée de maintenant**, elle s'applique aussitôt. **Datée du passé**, elle est refusée par une exception, et rien ne change.
- **Impossible** (particule déjà retirée, réservoir insuffisant…), elle est sans effet : le journal en garde la raison, et la simulation continue. À l'application de décider si c'est grave.
- **Le journal contient ce que le monde a reçu**, refus compris, avec la date et la réponse. Les commandes qui attendent encore n'y sont pas. Il est en mémoire ; aucun fichier au palier 0.
- **Rejouer** : une simulation neuve, du même départ (`monde().depart()`), à qui l'on soumet tout le journal ; même hash à chaque instant, même journal. Seule réserve : `==` entre deux journaux est faux si une commande contient un NaN (permis, toujours refusé), qui n'est jamais égal à lui-même ; comparer alors les instants et les réponses. L'exemple est en tête de `simulation.hpp`.

Contrat détaillé : les en-têtes, `conception/02 Architecture/Briques/command.md`, `conception/06 Décisions/ADR-0050 Commandes datées, journal et rejeu.md` et `conception/07 Tranches/T0.11 - Monde de particules, commandes, rejeu.md`.
