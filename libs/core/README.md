# core

**Couche 0.** Types et outils de base partagés par toutes les briques : géométrie, grandeurs typées, identifiants, aléatoire déterministe, temps et calendrier, hash d'état.

Aucune dépendance hors bibliothèque standard.

État : géométrie, grandeurs typées et identifiants livrés (tranche T0.4), ainsi que l'aléatoire déterministe (tranche T0.6). Le temps, le calendrier et le hash d'état arrivent avec T0.7.

En-têtes publics (`include/alife/core/`) :
- `version.hpp` : version du projet (T0.1).
- `vecteur.hpp` : `Vec2<T>` et `Vec3<T>` (`float` ou `double`), opérations, produits scalaire et vectoriel, norme, distance, normalisation, rotation autour de Z, passage du plan à l'espace (T0.4). Z vers le haut, repère direct, angle positif de X vers Y. Entièrement en ligne.
- `quantite.hpp` : grandeurs typées `Quantite<Unite, T>` (`Longueur`, `Energie`, `Puissance`, `DureeNeuronale`, `DureeEcologique`), opérations permises entre unités, `FacteurK` et conversions entre temps neuronal et temps écologique (T0.4). Entièrement en ligne.
- `identifiant.hpp` : `IdEntite` (0 : aucune entité) et `GenerateurIds` (1, 2, 3…, non copiable, sauvegarde par `Etat`) (T0.4).
- `philox.hpp` : `philox4x32_10`, la fonction de base du générateur (Philox4x32-10), entièrement en ligne (T0.6). Les modèles ne l'appellent pas : ils passent par `aleatoire.hpp`.
- `aleatoire.hpp` : `Aleatoire` (la graine, partageable entre threads), qui ouvre un `FluxAleatoire` pour une entité (`flux`) ou pour le monde (`flux_monde`), un `Usage` et un `NumeroPas` ; tirages `mot`, `uniforme`, `uniformef`, `entier`, `bernoulli`, `normale`, `exponentielle` et `poisson` (moyenne d'au plus 10) (T0.6).

Aléatoire, règles d'emploi que `core` ne peut pas vérifier : un usage appartient à un seul système, donc à une seule horloge ; un seul flux par entité, usage et pas (ou des plages de blocs disjointes) ; le numéro de pas d'une horloge ne revient jamais en arrière. Les valeurs d'`Usage` sont figées : on en ajoute, on n'en renumérote jamais. `mot`, `uniforme`, `uniformef`, `entier` et `bernoulli` donnent les mêmes valeurs partout ; `normale`, `exponentielle` et `poisson`, pour un même binaire seulement.

Les formules des vecteurs et l'ordre de leurs opérations sont fixés (table F de la fiche T0.4) : ne pas les « simplifier », les tests les comparent bit à bit. Les formules des tirages (table D de la fiche T0.6) sont fixées elles aussi, mais les tests ne les vérifient pas toutes au bit près, et une « simplification » peut donc leur échapper : seuls `mot`, `uniforme`, `uniformef`, `entier` et `bernoulli` sont comparés bit à bit ; `normale` et `exponentielle` le sont à une tolérance de 10⁻¹³, `poisson` par des statistiques et des cas extrêmes.

Contrat détaillé : `conception/02 Architecture/Briques/core.md`, `conception/05 Paliers/Palier 0 - Fondations.md`, et les fiches de tranche de `conception/07 Tranches/`.
