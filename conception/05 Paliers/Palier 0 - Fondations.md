---
tags: [palier]
statut: critères remplis le 2026-12-28 ; T0.18 et T0.19 terminées avant le palier 1 — révisé le 2026-12-11 après l'audit, révision validée le 2026-12-11
palier: 0
---
# Palier 0 — Fondations

## Objectif
> [!info] Révision du 2026-12-11
> Après l'[[Audit 2026-12-10]] : T0.5 supprimée ([[ADR-0025 Déterminisme sur une même plateforme]]) ; T0.3, T0.4, T0.6, T0.7, T0.9, T0.12 et T0.13 complétées ; cérémonie et PR selon [[ADR-0026 Méthode révisée après audit]].

Construire **l'usine** avant le produit : un dépôt qui compile sur Windows et Linux, une CI stricte, les agents et leur procédure, et les briques de fondation (`core`, `spatial`, `sched`, `metrics`, squelettes de `world` et `command`, `app-headless`). Le tout est validé sur un **monde de particules factices** qui exerce le déterminisme, la conservation et le rejeu, sans aucune biologie.

À la fin du palier, on sait produire une tranche de bout en bout avec les agents, et chaque simulation est reproductible au bit près sur une même machine.

## Vue d'ensemble des tranches
```mermaid
flowchart LR
  T1[T0.1 Squelette et build] --> T2[T0.2 Agents et procédure]
  T2 --> T3[T0.3 Garde-fous]
  T3 --> T14[T0.14 Ajustements des agents]
  T14 --> T15[T0.15 Dette des garde-fous]
  T4 --> T15
  T3 --> T4[T0.4 core : géométrie, unités, ids]
  T4 --> T7[T0.7 core : temps, calendrier, hash]
  T4 --> T6[T0.6 core : aléatoire à compteur]
  T7 --> T17[T0.17 Durée des tests]
  T4 --> T8[T0.8 spatial]
  T7 --> T9[T0.9 sched]
  T6 --> T9
  T7 --> T10[T0.10 metrics]
  T8 --> T11[T0.11 world et command]
  T9 --> T11
  T10 --> T11
  T11 --> T12[T0.12 Scénarios et app-headless]
  T12 --> T13[T0.13 Acceptation du palier]
  T13 --> T18[T0.18 C++ en anglais]
  T18 --> T19[T0.19 Outils en anglais]
```
Une fois T0.4 faite, T0.6, T0.7 et T0.8 sont indépendantes ; T0.9 attend T0.6 et T0.7, T0.10 attend T0.7. T0.17 (outillage) se fait juste après T0.7, avant T0.8 (choix de pilotage d'Alexandre du 2026-12-23). T0.18 et T0.19 (outillage) se font après T0.13, avant le palier 1 (choix de pilotage d'Alexandre du 2026-12-28). On pourra paralléliser quand la procédure sera rodée.

## Conventions de travail du palier
Voir [[ADR-0026 Méthode révisée après audit]].
- **Nature** : T0.1, T0.2, T0.14, T0.15, T0.17, T0.18 et T0.19 sont des tranches d'outillage (T0.16, proposée, est sans suite) ; T0.3 à T0.13 sont des tranches de fondations. Toutes ont **une seule porte avant l'implémentation** (spécification et tests ensemble, présentés en une page avec 3 à 5 questions fermées), puis la fusion de la PR quand la CI est verte.
- **Branche par tranche** : `tranche/T0.n-nom`, poussée par Alexandre ; **une PR par tranche** vers `main`, qui est protégée.
- **Commit de la porte** : le commit des tests validés est inscrit dans la fiche de tranche ; à partir de T0.3, la CI vérifie qu'aucun test n'a changé depuis.
- **La fusion de la PR, faite par Alexandre, vaut porte 3.**

---

## T0.1 Squelette du dépôt et chaîne de build
> [!success] Terminée le 2026-12-09
> Écart à noter : le workflow `.github/workflows/ci.yml` doit être déposé par Alexandre, les outils distants de Claude ne peuvent pas écrire dans ce dossier.

**But.** Un dépôt qui compile et teste sur les deux plateformes, avant toute fonctionnalité.

**Contenu**
- Arborescence : `libs/`, `apps/`, `scenarios/`, `tools/`, `.github/workflows/`.
- `CMakeLists.txt` racine : C++20, avertissements traités comme des erreurs, options de calcul flottant déterministes (voir [[ADR-0025 Déterminisme sur une même plateforme]]).
- `CMakePresets.json` : `debug`, `release`, `asan` (ASan + UBSan, Linux/Clang), `tsan` (Linux/Clang), `bench`, `win-debug`, `win-release` (MSVC).
- `vcpkg.json` (manifeste) : `catch2`, `rapidcheck`, `tomlplusplus`.
- `.clang-format`, `.clang-tidy`.
- Fonction CMake **`alife_add_brick(nom LAYER n DEPENDS ...)`** : crée la bibliothèque, sa cible de tests et de benchmarks, et enregistre sa couche (utilisée par T0.3).
- Brique `core` vide, avec un test trivial.
- Workflow `ci.yml` (à chaque push et à chaque PR) : Linux/Clang en `asan`, `tsan`, `release` ; Windows/MSVC en `win-release`.

**Critères d'acceptation**
- [x] Configuration, build et tests verts sur les quatre configurations de CI (2026-12-09, commit `0f689b4`).
- [x] Un défaut volontaire (lecture hors tableau) est détecté par ASan. Vérifié dans la tranche, non commité.
- [x] Un `git clone` suivi des commandes du README suffit pour compiler sur une machine propre (Windows et Linux) : c'est ce que fait la CI.

---

