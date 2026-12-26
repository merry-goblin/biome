---
tags: [brique]
couche: 0
dépend_de: [core]
statut: en cours
palier: 0
---
# metrics

**But.** Rendre la simulation observable. Les tests de scénario reposent sur cette brique.

**Responsabilités**
- **Séries temporelles** : un nom, une unité, une période. Populations, biomasse, énergie, stocks des champs, traits moyens.
- **Événements datés** : naissance, mort, reproduction, prédation ; chacun avec une entité et des champs numériques. Pas de champ de texte : une cause de mort se dit par un type d'événement par cause.
- **Export** en CSV, avec la description des colonnes dans `schema.csv` ([[ADR-0049 Format des mesures et des sorties]]).

**Reporté** ([[T0.10 - Séries, événements, export]], « Hors périmètre »)
- **Généalogie** (parents de chaque individu) : palier 4. Un événement « naissance » avec un champ `parent` suffit à la garder.
- **Instantanés d'individus** (états internes, activité neuronale résumée) : paliers 5 et 6.
- **Format binaire compact** : quand les CSV gêneront ; au plus tôt au palier 1.

**Invariants**
- L'observation ne modifie jamais la simulation : activer ou non les métriques laisse le hash d'état identique.
- Mêmes appels, mêmes octets dans les fichiers.
- `schema.csv` présent : export complet. Cela vaut pour un programme arrêté ou un disque plein, **pas pour une coupure de courant**.
- Un export refuse un dossier qui contient déjà quelque chose. Deux exports **simultanés** vers le même dossier peuvent pourtant se mélanger. `biome-headless` l'empêche : son dossier provisoire sert de verrou ([[Applications]] ; R8 de T0.10 levée par [[T0.12 - Scénarios et app-headless]]).

**Valeurs**
- Une valeur qui n'existe pas ne se mesure pas. NaN est gardé et se propage : il signale un calcul faux.
- Un −0 reçu devient 0. Une **moyenne** peut cependant valoir −0, et s'écrire `-0` : il faut une somme négative de l'ordre de 10⁻³²⁴. Sans conséquence : −0 est égal à 0.

**Mémoire**
- Séries bornées : au plus C fenêtres (4 096 par défaut, réglable par registre), qui fusionnent deux à deux. Minimum, maximum et nombre de mesures restent exacts.
- Événements **non bornés** : aucun n'est jeté. 48 Mo de contenu pour un million d'événements à quatre champs ; la mémoire réservée va jusqu'au double, et 2,3 fois le contenu au plus fort d'un agrandissement. À retenir pour la borne à revoir au palier 1.

**Emploi.** Un registre par exécution, un seul thread à la fois. Le système qui mesure passe **le premier** : une valeur datée de t décrit l'état à l'instant t. Un événement issu d'une commande se note entre deux avancements.

**Branchement dans [[world]]** (fait en [[T0.11 - Monde de particules, commandes, rejeu]])
- Séries, à la période du mouvement : `energie_totale`, `energie_reservoir`, `particules`, `particules_hors_monde` (toujours 0).
- Événements, notés par la commande : `ajout` et `retrait` (champs `energie`, `x`, `y`). Ni les particules du départ ni les refus n'en produisent.

**Spécification détaillée** : tranche T0.10 de [[Palier 0 - Fondations]]. Livré par [[T0.10 - Séries, événements, export]] : `registre.hpp` (`Registre`), `serie.hpp` (`Serie`, `Fenetre`), `evenements.hpp` (`Evenements`) et `export.hpp` (`exporter`), dans `libs/metrics/include/alife/metrics/`.

**Tests clés**
- Séries exactes sur un système factice.
- Hash d'état identique avec et sans métriques.
- Fichiers relus contre leur schéma.
