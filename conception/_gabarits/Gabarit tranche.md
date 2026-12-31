---
tags: [tranche]
tranche: T0.0
palier: 0
brique:
nature: fondations
statut: spécification
branche: tranche/T0.0-nom
pr:
porte1:
porte2:
porte2_commit:
porte2_exceptions: []
porte3:
---
# T0.0 — Titre

Tranche décrite dans [[Palier 0 - Fondations]]. Procédure : [[Méthode de développement]].

**Nature** : outillage, fondations ou modèle. Outillage et fondations : une seule porte avant l'implémentation (sections 1 et 2 ensemble), puis fusion de la PR. Modèle : trois portes. Pilotage : phase A ou B. Mode d'exécution : conversation reliée au PC, ou Claude Code.

> [!info] Champ `porte2_exceptions`
> Liste YAML (en ligne ou en bloc) de fichiers du périmètre gelé que l'implémentation de cette tranche devra modifier (tranche de toute nature : CMake, `vcpkg.json`, scripts de `tools/`, CI, agents). Un chemin exact par élément ; un motif qui commence par `*` est mis entre guillemets. Rempli par l'architecte, validé par Alexandre à la porte, lu par `tools/check_gate.py` **dans la fiche au commit de la porte** : une exception ajoutée ensuite est sans effet. Un fichier de test n'y figure jamais. Vide : aucune exception (cas général). Voir [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]].

## Synthèse pour Alexandre
*Une page en français : ce que fait la tranche, ce qui change pour le projet, ce qui est hors périmètre. « Comment ça marche » s'y ajoute, une page au plus.*

**Comment ça marche**
*Pour un développeur qui n'a pas suivi la tranche (ADR-0053). Obligatoire si la tranche ajoute ou change un comportement simulé ou un algorithme ; sinon « sans objet ». Exemple : [[world]], « Comment marche le monde de particules ».*
- **Pourquoi** : *à quoi cela sert, ce qui irait mal sans cela.*
- **Données et départ** : *ce qui existe, quantités et unités.*
- **Règles** : *formules, valeurs, fréquence ; un exemple chiffré qu'on peut refaire à la main.*
- **Contrôle** : *ce qu'on vérifie, et ce que cela ne prouve pas.*
- **Choix faits sans te demander** : *chaque règle ou valeur que la note du palier ne fixait pas, avec sa raison.*
- **Dans le code** : *chaîne d'appels, structures de données, ce qui tourne en parallèle, tableau « quoi, fichier, fonction », tests. Avant l'implémentation : en-têtes publics et fichiers prévus.*

**Questions fermées**
*En premier, celles dont la réponse change les tests.*
1.
2.
3.

**Réponses anticipées**
*Réponses d'Alexandre données avant la rédaction des tests (date, réponse par question) ; sans valeur de porte, confirmées à la porte (ADR-0042). Vide si aucune.*
-

## 1. Spécification (architecte)
**Périmètre**
-

**Hors périmètre**
-

**Interface publique**
```cpp
```

**Critères d'acceptation**
| # | Critère | Type de test (N1 à N6) |
|---|---|---|
| C1 | | |

**Invariants (tests de propriétés)**
-

**Références**
-

**Mise en service**
*Sans objet si la tranche ne touche ni `.github/` ni `.claude/` ni les blocages. Sinon : fichiers de `.github/` et `.claude/` à déposer par Alexandre, empreintes SHA-256 vérifiées avant le commit, essai à blanc des blocages (formulation « Essai autorisé : … » de la procédure `/tranche`, actions à essayer et résultat attendu) ; résultat noté ici.*
-

**Questions ouvertes**
-

> Porte 1 : *date, décision*

## 2. Plan de tests (rédacteur de tests)
**Ce que vérifient les tests, en français**
| Critère | Ce que vérifie le test | Nom du test |
|---|---|---|
| C1 | | |

**Non testé volontairement, et pourquoi**
-

**Ambiguïtés relevées**
*Imprécisions de la spécification rencontrées par le rédacteur de tests, avec le choix fait par les tests ou laissé ouvert.*
-

> Porte 2 : *date, décision, commit des tests validés (à recopier dans `porte2_commit`), exceptions validées (`porte2_exceptions`)*

**Consignes transmises**
*Consignes données à un agent après la spécification, numérotées et écrites ici **avant** d'être transmises ; la demande à l'agent y renvoie (ADR-0042).*
1.

## 3. Implémentation (implémenteur)
**Choix**
-

**Écarts par rapport à la spécification**
-

**Points d'attention pour la revue**
-

**Où regarder dans le code**
*Les fichiers et fonctions réels qui réalisent « Comment ça marche », et ce qui y diffère de la synthèse (ADR-0053). Sans objet si la rubrique l'est.*
| Quoi | Fichier | Fonction |
|---|---|---|

## 4. Revue (relecteur)
**Verdict** :

| Niveau | Fichier:ligne | Remarque |
|---|---|---|

## 5. Validation de la simulation (validateur)
*Sans objet si la tranche ne change pas de comportement simulé.*

## 6. Clôture (greffier)
**Livré**
-

**Écarts par rapport à la spécification**
-

**Dette identifiée**
-

**Résumé pour la PR (cinq lignes)**
-

> Porte 3 : *date de fusion de la PR, lien de la PR*