## T0.2 Agents et procédure de tranche
> [!success] Terminée le 2026-12-15 (second critère rempli par la PR #3 de T0.14) ; livrée le 2026-12-09, révisée le 2026-12-11 après l'audit (PR, cérémonie selon la nature, voie d'exploration)
> Fiche : [[T0.2 - Agents et procédure]]. Les blocages réels des agents arrivent avec T0.3 (essais à blanc réussis les 2026-12-14 et 2026-12-15).
> Deux dates, qui ne se contredisent pas : la PR #1 a été fusionnée le 2026-12-13 (`porte3` de la fiche), mais la tranche n'a été close qu'à la fusion de la PR #3 de T0.14, le 2026-12-15, qui remplit son second critère. Cas antérieur à la règle « terminée à la fusion de sa PR ».

**But.** Rendre la [[Méthode de développement]] exécutable. Voir [[Agents et orchestration]].

**Contenu**
- `CLAUDE.md` racine, court : règles globales, commandes de build et de test, carte des briques, rappel des portes, conventions git ci-dessus.
- Gabarit `libs/<brique>/CLAUDE.md` : but, interface, invariants, commandes de la brique seule, liens vers le vault.
- `.claude/agents/` : `architecte`, `chercheur`, `redacteur-tests`, `implementeur`, `relecteur`, `validateur`, `greffier`. Chacun avec sa mission, son contexte autorisé et ses **interdits** (par exemple : le rédacteur ne lit pas `src/`, l'implémenteur ne modifie pas `tests/`).
- Procédure `tranche` (skill) : enchaînement des étapes, portes selon la nature de la tranche, branches et PR, commit de la porte inscrit dans la fiche, rapports courts entre agents.
- Gabarits de fiche de tranche et de fiche d'expérience.

**Critères d'acceptation (sur pièce)**
- [x] T0.3 est produite en suivant la procédure de bout en bout, en phase A (Alexandre déclenche chaque agent). Fait le 2026-12-14 (PR #2 fusionnée).
- [x] Les ajustements de prompts issus de cette première tranche sont intégrés. Faits dans la tranche [[#T0.14 Ajustements des agents et de la procédure]] (PR #3 fusionnée le 2026-12-15).

---

## T0.3 Garde-fous
> [!success] Terminée le 2026-12-14 (PR #2, porte 3)
> Fiche : [[T0.3 - Garde-fous]]. Essai à blanc des blocages réussi le 2026-12-14. Écarts avec le contenu ci-dessous, validés à la porte : comparaison des noms de tests (et non du nombre), périmètre gelé élargi ([[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]]), formatage vérifié sur tous les fichiers C++, contrôle des inclusions, troisième script `tools/check_style.py`, ordre de déclaration des briques non vérifié.

**But.** Rendre les règles de la méthode **vérifiables par la machine**, pas seulement par la revue.

**Contenu**
- **Règle des couches à la configuration CMake** : `alife_add_brick` refuse une dépendance vers une brique de couche supérieure, ou vers une brique non encore déclarée. Les briques sont déclarées par couche croissante, ce qui rend les cycles impossibles.
- **En-têtes privés inaccessibles** : seul `include/` est public ; inclure le `src/` d'une autre brique ne compile pas.
- **`tools/check_gate.py`** : lit le commit de la porte dans la fiche de tranche, et échoue si, depuis ce commit, un fichier sous `libs/*/tests/`, un critère de scénario, un fichier CMake ou `vcpkg.json` a changé, ou si un test découvert a disparu (noms comparés, [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]]). Lancé par la CI sur chaque PR de tranche.
- **Blocages des agents** (hooks `PreToolUse` dans `.claude/agents/`, script `tools/hooks/guard_paths.py`) : l'implémenteur ne peut pas modifier `tests/`, `scenarios/` ni les fichiers CMake ; le rédacteur de tests ne peut pas lire `src/`. Actifs dans Claude Code, une fois le dossier déclaré de confiance.
- **Graine fixe de RapidCheck** (`RC_PARAMS="seed=…"`) posée par `alife_add_brick` pour tous les tests, et affichée en cas d'échec.
- **Options de compilation** : options flottantes appliquées à tout le projet (y compris les briques réduites à des en-têtes et les applications) ; avertissements de conversion (`-Wconversion`, `-Wfloat-conversion`, `-Wdouble-promotion`, `-Wshadow` et équivalents MSVC).
- **Hygiène de la CI** : permissions minimales, actions épinglées par hash, délais maximaux, version de Clang explicite, commit de vcpkg défini à un seul endroit.
- **Formatage et analyse statique** en CI : `clang-format --dry-run --Werror` et `clang-tidy` sur les fichiers modifiés.

**Critères d'acceptation**
- [x] Un projet de test où une brique de couche 0 dépend d'une brique de couche 1 échoue à la configuration, avec un message clair (C1).
- [x] Dans un dépôt git de test, `check_gate.py` détecte la modification d'un test, d'un fichier CMake ou la disparition d'un test après le commit de la porte, et laisse passer une modification de `src/` (C10, C11, C13).
- [x] Le script de blocage refuse à l'implémenteur une écriture sous `tests/` et l'autorise sous `src/` (tests du script, C15).
- [x] Un test de propriétés lancé deux fois tire les mêmes cas (C7).
- [x] Un fichier mal formaté fait échouer la CI (C19 pour le script, C21 pour la présence du contrôle dans le workflow). L'épreuve réelle sera la PR de T0.3.

---

## T0.14 Ajustements des agents et de la procédure
> [!success] Terminée le 2026-12-15 (PR #3, porte 3)
> Fiche : [[T0.14 - Ajustements des agents]]. Essai à blanc des nouveaux blocages réussi le 2026-12-15. Ajoutée le 2026-12-14 : décidée à la porte de [[T0.3 - Garde-fous]] (les ajustements des agents passent par une PR séparée). Numérotée après T0.13 pour ne pas décaler les autres tranches ; elle se fait juste après T0.3. Nature : outillage (une seule porte avant l'implémentation). Elle remplit le second critère de T0.2. Décisions : [[ADR-0042 Garde-fous et procédure après T0.3]].

**But.** Intégrer à la procédure et aux agents les leçons de la première tranche produite par les agents, et corriger les limites des garde-fous relevées par les revues de T0.3.

**Contenu** (sources : fiche [[T0.3 - Garde-fous]], sections 4 et 6 ; fiche [[T0.2 - Agents et procédure]])
- Ajustements des définitions d'agents (`chercheur`, `validateur`, `greffier`, et les autres si besoin) et du skill `tranche`, tirés du déroulement de T0.3 : par exemple, le rédacteur passe le contrôle de format sur ses fichiers avant la porte ; procédure quand le commit de la porte change après l'implémentation ; particularités du mode conversation (aller-retour par bundle, fichiers remis à Alexandre et vérifiés par empreinte) ; formulation de l'essai à blanc.
- Blocages (`tools/hooks/guard_paths.py`) : commandes du rédacteur qui atteignent `src/` sans refus (recherche récursive sur `libs` ou sur le dépôt, `git grep`, `git show <révision>:libs/…/src/…`) ; formes de chemin Windows non reconnues (`\\?\`, `\\localhost\c$`, noms courts) ; `python -B <script>` refusé à tort à l'implémenteur.
- Autres suggestions des revues : absence de la cible `rapidcheck_catch` tolérée sans message ; réglages `.clang-format` et `.clang-tidy` de sous-dossiers non gelés (révision de [[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]]).
- ADR-0042 : décisions de T0.3 restées sans ADR (Python 3.10 ou plus obligatoire, PowerShell traité comme Bash, Monitor refusé, refus quand le blocage tombe en panne, ajustements des agents en PR séparée).

**Hors périmètre** : graine interne de Catch2 (`--rng-seed`), renvoyée à [[#T0.15 Dette des garde-fous]].

**Critères d'acceptation** : fixés par l'architecte dans la fiche de tranche.

---

## T0.15 Dette des garde-fous
> [!success] Terminée le 2026-12-21 (PR #5, porte 3)
> Fiche : [[T0.15 - Dette des garde-fous]]. PR #5 fusionnée le 2026-12-21 (commit `5c73ce6`) ; porte 3 inscrite le 2026-12-22 par la branche `docs/clarte-vault` ([[ADR-0044 Changements de documentation hors tranche]], point 7). Destination de dette proposée (T0.16) : sans suite, choix d'Alexandre du 2026-12-22. Constat de C16 : à confirmer par Alexandre. Ouverte le 2026-12-16 (phase B) ; ajoutée le 2026-12-15 ; porte unique franchie le 2026-12-21 (commit des tests `86e4be2`, cinq exceptions au périmètre gelé), implémentation `028bf7f`, corrections après la revue `c51b7e9`. Essai à blanc des blocages réussi le 2026-12-21. Décision : [[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]] (acceptée). Reste à constater sur la PR : job `windows` vert en Release et en Debug, et quatre jobs verts avec Catch2 3.16.1 (critère C16 de la fiche).
> Décidée par Alexandre à la clôture de [[T0.14 - Ajustements des agents]]. Moment dans le palier : juste après T0.4 (décision d'Alexandre du 2026-12-15). Nature : outillage (une seule porte avant l'implémentation).

**But.** Traiter la dette laissée par T0.14 sur les garde-fous.

**Contenu** : les éléments A5, S10, S12 et S13 et la graine interne de Catch2 (`--rng-seed`), décrits dans la section 6 de [[T0.14 - Ajustements des agents#6. Clôture (greffier)]] (« Dette identifiée »). S'y ajoute l'écart de la bibliothèque C de Windows (UCRT) entre Debug et Release pour `sin`, `cos` et les autres fonctions mathématiques, contraire à la règle « Debug = Release » d'ADR-0025 (`CMAKE_MSVC_RUNTIME_LIBRARY` non fixé), relevé par [[Précision de sin et cos]] pendant [[T0.4 - Géométrie, unités, identifiants]] (décision d'Alexandre du 2026-12-16). Report de la clôture de T0.4, confirmé par Alexandre le 2026-12-16 : la CI Windows ne lance que `win-release` ; l'identité exacte de `rotation_z` à l'angle 0 (critère C2) avec la bibliothèque de débogage (`ucrtbased.dll`) n'est donc vérifiée nulle part (voir [[T0.4 - Géométrie, unités, identifiants#6. Clôture (greffier)]], « Dette identifiée »).

**Critères d'acceptation** : fixés par l'architecte dans la fiche de tranche (17 critères, C1 à C17).

**Suite proposée** par la clôture : [[#T0.16 Garde-fous : options de contenu et noms à deux-points final]], classée sans suite par Alexandre le 2026-12-22.

---

## T0.16 Garde-fous : options de contenu et noms à deux-points final
> [!note] Sans suite (choix d'Alexandre du 2026-12-22)
> Proposée par la clôture de [[T0.15 - Dette des garde-fous]] (2026-12-21). Les deux trous sont improbables par accident, et le second est rattrapé par la CI (job `integrite`) ; ils restent écrits dans les limites de `tools/README.md`. À rouvrir si un incident réel montre un agent qui franchit un blocage par l'un de ces chemins. Aucune fiche. La numérotation des autres tranches est conservée.

**But.** Traiter la dette de blocage laissée par T0.15 ([[T0.15 - Dette des garde-fous#6. Clôture (greffier)]], « Dette identifiée »).

**Contenu**
- Règle du rédacteur sur l'historique (A5) : options de contenu absentes de la liste, `--binary`, options courtes groupées contenant `p`, `u` ou `W` (`-pW`, `-pu`), options de patch des fusions `-c`, `--dd`, `--remerge-diff`. La règle change : elle repasse par Alexandre.
- Règle de l'implémenteur sur les chemins Windows (S12) : un segment coupé dont le suffixe est vide (`VCPKG~1.JSO:`) est gardé tel quel, donc autorisé ; vérifier d'abord si Windows ouvre `nom:` comme le flux principal, puis ne garder un segment que si son suffixe n'est pas vide, ou documenter la limite.

**Critères d'acceptation** : à fixer par l'architecte dans la fiche de tranche.

---

## T0.17 Durée des tests
> [!success] Terminée le 2026-12-23 (PR #9, porte 3)
> Fiche : [[T0.17 - Durée des tests]]. PR #9 fusionnée le 2026-12-23 (commit `e708617`). Ouverte le 2026-12-23, juste après T0.7 et avant T0.8 (choix de pilotage d'Alexandre) ; porte unique franchie le 2026-12-23 (commit des tests `b2b3d47`, quatre exceptions, aucun test), implémentation `4df930a`, revue `5b910c4`. Constat en CI fait (C6) : trois passages verts, tests du job `windows` ramenés à environ 1 min 45. Décision : [[ADR-0045 Sobriété et durée des tests]].
> Proposée à la clôture de [[T0.7 - Temps, calendrier, hash]], après une question d'Alexandre à la porte sur le nombre et la durée des tests.

**But.** Réduire le temps d'attente des tests, en CI et en local, sans perdre un seul contrôle.

**Constat** (CI de la branche à `0d8c3c2`, 208 tests).

| Groupe | Tests | Linux (release) | Windows |
|---|---|---|---|
| Garde-fous (`outils:`) | 33 | 33,7 s | 184,7 s |
| Essais de compilation | 11 | 2,1 s | 12,8 s |
| Autres | 164 | environ 1 s | environ 10 s |
| Total | 208 | 36,7 s | 207,4 s |

**Contenu**
- Tests lancés en parallèle.
- Tests `outils:` lancés une seule fois par plateforme, et non dans chaque configuration.
- Un délai court par test (report de T0.6, d'abord noté en [[#T0.8 spatial : index horizontal et topologie]]).

Les fichiers concernés sont gelés : exceptions à déclarer à la porte, `.github/` appliqué par Alexandre.

**Critères d'acceptation** : fixés par l'architecte dans la fiche de tranche.

---

## T0.4 core : géométrie, unités, identifiants
> [!success] Terminée le 2026-12-16 (PR #4, porte 3)
> Fiche : [[T0.4 - Géométrie, unités, identifiants]]. Ouverte le 2026-12-15 (phase B) ; porte unique franchie le 2026-12-16 (commit des tests `4cbaf57`), implémentation `8d4cf67`, retouches après la revue `711ffb3`. Écarts avec l'esquisse ci-dessous, validés à la porte : la puissance est rapportée à la seconde écologique (`Puissance operator/(Energie, DureeEcologique)`, pas de durée générique) ; ajouts : distance, passage du plan à l'espace et retour, `FacteurK`, sauvegarde et restauration du générateur par `Etat`.

**Contenu**
- `Vec2`, `Vec3` (float et double) : opérations, norme, normalisation, produit scalaire et vectoriel, rotation autour de Z. Convention **Z vers le haut**, sol = plan XY ([[ADR-0021 Trajectoire vers la 3D]]).
- **Grandeurs typées** légères : `Quantite<Unite, T>`, sans analyse dimensionnelle complète. Au palier 0 : longueur (m), durée (s), énergie (J), puissance (W). Les opérations entre unités sont déclarées explicitement (énergie / durée = puissance) ; les autres ne compilent pas. D'autres unités s'ajoutent quand un palier en a besoin.
- **Deux unités de temps distinctes** : `SecondeNeuronale` et `SecondeEcologique`, dont l'addition ne compile pas ; la conversion passe explicitement par le facteur K ([[ADR-0029 Échelle du temps et des processus]], acceptée le 2026-12-11).
- `IdEntite` : entier 64 bits **monotone**, jamais réutilisé.

**Interface (esquisse)**
```cpp
namespace alife::core {
template <class T> struct Vec3 { T x, y, z; /* +, -, *, dot, cross, norme… */ };
template <class Unite, class T = double> class Quantite { /* valeur(), +, -, comparaisons */ };
using Energie = Quantite<unite::Joule>;
using Puissance = Quantite<unite::Watt>;
Puissance operator/(Energie, DureeEcologique);
struct IdEntite { std::uint64_t valeur; auto operator<=>(const IdEntite&) const = default; };
class GenerateurIds { public: IdEntite suivant(); };
}
```

**Critères d'acceptation**
- [x] Propriétés géométriques (RapidCheck) : symétrie, inégalité triangulaire, `cross(a, b) ⟂ a`, normalisation de norme 1.
- [x] **Tests de non-compilation** : additionner une énergie et une longueur, ou une seconde neuronale et une seconde écologique, ne compile pas (cible CMake attendue en échec).
- [x] Les propriétés en flottant précisent leur tolérance et excluent explicitement les cas dégénérés (vecteur presque nul).
- [x] Le générateur d'identifiants ne renvoie jamais deux fois la même valeur, y compris après sauvegarde et restauration de son état.

---

## T0.5 (supprimée)
> [!note] Supprimée le 2026-12-11
> Le déterminisme n'est plus exigé entre plateformes ([[ADR-0025 Déterminisme sur une même plateforme]]) : les fonctions mathématiques standard sont autorisées. La numérotation des autres tranches est conservée.

---

## T0.6 core : aléatoire à compteur
> [!success] Terminée le 2026-12-23 (PR #7, porte 3)
> Fiche : [[T0.6 - Aléatoire à compteur]]. PR #7 fusionnée le 2026-12-23 (commit `503dbc5`). Ouverte le 2026-12-22, avant T0.7 et T0.8 (choix de pilotage d'Alexandre) ; porte unique franchie le 2026-12-23 (commit des tests `d827250`), implémentation `be8eb7e`, correction après la revue `d1671f2`. Critères vérifiés sous Linux, puis sous Windows en Release et en Debug (CI de `main` à `503dbc5`).
> Écarts avec l'esquisse ci-dessous, validés à la porte : le flux reçoit un **numéro de pas** (`NumeroPas`) et non un `Instant` ; `Usage` tient sur 8 bits ; `Reproduction` et `Mutation` ne sont pas encore créés (les tranches concernées les ajouteront) ; ajouts : usages `PlacementInitial`, `Climat` et `Essai`, `flux_monde`, accès direct par numéro de bloc, `philox4x32_10` publique.

**But.** Un aléatoire **sans état**, identique quel que soit l'ordre d'exécution. Voir [[ADR-0024 Aléatoire à compteur]].

**Contenu**
- Générateur **Philox4x32-10** : un tirage est une fonction pure de (graine globale, identifiant d'entité, usage, instant, rang du tirage).
- `usage` : énumération (mouvement, reproduction, mutation, bruit neuronal…) pour séparer les flux.
- **Empaquetage des entrées** dans les 192 bits de Philox (clé de 64 bits, compteur de 128 bits) : la clé porte la graine ; le compteur porte l'entité (40 bits), l'usage (8 bits), le numéro de pas de l'horloge concernée (48 bits) et le rang du tirage (32 bits). Pas de hachage des entrées, qui introduirait des collisions. Les limites qui en découlent (nombre d'entités, durée de simulation) sont vérifiées et documentées.
- Distributions maison : uniforme [0, 1) en float et double, entier borné sans biais (méthode de Lemire), normale (Box-Muller), exponentielle, Bernoulli, Poisson pour de petites moyennes.
- **Reports de T0.4** (confirmés par Alexandre le 2026-12-16 ; [[T0.4 - Géométrie, unités, identifiants#6. Clôture (greffier)]]) : préciser dans le contrat de `normalise` (`vecteur.hpp`) qu'un vecteur dont le carré de la norme déborde donne aussi le vecteur nul ; ajouter `[[nodiscard]]` à `GenerateurIds::suivant()` (`identifiant.hpp`), sans casser de test.

**Interface (esquisse)**
```cpp
namespace alife::core {
enum class Usage : std::uint32_t { Mouvement, Reproduction, Mutation, BruitNeuronal, /*…*/ };
class Aleatoire {
 public:
  explicit Aleatoire(std::uint64_t graine);
  FluxAleatoire flux(IdEntite, Usage, Instant) const;  // aucun état partagé
};
class FluxAleatoire { public: double uniforme(); float uniformef(); double normale(double m, double s); /*…*/ };
}
```

**Critères d'acceptation**
- [x] Les vecteurs de test publiés de Philox4x32-10 sont reproduits.
- [x] Moyenne et variance de chaque distribution dans les tolérances sur 10⁶ tirages.
- [x] **Indépendance à l'ordre** : tirer les flux de 1 000 entités dans un ordre aléatoire donne les mêmes valeurs par entité que dans l'ordre croissant.
- [x] Un dépassement des limites d'empaquetage (entité ou pas trop grand) est détecté explicitement.

---

## T0.7 core : temps, calendrier, hash d'état
> [!success] Terminée le 2026-12-23 (PR #8, porte 3)
> Fiche : [[T0.7 - Temps, calendrier, hash]]. PR #8 fusionnée le 2026-12-23 (commit `6831da3`). Ouverte le 2026-12-23, avant T0.8 (choix de pilotage d'Alexandre) ; porte unique franchie le 2026-12-23 (commit des tests `0d8c3c2`), implémentation `1357b6c`, correction après la revue `458c1fb` (contrat du hacheur précisé). Critères cochés d'après les tests sous Linux ; Windows : contrôle `windows` de la PR, exigé pour la fusion.
> Écarts avec l'esquisse ci-dessous, validés à la porte : l'ordre d'ajout est presque certain et non garanti ; des secondes vers un `Instant`, on passe par un `Pas` ; ajouts : `numero_pas` et `debut_pas`, type `FacteurAnnuel`, jour limité à 86 400 s neuronales, nombre de valeurs mélangé au hash.

**Contenu**
- **Temps de simulation** : `Instant` et `Pas` en **entiers 64 bits de microsecondes de temps neuronal** ([[ADR-0015 Précision numérique mixte]]). Toutes les périodes d'horloge (250 µs, 500 µs, 10 ms…) sont des entiers.
- **Calendrier** ([[ADR-0019 Calendrier compressé]], [[ADR-0029 Échelle du temps et des processus]]) : durée d'un jour (par défaut 240 000 000 µs, soit 4 min), jours par an (24) ; conversions vers jour, année, saison, heure du jour ; **les deux facteurs de compression**, K pour le jour et f_an pour l'année.
- Conversion explicite entre `Instant` et les durées physiques (`Quantite` en secondes écologiques ou neuronales).
- **Hacheur d'état** 64 bits (mélange de type SplitMix64) : ajout d'entiers, et de flottants par leur **représentation binaire**.
- **Reports de T0.6** (confirmés par Alexandre le 2026-12-23 ; [[T0.6 - Aléatoire à compteur#6. Clôture (greffier)]]) : tester l'échec d'`entier` après des rejets qui franchissent un bloc (cas prêt à l'emploi en section 4 de la fiche) ; comparer `poisson` à sa formule recalculée dans le test ; écrire dans le contrat (`aleatoire.hpp`) que, si l'entité et le pas sont invalides, l'erreur sur l'entité l'emporte, et qu'un flux reste valable après la destruction de l'`Aleatoire` qui l'a ouvert.

**Critères d'acceptation**
- [x] Conversions exactes aux bornes (premier et dernier instant d'un jour, d'une année).
- [x] Changer un seul bit d'une donnée change le hash ; l'ordre d'ajout est significatif et documenté. Portée : le bit changé est **garanti** pour deux suites de même longueur et de mêmes types qui ne diffèrent que par une valeur ; un ordre différent change le hash presque sûrement (exception : une fois sur 2⁶⁴), sans garantie.

---

## T0.8 spatial : index horizontal et topologie
> [!success] Terminée le 2026-12-24 (PR #10, porte 3)
> Fiche : [[T0.8 - Index spatial et topologie]]. PR #10 fusionnée le 2026-12-24 (commit `736544f`). Ouverte le 2026-12-23, après T0.17 (fondations, phase B, mode conversation) ; porte unique franchie le 2026-12-24 (commit des tests `d3c7b96`, trois exceptions, aucun test), implémentation `68d489d`, revue `d2fe7aa`, corrections `6a87011`, contre-revue `29488b4`. Vérifié sous Linux, puis sur la PR (six jobs verts, dont `windows` en Release et en Debug, et l'étape de coût ; comptes dans la fiche, C22). Décisions : [[ADR-0046 Taille minimale du monde en tore]], [[ADR-0047 Coût des benchmarks comparé au commit de la porte]].
> Écarts avec le texte ci-dessous, validés à la porte : en tore, le côté doit dépasser 2 × (portée + rayon) ; la translation n'est exacte que sur une grille de pas 2ᵏ ; la hausse de 10 % se mesure contre le commit de la porte ; le temps réel sur le PC fixe passe à [[#T0.13 Acceptation du palier]]. L'interface livrée est dans la fiche (section 1), pas dans l'esquisse.

**Contenu** (voir [[spatial]])
- Hachage spatial uniforme dans le plan XY ; reconstruction complète à chaque pas de l'horloge du corps (simple et déterministe ; l'incrémental seulement si un benchmark l'exige).
- **Topologie** : tore (distance par image minimale, rayons qui franchissent les raccords) ou murs.
- Requêtes : disque, k plus proches, cône, rayon (premier disque touché). Filtre par catégorie (masque de bits).
- Résultats **triés par distance puis par identifiant**.
- Vérification de la contrainte : côté du monde ≥ 2 × portée maximale déclarée (remplacée : [[ADR-0046 Taille minimale du monde en tore]]).
- **Report de T0.6, décidé** (Q5) : mesurer le coût d'un tirage, en nombre d'instructions, dans `libs/core/bench/` : `mot`, `uniforme`, `normale`, et l'ouverture d'un flux suivie d'un tirage ([[ADR-0024 Aléatoire à compteur]]). Regarder deux coûts : les sept contrôles de fin de flux de `normale` et la division faite à chaque appel d'`entier` (section 4 de la fiche). **Fait** (coûts : [[ADR-0024 Aléatoire à compteur]] ; `core` inchangé).
- **Report de T0.6** (confirmé par Alexandre le 2026-12-23 ; [[T0.6 - Aléatoire à compteur#6. Clôture (greffier)]]) : un délai court par test dans ctest, pour qu'une boucle sans fin échoue vite ; passé à [[#T0.17 Durée des tests]] (choix d'Alexandre du 2026-12-23) : plus rien à faire ici.
- **Report de T0.17** (confirmé par Alexandre le 2026-12-23 ; [[T0.17 - Durée des tests#6. Clôture (greffier)]]) : contrôler que l'étape Debug de Windows, seule à y lancer les garde-fous, tourne aussi dans un passage vert (`if`, `continue-on-error`), et refuser `--label-exclude`. À faire avec le prochain changement de `ci.yml` (benchmark en CI), avant la porte. **Fait** (`outils:ci_conditions`).

**Interface (esquisse)**
```cpp
namespace alife::spatial {
enum class Topologie { Tore, Murs };
struct Element { core::IdEntite id; core::Vec2<float> position; float rayon; std::uint32_t categories; };
class Index {
 public:
  Index(core::Vec2<float> taille_monde, Topologie, float taille_cellule);
  void reconstruire(std::span<const Element>);
  void disque(core::Vec2<float> centre, float rayon, std::uint32_t filtre, std::vector<Resultat>&) const;
  void k_plus_proches(core::Vec2<float>, std::size_t k, std::uint32_t filtre, std::vector<Resultat>&) const;
  void cone(core::Vec2<float> origine, float direction, float demi_angle, float portee, std::uint32_t filtre, std::vector<Resultat>&) const;
  std::optional<Impact> rayon(core::Vec2<float> origine, core::Vec2<float> direction, float portee, std::uint32_t filtre) const;
};
}
```

**Critères d'acceptation**
- [x] **Propriété** : sur des nuages aléatoires, chaque requête donne exactement le résultat d'une recherche exhaustive, en tore et en murs.
- [x] Tore : translater tout le monde ne change aucun résultat (sur la grille, voir ci-dessus).
- [x] Un monde trop petit pour la portée déclarée est refusé avec un message clair.
- [x] **Benchmark de référence** (profil `grand`) : requête disque de 5 m parmi 50 000 entités sur 250 × 250 m. Mesuré en **nombre d'instructions** en CI (les runners partagés sont trop instables pour mesurer un temps) ; le temps réel est mesuré sur le PC fixe d'Alexandre. Une régression de plus de 10 % en instructions fait échouer le job. *Fait : étape de coût verte sur la PR #10 (C22 de la fiche) ; temps réel reporté à T0.13.*

---

## T0.9 sched : horloges, phases, parallélisme déterministe
> [!success] Terminée le 2026-12-24 (PR #11, porte 3)
> Fiche : [[T0.9 - Horloges, phases, parallélisme]]. PR #11 fusionnée le 2026-12-24 (commit `b3a29f4`). Ouverte le 2026-12-24 (`48d115f`), après T0.8 (choix de pilotage d'Alexandre ; fondations, phase B, mode conversation) ; porte unique franchie le 2026-12-24 (commit des tests `805c1d3`, aucune exception), implémentation `e12b3bd`, revue `34b11bb`, corrections de texte `6b54ce2`, contre-revue `721e933`. Vérifié sous Linux, puis sur la PR (six jobs verts, dont `windows` en Release et en Debug, et `tsan` ; comptes dans la fiche, C22). Décision : [[ADR-0048 Ordre des systèmes et lots de taille fixe]].
> Écarts avec le texte ci-dessous, validés à la porte : une horloge est une période, sans nom ; les systèmes passent l'un après l'autre, et « lire t, écrire t+1 » ne vaut qu'à l'intérieur d'un système ; le sous-cyclage n'égale l'horloge fine que sous condition ; le point d'extension du pool passe au palier 11 ([[Feuille de route]]). L'interface livrée est dans la fiche (section 1), pas dans l'esquisse.

**Contenu** (voir [[sched]] et [[Horloges et ordonnancement]])
- Horloges nommées, de période entière en µs (remplacé : une horloge est une période, sans nom). Systèmes rattachés à une horloge, avec une **priorité** qui fixe l'ordre à instant égal.
- Trois phases par système : **préparer** (parallèle, lit l'état t, écrit des intentions), **résoudre** (séquentiel, ordre stable), **appliquer** (parallèle, écrit l'état t+1). « t » et « t+1 » ne valent qu'à l'intérieur d'un système ([[ADR-0048 Ordre des systèmes et lots de taille fixe]]).
- Découpage en **lots de taille fixe, indépendante du nombre de threads** ; les résultats des lots sont fusionnés dans l'ordre des lots. C'est ce qui garantit le même résultat avec 1 ou 16 threads.
- **Sous-cyclage** : un système enregistré sur l'horloge du corps peut avancer en interne de N pas d'une horloge plus fine, entité par entité, sans synchronisation (c'est le cas du cerveau : ses entrées ne changent qu'au pas du corps).
- **Double tampon limité à l'état lu par d'autres entités** ; l'état privé d'une entité (son cerveau, par exemple) n'est pas dupliqué.
- **Identifiants des naissances** attribués en phase séquentielle, dans un ordre stable.
- Pool de threads maison (`std::jthread`), sans dépendance externe, avec un **point d'extension** pour que d'autres bibliothèques (le moteur physique plus tard) puissent l'utiliser. **Point d'extension reporté au palier 11** (question 4 de la fiche).
- Le rythme d'affichage (temps réel, accéléré) relève des applications : `sched` avance aussi vite qu'on le lui demande.
- **Reports de T0.6** ([[T0.6 - Aléatoire à compteur#6. Clôture (greffier)]]) : contrôler à l'enregistrement qu'un usage aléatoire n'est déclaré que par un système (**décidé**, Q3) ; le contexte d'un système fournit le `NumeroPas` (section 1 de la fiche, « Hors périmètre »). **Fait**.
- **Reports de T0.7** ([[T0.7 - Temps, calendrier, hash#6. Clôture (greffier)]]) : le numéro de pas d'une horloge ne revient jamais en arrière, et la divisibilité des périodes pour le sous-cyclage (**décidé** à la porte). Confirmés par Alexandre le 2026-12-23, ici au premier emploi du hacheur, au plus tard en T0.13 : vérifier le hash au bit près au-delà de 50 valeurs ; combler trois petits trous de test (NaN en `float`, produit de `vers_pas`, année démesurée avec un jour ordinaire), décrits en section 4 de la fiche. **Fait** (C18, C19 de la fiche T0.9).
- **Reports de T0.8** (confirmés par Alexandre le 2026-12-24 ; [[T0.8 - Index spatial et topologie#6. Clôture (greffier)]]), au plus tard en T0.13, avec les trous de test de T0.7 : compléter les mondes de `repond` (`libs/spatial/tests/test_index_cas.cpp`) par des éléments de catégorie 0 et ajouter les cas G20 à G24 (remarques R1 et R3 de la revue) ; écrire le domaine des longueurs dans le contrat de `spatial` (R6). **Fait** (C20 de la fiche T0.9 ; domaine dans `index.hpp`).

**Interface (esquisse)**
```cpp
namespace alife::sched {
class Ordonnanceur {
 public:
  explicit Ordonnanceur(std::size_t nb_threads);
  HorlogeId horloge(std::string nom, core::Pas periode);
  void systeme(std::string nom, HorlogeId, int priorite, Systeme&);
  void avancer_jusqua(core::Instant);
};
template <class F> void pour_chaque_lot(Contexte&, std::size_t nb_elements, F&& f);  // lots fixes
}
```

**Critères d'acceptation**
- [x] Sur une durée donnée, chaque système est appelé exactement le nombre de fois attendu.
- [x] À instant égal, l'ordre d'exécution suit les priorités, puis l'ordre d'enregistrement.
- [x] **Hash identique avec 1, 2, 8 et 16 threads** sur un système de test qui fait des sommes et des tirages aléatoires.
- [x] Un système sous-cyclé de N pas donne le même résultat qu'un système enregistré directement sur l'horloge fine, **à la condition** que tout système qui écrit ses entrées ou lit ses sorties ait une période multiple de la sienne et passe avant lui ([[ADR-0048 Ordre des systèmes et lots de taille fixe]], point 8 ; autres conditions : table S de la fiche).
- [x] Aucun signalement de ThreadSanitizer.

*Cochés sur les constats faits sous Linux (sections 3 et 4 de la fiche) ; confirmés sous Windows et en CI sur la PR #11 (C22).*

---

## T0.10 metrics : séries, événements, export
> [!success] Terminée le 2026-12-25 (PR #12, porte 3)
> Fiche : [[T0.10 - Séries, événements, export]]. PR #12 fusionnée le 2026-12-25 (commit `e84066d`). Ouverte le 2026-12-24 (`ae4d918`), après T0.9 (choix de pilotage d'Alexandre ; fondations, phase B, mode conversation) ; porte unique franchie le 2026-12-24 puis **refaite le 2026-12-25** pour les seuls tests (commit des tests `963a130`, aucune exception), implémentation `7812e89`, revue `4b1445e`, correction `5cd4198`, contre-revue `11197c2`. Vérifié sous Linux et sous Windows, puis sur la PR (six jobs verts ; comptes dans la fiche, C17). Décision : [[ADR-0049 Format des mesures et des sorties]].
> Écarts avec le texte ci-dessous, validés à la porte : le schéma est dans un fichier à part (`schema.csv`) ; la mesure passe avant les autres systèmes ; le hash avec et sans métriques est vérifié sur deux simulations jouets, l'ensemble en T0.11 ; le choix du dossier `runs/<scénario>/<graine>/` passe en T0.12.

**Contenu** (voir [[metrics]])
- Séries temporelles nommées, avec unité et période d'échantillonnage ; agrégation par fenêtre (min, moyenne, max) pour borner la mémoire.
- Événements datés : type, entité, champs.
- Export CSV dans un dossier d'exécution (`runs/<scénario>/<graine>/`), avec un en-tête décrivant le schéma (remplacé : un fichier `schema.csv` ; `exporter` reçoit le chemin du dossier).

**Critères d'acceptation**
- [x] Séries exactes sur un système de test.
- [x] **Le hash d'état est identique avec et sans métriques**, sur deux simulations jouets (C11 de la fiche) ; sur le monde de particules en T0.11.
- [x] Les CSV produits sont relus et validés contre leur schéma.

*Cochés sur les tests C2, C3, C8 et C11, verts sous Linux et dans la CI de la branche à `11197c2`, Windows compris ; confirmés sur la PR #12, job `integrite` compris (C17).*

**Report de T0.9** (confirmé par Alexandre le 2026-12-24 ; [[T0.9 - Horloges, phases, parallélisme#6. Clôture (greffier)]]), au plus tard en T0.13, et avant toute modification de `libs/sched/src/pool.cpp` : combler les trous de test R4 à R7 et R11 de la revue (cas décrits en section 4 de la fiche). **Fait** (C12 à C15 de la fiche T0.10).

---

## T0.11 world et command : squelettes, monde de particules, journal
> [!success] Terminée le 2026-12-25 (PR #13, porte 3)
> Fiche : [[T0.11 - Monde de particules, commandes, rejeu]]. PR #13 fusionnée le 2026-12-25 (commit `5fa39e4`). Ouverte le 2026-12-25 (`a2577df`), après T0.10 (choix de pilotage d'Alexandre ; fondations, phase B, mode conversation). Porte unique franchie le 2026-12-25 (commit des tests `5f05213`, aucune exception), implémentation `4857f97`, revue `e850359`, correction `68fe01e`, contre-revue `ca8eb49`. Vérifié sous Linux, puis sur la PR (six jobs verts, première exécution sous Windows comprise ; comptes et durées dans la fiche, C18). Décision : [[ADR-0050 Commandes datées, journal et rejeu]].
> Écarts avec le texte ci-dessous, validés à la porte : l'échange est divisé par le nombre de voisines ; le monde de particules a un en-tête public, car T0.12 et T0.13 le lancent ; une commande prend toute date ; les événements sont notés par la commande, entre deux avancements ; une série de plus, `particules_hors_monde` ; `command` dépend aussi de `metrics`.

**Contenu**
- **Monde de particules** (dans `world`, réservé aux tests) : chaque particule a une position (z = 0), une vitesse et une **énergie**. Deux systèmes :
  - mouvement : marche aléatoire, avec bouclage en tore ou rebond sur les murs ;
  - échange : deux particules proches s'échangent de l'énergie proportionnellement à leur différence. Chaque paire est calculée en phase de préparation, et les transferts sont appliqués dans un ordre stable.
- Un **réservoir** global reçoit l'énergie des particules retirées et fournit celle des particules ajoutées.
- **Commandes** (`command`) : ajouter une particule, retirer une particule, modifier un paramètre. Chacune est datée et appliquée **à la frontière d'un pas**.
- **Journal** des commandes, et **rejeu** : graine + état initial + journal → simulation identique.
- **Report de T0.10** (validé à la porte ; [[T0.10 - Séries, événements, export]], section 1, « Branchement dans `world` ») : brancher [[metrics]]. Un système de mesure par période, à la plus petite priorité, qui passe **le premier** : somme dans `preparer`, mesure dans `resoudre`, à la date `maintenant()`. Il déclare l'énergie totale, le réservoir, le nombre de particules, les ajouts et les retraits. Les événements sont notés dans le `resoudre` du système qui les produit, lots dans l'ordre. Sans métriques : ni registre, ni système de mesure.
- **Report de T0.10** (validé à la porte) : vérifier que le hash est identique avec et sans métriques sur le monde de particules, **comparé à chaque pas** et non seulement à la fin.

**Critères d'acceptation**
- [x] **Conservation** : énergie des particules + réservoir constante à 10⁻¹² près en relatif (double), à chaque pas, sur 20 graines.
- [x] Aucune particule hors du monde.
- [x] Le rejeu d'un journal redonne le même hash final.
- [x] Une commande datée de l'instant t est appliquée exactement à t.

*Cochés sur les tests C6, C3, C15 et C11 de la fiche, verts sous Linux ; confirmés sous Windows et en CI sur la PR #13 (C18). Les deux reports de T0.10 sont faits (C10, C13 et C16).*

---

## T0.12 Scénarios et app-headless
> [!success] Terminée le 2026-12-26 (PR #14, porte 3)
> Fiche : [[T0.12 - Scénarios et app-headless]]. PR #14 fusionnée le 2026-12-26 (commit `45cddbf`). Ouverte le 2026-12-25, après T0.11 (choix de pilotage d'Alexandre ; fondations, phase B, mode conversation). Porte unique franchie le 2026-12-25 (commit des tests `0ef8113`, aucune exception), implémentation `ead36d0`, corrections `d5f88f6` et `776b7dd`, seconde contre-revue `78cd457`. Vérifié sous Linux, puis sur la PR (six jobs verts, première exécution sous Windows comprise ; comptes et durées dans la fiche, C18). Décision : [[ADR-0051 Format des scénarios et des verdicts]].
> Écarts avec le texte ci-dessous, validés à la porte : `au_moins` et `au_plus` au lieu de `superieur_a` et `inferieur_a`, et « entre » s'écrit avec deux critères ; `equilibre_avant`, la date de départ et les profils attendent le palier 1 ; la lecture des scénarios a sa brique, [[scenario]]. L'étage fumée est livré ; nocturne et acceptation vont en T0.13.

**Contenu**
- Lecture des scénarios TOML ([[ADR-0010 Outillage de tests et format des scénarios]]) : sections `scenario`, `monde`, `population_initiale`, `evenements`, `criteres`. Erreurs avec numéro de ligne.
- **Report de T0.7** (confirmé par Alexandre le 2026-12-23 ; [[T0.7 - Temps, calendrier, hash#6. Clôture (greffier)]]) : réglage de la date de départ d'un scénario. Par défaut, le premier jour du printemps à minuit (précision d'Alexandre à la porte de T0.7) ; T0.7 ne livre aucun réglage.
- Jeux de graines aléatoires nommés : `scenarios/graines/reference_20.toml`.
- Exécutable **`biome-headless`** : `biome-headless run <scénario> [--threads N] [--sortie <dossier>]`. Les graines tournent en parallèle.
- Évaluation des critères : métrique nommée, condition (`inferieur_a`, `superieur_a`, `entre`, `constant_a`, `equilibre_avant`…), instant ou « à tout instant », proportion minimale de graines. Une métrique composée (un rapport, par exemple) est une métrique nommée calculée par la brique qui la produit, pas une expression du fichier de scénario.
- Trois étages d'exécution ([[ADR-0026 Méthode révisée après audit]]) : fumée (moins de 10 min, à chaque PR), nocturne (sur le PC fixe, par un script local), acceptation de palier (campagne hors CI, rapport versionné).
- **Reports de T0.10** (hors périmètre validé à la porte ; [[T0.10 - Séries, événements, export]], section 1) : juger les critères à partir de ce que donne [[metrics]] (table T) ; composer `runs/<scénario>/<graine>/` ; vérifier que le nom du scénario est valable sous Windows ([[Écrire des fichiers avec la bibliothèque standard]], section 2) ; une option « remplacer », `exporter` refusant un dossier non vide.
- **Reports de T0.10** (confirmés par Alexandre le 2026-12-25 ; [[T0.10 - Séries, événements, export#6. Clôture (greffier)]]) : deux exports simultanés vers le même dossier se mélangent (R8) ; dire que `schema.csv` ne protège pas d'une coupure de courant (R9) ; essayer les fichiers dans Excel, dont un fichier resté ouvert.
- **Reports de T0.11** (hors périmètre validé à la porte ; [[T0.11 - Monde de particules, commandes, rejeu]], section 1), à contrôler par l'application : un refus dans le journal d'un scénario (sans doute un échec) ; une commande datée après la fin, qui ne s'applique jamais ; la dernière mesure, car une commande datée de la fin est appliquée mais pas mesurée ; la conservation jugée contre `Depart::energie_totale`, en écart relatif.
- **Report de T0.11** (R1 de la revue) : comparer deux journaux par `==` échoue si une commande contient un NaN, qu'un scénario TOML peut écrire.
- **Reports de T0.11** (confirmés par Alexandre le 2026-12-25 ; [[T0.11 - Monde de particules, commandes, rejeu#6. Clôture (greffier)]]), au plus tard en T0.13 : six petits trous de test (R4 et R5) et un commentaire de `simulation.hpp` (R6).
- Sorties : rapport lisible, `verdict.toml`, CSV de [[metrics]]. **Code de sortie non nul** si un critère échoue : c'est ce qui permet d'en faire un test de CI.
- Choisir comment le validateur écrit ses rapports de campagne : ajouter `Write` à sa définition, ou les faire écrire par l'outil de campagne (dette de [[T0.14 - Ajustements des agents]]).

**Critères d'acceptation**
- [x] Deux scénarios témoins : l'un doit passer, l'autre échouer, avec le bon verdict pour chaque critère.
- [x] Un fichier mal formé produit une erreur qui cite la ligne.
- [x] Le même scénario lancé deux fois donne des sorties identiques octet pour octet (hors horodatage du rapport).

*Cochés sur les tests C15, C2 et C13 de la fiche, verts sous Linux ; confirmés sous Windows et en CI sur la PR #14 (C18). « Témoins » : voir [[Glossaire]].*

---

## T0.13 Acceptation du palier
> [!success] Terminée le 2026-12-28 (PR #15, porte 3) — critères du palier remplis
> Fiche : [[T0.13 - Acceptation du palier]]. PR #15 fusionnée le 2026-12-28 (commit `e7c3ab5`). Ouverte le 2026-12-26, après T0.12 (choix de pilotage d'Alexandre ; fondations, phase B, mode conversation). Porte unique franchie le 2026-12-27 (commit des tests `4b40e50`, une exception : `tools/campagne.py`), implémentation `5632a58`, corrections `cacf8e0` et `592e506`, dernière relecture `c891e7f`. Vérifié sous Linux, sur la PR (six jobs verts, Windows compris) et sur le portable d'Alexandre (trois campagnes) ; constats et durées dans la fiche, « Porte 3 ». Rapport du palier : `scenarios/rapports/palier-0.md`. Décision : [[ADR-0052 États de référence et campagne sur un ordinateur]].
> Écarts avec le texte ci-dessous, validés à la porte : campagne lancée à la main, sans veille empêchée ni lancement programmé (palier 1) ; les petits benchmarks ne sont pas chronométrés, une simulation entière l'est à leur place ; la fusion n'attend pas la campagne sur le PC d'Alexandre.

**Contenu**
- `scenarios/p0/particules.toml` : monde de 30 × 30 m (les profils, dont `mini`, attendent le palier 1), 20 graines, critères de conservation et de confinement ; le déterminisme se vérifie à côté, en comparant plusieurs exécutions.
- `scenarios/reference/hashes-<plateforme>.toml` : hash final attendu pour chaque graine, **par plateforme** ([[ADR-0025 Déterminisme sur une même plateforme]]).
- Script de campagne nocturne pour le PC fixe d'Alexandre : scénarios complets et benchmarks, rapport et historique des mesures.
- **Reports de T0.7** ([[T0.7 - Temps, calendrier, hash#6. Clôture (greffier)]]) : un entier TOML est signé, donc écrire sans doute les hash en texte hexadécimal (à vérifier alors). Les trous de test du hacheur ont été comblés en T0.9.
- **Reports de T0.8** (confirmés par Alexandre le 2026-12-24 ; [[T0.8 - Index spatial et topologie#6. Clôture (greffier)]]) : temps réel des benchmarks sur le PC fixe et suivi de la dérive lente des coûts ([[ADR-0047 Coût des benchmarks comparé au commit de la porte]]). Les compléments de la table G et le domaine des longueurs ont été faits en T0.9.
- **Report de T0.9** (hors périmètre validé à la porte ; section 1 de la fiche) : temps réel des boucles à plusieurs threads.
- **Reports de T0.9** (confirmés par Alexandre le 2026-12-24 ; [[T0.9 - Horloges, phases, parallélisme#6. Clôture (greffier)]]) : mesurer le gain du parallélisme et non le seul temps (R8) ; les trous de test R4 à R7 et R11 ont été comblés en T0.10.
- **Reports de T0.11** ([[T0.11 - Monde de particules, commandes, rejeu#6. Clôture (greffier)]]) : constater, sans l'exiger, que le monde de particules donne le même hash sous Linux et sous Windows. Pour le gain du parallélisme ci-dessus : dans ce monde, la reconstruction de l'index et l'application des transferts restent dans un seul thread.
- **Laissé par [[T0.12 - Scénarios et app-headless]]** (section 1, « Ce qui reste à T0.13 ») : écrire `scenarios/p0/particules.toml` (avec `taille_m = [30, 30]`, faute de profils) et l'inscrire dans l'étage fumée ; les hash de référence et leur comparaison (`graines[].hash` de `verdict.toml`, en texte hexadécimal : [[ADR-0051 Format des scénarios et des verdicts]], point 6) ; quatre lancements avec `--threads-par-graine` 1, 2, 8 et 16, et comparaison des `verdict.toml` octet pour octet ; le script nocturne.
- **Report de T0.12** (remarque d'Alexandre à la porte) : réécrire dans `scenarios/README.md` la phrase sur les témoins. Proposition : « deux scénarios qui vérifient `biome-headless` lui-même : `reussi.toml`, dont tous les critères sont remplis, doit donner « réussi » ; `echoue.toml`, qui contient exprès des critères impossibles à remplir, doit donner « échoué » ».
- **Report de T0.12** : un avancement affiché pendant une campagne de nuit, si le besoin apparaît.
- **Reports de T0.12** (confirmés par Alexandre le 2026-12-26 ; [[T0.12 - Scénarios et app-headless#6. Clôture (greffier)]]) : tests du rapport, des corrections de la revue et de `tolerance_relative` avec `au_plus` (R8 et R12).
- **Report de T0.12** (essai d'Alexandre) : mode d'emploi Google Sheets dans `libs/metrics/README.md`, et dire que celui d'Excel n'a pas été essayé.

**Critères d'acceptation du palier**
- [x] Hash d'état identique avec 1, 2, 8 et 16 threads sur le monde de particules.
- [x] Hash identique entre deux exécutions sur une même plateforme, pour les 20 graines (Linux en CI, Windows sur le PC d'Alexandre).
- [x] Rejeu d'un journal de commandes avec hash identique.
- [x] Conservation de l'énergie à chaque pas sur les 20 graines.
- [x] Index spatial = recherche exhaustive (propriétés), en tore et en murs.
- [x] CI verte sur toutes les configurations ; garde-fous actifs (couches, tests intouchés, formatage). *Coché le 2026-12-28 sur les six jobs de la PR #15.*
- [x] Les agents sont définis et ont produit au moins une tranche complète (T0.3) ; les fiches de tranche sont à jour. *Coché à la clôture de la fiche de T0.13.*

*Constats du 2026-12-27 : `scenarios/rapports/palier-0.md`, « Critères du palier ». Le palier est accepté ; les deux tranches qui suivent ne changent aucun calcul.*

---

## T0.18 Noms en anglais : le C++ et les formats
> [!success] Terminée le 2026-12-28 (PR #17, porte 3, commit de fusion `ce199cd`)
> Fiche : [[T0.18 - Noms en anglais, C++ et formats]]. Demandée par Alexandre le 2026-12-28. Nature : outillage (une seule porte avant l'implémentation). Décision : [[ADR-0054 Noms en anglais dans le code]].

**But.** Donner des noms anglais à tout le code C++ et aux formats, sans changer un seul calcul, avant que le palier 1 n'ajoute du code.

**Contenu**
- `libs/`, `apps/` et `sandbox/` : types, fonctions, variables, constantes, noms de fichiers, cibles et options CMake. Environ 170 fichiers, 30 000 lignes et 2 500 noms.
- Formats : clés des scénarios et de `verdict.toml`, colonnes et noms des séries dans les CSV, métriques, options de `biome-headless`. `scenarios/`, `scenarios/README.md` et ce que `tools/campagne.py` lit de ces fichiers suivent.
- Restent en français : commentaires, messages, rapports, phrases qui nomment les tests (la CI compare les tests par leur nom, et les fiches les citent).
- Une table de correspondance français → anglais, d'abord validée par Alexandre pour les notions du projet (monde, pas, lot, graine, réservoir…), puis reportée dans le [[Glossaire]].
- Notes tenues à jour : briques, [[Applications]], `README.md` et `CLAUDE.md` des briques. Les fiches fermées et les ADR acceptés ne changent pas.

**À traiter à la spécification**
- **Le périmètre gelé** : tests, scénarios, fichiers CMake et en-têtes sont renommés avant la porte, `src/` après. Le code ne compile donc pas entre les deux : dire comment la porte se juge.
- **Prouver qu'un renommage n'est qu'un renommage** : appliquer la table à l'envers doit redonner le code d'avant.
- **La série de vitesse** a pour clé le nom du scénario (`vitesse_foule`) : le changer en commencerait une autre.

**Critères d'acceptation du renommage**
- [x] Les 20 états de référence sont les mêmes, sous Linux et sous Windows. *Constaté sur la PR #17.*
- [x] Les dix comptes d'instructions sont les mêmes (Linux ; `integrite` les recompare sur la PR, entre la porte et la tête).
- [x] Les 396 tests passent, sous le même nom. *Constaté sur la PR #17 (396 sous Linux ; 391 sous Windows, où cinq tests n'existent pas).*
- [x] Plus aucun nom français dans le code C++ ni dans les formats, hors les exceptions écrites dans la fiche (quatorze fichiers nommés d'après un test) et `rendez_vous`, dans le vérificateur du pool (dette R4, pour T0.19).

Les autres critères sont fixés par l'architecte dans la fiche de tranche.

**Livré** : voir la section 6 de la fiche. Deux points diffèrent du contenu prévu ci-dessus : les mots-clés de CMake passent à T0.19, et la preuve rejoue la table à l'endroit sur le code d'avant (à l'envers, cela ne marche pas).

---

## T0.19 Noms en anglais : les outils
> [!success] Terminée le 2026-12-29 (PR #18, porte 3, commit de fusion `cf91dc7`)
> Fiche : [[T0.19 - Noms en anglais, les outils]]. Demandée par Alexandre le 2026-12-28. Nature : outillage (une seule porte avant l'implémentation). Décision : [[ADR-0054 Noms en anglais dans le code]].

**But.** La même chose pour `tools/` : environ 12 700 lignes de Python, dont 9 000 de tests. Séparée de T0.18, parce que ces outils la contrôlent.

**Ce que T0.18 lui laisse** (fiche de T0.18, partie B et section 6)
- Les noms Python des trois `.py` de `apps/headless/tests/`. Les noms de ces trois fichiers ne changent pas : un nom de test en vient.
- `cmake/*.cmake` : `COUCHE`, `DELAI_TESTS`, `BIOME_GRAINE_*`, les messages `[ALIFE-…]`.
- Les variables d'environnement `BIOME_TEST_*` et les étiquettes ctest `fumee`, `outils`, `non_compilation`.
- `verifier_non_compilation.cmake` (le nom du fichier) ; `sandbox/verificateur-pool/` (nom du dossier, `lancer.sh`, option `--defaut`) ; le dossier de travail `travail` d'`apps/headless/CMakeLists.txt`.
- `scenarios/vitesse/` : dossier, fichier et nom `vitesse_foule`, clé de l'historique des vitesses.
- `tools/` en entier : de `tools/campagne.py`, T0.18 n'a changé que ce qu'il lit de `biome-headless` (son option `--sortie`, son `rapport.md` et `historique.csv` restent).
- Les chemins d'exemple devenus faux dans trois modules de `tools/tests/` (`scenarios/p0/particules.toml`, `scenarios/graines/`).
- **Supprimer `sandbox/rename/`** à la clôture ; la table reste.
- Dette de la revue, à traiter **avant sa porte**, tant que les scripts de preuve existent (destination confirmée par Alexandre à la porte 3 de T0.18) : R3 (homonymes locaux mal traduits, dans des tests et un banc) et R4 (sept noms qui se lisent mal, dont `rendez_vous`).

**À traiter à la spécification**
- Les noms des scripts et leurs options sont cités par `.github/workflows/ci.yml`, `.claude/`, `CLAUDE.md` et CMake : fichiers à déposer par Alexandre, essai à blanc des blocages.
- `historique.csv`, sur les ordinateurs d'Alexandre : garder les campagnes déjà notées.
- La dette de `tools/campaign.py` (R6, R8, R9, R11 de T0.13) n'y est pas traitée : un renommage ne corrige rien d'autre. Elle reste au palier 1.

**Critères d'acceptation** : fixés par l'architecte dans la fiche de tranche (C1 à C16).

**Livré** : voir la section 6 de la fiche, qui dit ce qui reste à constater sur la PR. Les listes ci-dessus parlent des noms d'avant la tranche.

---

## Risques et parades
| Risque | Parade |
|---|---|
| Le déterminisme multithread échoue sur un détail (ordre de fusion, tirage aléatoire) | T0.6 et T0.9 arrivent tôt, avec leurs tests de hash 1 contre N threads |
| La CI devient lente | scénarios courts en CI, sur un petit monde (en profil `mini` quand les profils existeront, au palier 1) ; scénarios complets sur un ordinateur, par une campagne |
| On sur-conçoit les fondations | chaque élément doit servir un critère de ce palier ; le reste attend |
| La procédure d'agents est trop lourde | une seule porte par tranche de fondations ; passage en phase B après deux tranches réussies |

## Points soumis à la porte 1 (validés le 2026-12-09)
1. **Aléatoire à compteur (Philox)** au lieu de PCG : [[ADR-0024 Aléatoire à compteur]].
2. **Temps en microsecondes entières.**
3. **Règle des couches vérifiée par CMake** à la configuration, plutôt que par un script séparé.
4. ~~Branches de tranche locales et tag `porte2/…`~~ : remplacé par une PR par tranche et le commit de la porte inscrit dans la fiche ([[ADR-0026 Méthode révisée après audit]]).
5. **Pool de threads maison**, sans TBB : un petit groupe de threads créé au démarrage et réutilisé pour exécuter les lots, plutôt qu'une bibliothèque externe comme Intel TBB.
6. Le monde de particules comme scénario d'acceptation du palier.

## Points soumis à la porte de la révision (validés le 2026-12-11)
1. Suppression de T0.5 (fonctions mathématiques standard autorisées).
2. Deux unités de temps distinctes dans `core` dès T0.4 ([[ADR-0029 Échelle du temps et des processus]]).
3. Garde-fous étendus dans T0.3 : blocages des agents, contrôle d'intégrité des tests en CI, graine fixe de RapidCheck, avertissements de conversion, hygiène de la CI.
4. Sous-cyclage du cerveau et double tampon limité dans T0.9.
5. Hashes de référence par plateforme et campagne nocturne locale dans T0.13.
