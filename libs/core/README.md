# core

**Couche 0.** Types et outils de base partagés par toutes les briques : géométrie, grandeurs typées, identifiants, aléatoire déterministe, temps et calendrier, hash d'état.

Aucune dépendance hors bibliothèque standard.

État : géométrie, grandeurs typées et identifiants livrés (tranche T0.4). L'aléatoire déterministe et le hash d'état arrivent avec T0.6, le temps et le calendrier avec T0.7.

En-têtes publics (`include/alife/core/`) :
- `version.hpp` : version du projet (T0.1).
- `vecteur.hpp` : `Vec2<T>` et `Vec3<T>` (`float` ou `double`), opérations, produits scalaire et vectoriel, norme, distance, normalisation, rotation autour de Z, passage du plan à l'espace (T0.4). Z vers le haut, repère direct, angle positif de X vers Y. Entièrement en ligne.
- `quantite.hpp` : grandeurs typées `Quantite<Unite, T>` (`Longueur`, `Energie`, `Puissance`, `DureeNeuronale`, `DureeEcologique`), opérations permises entre unités, `FacteurK` et conversions entre temps neuronal et temps écologique (T0.4). Entièrement en ligne.
- `identifiant.hpp` : `IdEntite` (0 : aucune entité) et `GenerateurIds` (1, 2, 3…, non copiable, sauvegarde par `Etat`) (T0.4).

Les formules des vecteurs et l'ordre de leurs opérations sont fixés (table F de la fiche T0.4) : ne pas les « simplifier », les tests les comparent bit à bit.

Contrat détaillé : `conception/02 Architecture/Briques/core.md` et `conception/05 Paliers/Palier 0 - Fondations.md`.
