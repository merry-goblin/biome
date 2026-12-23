# core

**Couche 0.** Types et outils de base partagés par toutes les briques : géométrie, grandeurs typées, identifiants, aléatoire déterministe, temps et calendrier, hash d'état.

Aucune dépendance hors bibliothèque standard.

État : géométrie, grandeurs typées et identifiants livrés (tranche T0.4), ainsi que l'aléatoire déterministe (tranche T0.6), puis le temps, le calendrier et le hash d'état (tranche T0.7).

En-têtes publics (`include/alife/core/`) :
- `version.hpp` : version du projet (T0.1).
- `vecteur.hpp` : `Vec2<T>` et `Vec3<T>` (`float` ou `double`), opérations, produits scalaire et vectoriel, norme, distance, normalisation, rotation autour de Z, passage du plan à l'espace (T0.4). Z vers le haut, repère direct, angle positif de X vers Y. Entièrement en ligne.
- `quantite.hpp` : grandeurs typées `Quantite<Unite, T>` (`Longueur`, `Energie`, `Puissance`, `DureeNeuronale`, `DureeEcologique`), opérations permises entre unités, `FacteurK` et conversions entre temps neuronal et temps écologique (T0.4). Entièrement en ligne.
- `identifiant.hpp` : `IdEntite` (0 : aucune entité) et `GenerateurIds` (1, 2, 3…, non copiable, sauvegarde par `Etat`) (T0.4).
- `philox.hpp` : `philox4x32_10`, la fonction de base du générateur (Philox4x32-10), entièrement en ligne (T0.6). Les modèles ne l'appellent pas : ils passent par `aleatoire.hpp`.
- `aleatoire.hpp` : `Aleatoire` (la graine, partageable entre threads), qui ouvre un `FluxAleatoire` pour une entité (`flux`) ou pour le monde (`flux_monde`), un `Usage` et un `NumeroPas` ; tirages `mot`, `uniforme`, `uniformef`, `entier`, `bernoulli`, `normale`, `exponentielle` et `poisson` (moyenne d'au plus 10) (T0.6).
- `temps.hpp` : `Instant` (une date : microsecondes entières de temps neuronal depuis le début, jamais négative) et `Pas` (une durée, jamais nulle) ; `instant + pas` ; passage d'un instant au `NumeroPas` d'une horloge et retour (`numero_pas`, `debut_pas`) ; conversions avec les secondes neuronales (`vers_duree`, `vers_pas`) (T0.7).
- `calendrier.hpp` : `Calendrier`, réglé par la durée d'un jour (4 minutes par défaut) et le nombre de jours par an (24 par défaut, toujours un multiple de 4) ; `date` donne une `Date` (jour, année, jour de l'année, `Saison`, fraction du jour), `debut_jour` l'instant où commence un jour, `facteur_k` et `facteur_annuel` les deux facteurs de compression, de types distincts (`FacteurK`, `FacteurAnnuel`) (T0.7). Tous les numéros partent de 0 ; l'instant 0 est minuit, au début du premier jour du printemps.
- `hachage.hpp` : `HacheurEtat`, hash de 64 bits d'une suite de valeurs (`ajouter`, puis `valeur`, lisible à tout moment) ; entiers d'au plus 64 bits, `bool`, `float` et `double` seulement (T0.7).

Aléatoire, règles d'emploi que `core` ne peut pas vérifier : un usage appartient à un seul système, donc à une seule horloge ; un seul flux par entité, usage et pas (ou des plages de blocs disjointes) ; le numéro de pas d'une horloge ne revient jamais en arrière. Les valeurs d'`Usage` sont figées : on en ajoute, on n'en renumérote jamais. `mot`, `uniforme`, `uniformef`, `entier` et `bernoulli` donnent les mêmes valeurs partout ; `normale`, `exponentielle` et `poisson`, pour un même binaire seulement.

Temps et calendrier : le temps se compte en entiers, jamais en secondes ; `vers_duree` sert aux équations, `vers_pas` aux paramètres donnés en secondes. Le pas n d'une horloge commence à n × période, sans décalage. Une valeur qui n'a pas de sens (pas nul, instant négatif, année de 365 jours…) lève `std::invalid_argument` ; un résultat au-delà de 2⁶³ − 1 microsecondes, `std::overflow_error`.

Hash d'état, règles d'emploi que `core` ne peut pas vérifier : ajouter la taille d'une liste avant ses éléments (sans elle, [1, 2] [3] et [1] [2, 3] ont le même hash) ; parcourir l'état dans un ordre fixe, par identifiant, jamais celui d'un conteneur non ordonné ; n'employer un hacheur que dans un seul thread. Une structure ou un type de `core` s'ajoute champ par champ (`id.valeur`, `position.x`, `instant.microsecondes()`). Les bits sont pris tels quels : −0 et +0 donnent des hash différents, et un NaN n'est pas signalé (contrôle à la charge de la brique qui tient l'état). À longueur égale, une seule valeur changée, même d'un bit, change toujours le hash ; pour toute autre différence (ordre, longueur, plusieurs valeurs), c'est presque certain (exception : une fois sur 2⁶⁴). La construction est figée : la changer obligerait à refaire tous les hash de référence.

Les formules des vecteurs et l'ordre de leurs opérations sont fixés (table F de la fiche T0.4) : ne pas les « simplifier », les tests les comparent bit à bit. Les formules des tirages (table D de la fiche T0.6) sont fixées elles aussi, mais les tests ne les vérifient pas toutes au bit près, et une « simplification » peut donc leur échapper : seuls `mot`, `uniforme`, `uniformef`, `entier` et `bernoulli` sont comparés bit à bit ; `normale` et `exponentielle` le sont à une tolérance de 10⁻¹³, `poisson` par des statistiques, des cas extrêmes et, pour une partie des tirages, sa formule recalculée par le test (T0.7).

Pour le temps, le calendrier et le hash, les tests comparent sans aucune tolérance : numéros et débuts de pas, conversions entre microsecondes et secondes, dates (fraction du jour comprise), facteurs de compression, et hash, recalculé d'après la construction de la fiche T0.7. Une seule exception : avec un calendrier quelconque, un jour fait 86 400 secondes écologiques à 10⁻¹⁵ près en relatif (exactement avec le calendrier par défaut).

Contrat détaillé : `conception/02 Architecture/Briques/core.md`, `conception/05 Paliers/Palier 0 - Fondations.md`, et les fiches de tranche de `conception/07 Tranches/`.
