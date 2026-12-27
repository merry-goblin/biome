---
tags: [reference]
statut: partiellement vérifié
date: 2026-12-26
---
# Campagne de nuit sous Windows (référence d'outil pour T0.13)

Fiche demandée pour [[T0.13 - Acceptation du palier]] : questions RC5 à RC10. Sources consultées le **2026-12-26**. Compilation et installation : [[Compiler sous Windows avec Visual Studio 2026]].

Déjà établi ailleurs, non repris ici : [[Précision de sin et cos]], [[Catch2, CMake et MSVC - questions de T0.15]], [[Cachegrind - compter les instructions en CI]].

**Versions.** Python lu à `v3.14.0`, glibc à `glibc-2.42`, Catch2 à `v3.16.1`. Les pages de Microsoft valent pour Windows 10 et 11. **Rien n'a été exécuté.**

**Limite de lecture** : les pages web passent par un service qui les résume. « Déduction », « estimation » et « de mémoire » signalent ce qu'aucune source lue n'énonce.

## L'essentiel
1. **Lancer à la main le soir suffit.** Une tâche planifiée tourne par défaut en priorité basse, ce qui fausse les temps.
2. **Python peut empêcher la veille sans rien installer**, mais ni un capot fermé, ni un redémarrage de Windows Update.
3. **Dix mesures par benchmark et par nuit, réparties en tours.** Garder le minimum ; la médiane sert à juger la nuit.
4. **Les benchmarks actuels sont trop courts** pour être chronométrés de l'extérieur, et leur zone mesurée ne fait rien sous Windows.
5. **« A ralenti » se juge sur trois nuits et contre deux références** : les nuits récentes (rupture) et une référence fixe (dérive lente).
6. **Le hash du monde de particules devrait être le même partout**, Windows et Linux compris.

## Sources

| Id | Source | Type | URL |
|---|---|---|---|
| S1 | Microsoft : `SetThreadExecutionState`, `PowerSetRequest`, `GetProcessTimes`, `ITaskSettings` | documentation officielle | https://github.com/MicrosoftDocs/sdk-api |
| S2 | Microsoft, Win32 : schéma et sécurité du Planificateur, *Scheduling Priorities*, *System Sleep Criteria*, horodatage | documentation officielle | https://github.com/MicrosoftDocs/win32 |
| S3 | Microsoft Learn, `powercfg` | documentation officielle | https://learn.microsoft.com/en-us/windows-hardware/design/device-experiences/powercfg-command-line-options |
| S4 | Microsoft Learn, redémarrages après mise à jour (2026-12-02) | documentation officielle | https://learn.microsoft.com/en-us/windows/deployment/update/waas-restart |
| S5 | Microsoft : `schtasks create` ; `New-ScheduledTaskSettingsSet` | documentation officielle | https://github.com/MicrosoftDocs/windowsserverdocs ; https://learn.microsoft.com/en-us/powershell/module/scheduledtasks/new-scheduledtasksettingsset |
| S6 | Python : `time`, `timeit`, `os`, `resource`, `subprocess`, `pytime.c` | documentation et code officiels | https://github.com/python/cpython/tree/v3.14.0 |
| S7 | Google Benchmark, dossier `docs` (2026-12-22) | documentation du projet | https://github.com/google/benchmark/tree/main/docs |
| S8 | J. Chen, J. Revels, « Robust benchmarking in noisy environments », 2016, sections I-B, IV-B, V | prépublication | https://arxiv.org/abs/1608.04295 |
| S9 | Microsoft Learn, ralentissements dus à Defender | documentation officielle | https://learn.microsoft.com/defender-endpoint/troubleshoot-performance-issues |
| S10 | LLVM LNT, `lnt/server/reporting/analysis.py` | code source officiel | https://github.com/llvm/llvm-lnt |
| S11 | Chromium, Catapult : `find_change_points.py`, `common/defaults.py` | code source officiel | https://github.com/catapult-project/catapult |
| S12 | rustc-perf : `comparison-analysis.md`, `comparison.rs` | documentation et code du projet | https://github.com/rust-lang/rustc-perf |
| S13 | D. Daly et al. (MongoDB), détection de rupture en CI, ICPE 2020 | article | https://arxiv.org/abs/2003.00584 |
| S14 | Université Cornell, *Parallel efficiency* | cours | https://cvw.cac.cornell.edu/parallel/efficiency/about-efficiency |
| S15 | WikiChip et TechPowerUp (2600) ; PC Perspective (1600X) | **non officiel** | https://en.wikichip.org/wiki/2600 ; https://techpowerup.com/review/amd-ryzen-5-2600/3.html ; https://pcper.com/2017/04/the-ryzen-5-review-1600x-and-1500x-take-on-core-i5/3/ |
| S16 | AMD, note sur le SMT des EPYC, avril 2025 | document du fabricant | https://www.amd.com/content/dam/amd/en/documents/epyc-business-docs/white-papers/amd-epyc-smt-technology-brief.pdf |
| S17 | Microsoft Learn : `_set_FMA3_enable` ; `/fp` ; `/arch` (x64) | documentation officielle | https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/get-fma3-enable-set-fma3-enable ; https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior ; https://learn.microsoft.com/en-us/cpp/build/reference/arch-x64 |
| S18 | glibc : `NEWS`, `manual/math.texi`, `sysdeps/x86_64/fpu/multiarch` | documentation et code officiels | https://github.com/bminor/glibc/tree/glibc-2.42 |
| S19 | D. Monniaux, « The pitfalls of verifying floating-point computations », 2008, sections 2.2, 3.1, 4 | article | https://arxiv.org/abs/cs/0701192 |
| S20 | B. Gladman et al., précision des fonctions mathématiques, août 2025, tableaux 1 et 3 | prépublication | https://homepages.loria.fr/PZimmermann/papers/glibc242.pdf |
| S21 | Catch2, `docs/command-line.md`, rapporteur XML | documentation et code officiels | https://github.com/catchorg/Catch2/tree/v3.16.1 |

**Non lus** : le texte d'IEEE 754 (payant) ; une source d'AMD sur les CCX du 2600.

## RC5. Empêcher la veille
**`SetThreadExecutionState`** (S1) : au début `ES_CONTINUOUS | ES_SYSTEM_REQUIRED` (0x80000001), à la fin `ES_CONTINUOUS` seul (0x80000000). Zéro en retour signale un échec.
- Appel par `ctypes.windll.kernel32`, bibliothèque standard de Python.
- Le système compte les demandes **par thread** (S2) : appeler depuis le thread principal. La demande disparaît avec le programme (déduction).
- L'écran s'éteint quand même, sans gêner.

**Ce que cela n'empêche pas**
- La veille demandée par l'utilisateur : menu, bouton, capot fermé (S1).
- Sur batterie, en veille moderne : Windows abandonne la demande cinq minutes après l'heure normale de veille (S1, écrit pour `PowerSetRequest`, même règle ici par déduction). **Brancher le portable.**
- Un redémarrage de Windows Update. Les « heures d'activité » vont de 8 h à 17 h par défaut, 18 heures au plus (S4) : les régler par exemple de 16 h à 10 h. Passé une échéance, Windows redémarre quand même (S4).

**`powercfg /change standby-timeout-ac 0`** règle le délai sur secteur, en minutes (S3) ; 0 veut dire « jamais » (de mémoire). Ce réglage **reste** après la campagne : à éviter.

**Statut : vérifié** (documentation), sauf mention.

## RC6. Lancer la campagne
**Réglages par défaut d'une tâche planifiée**

| Réglage | Par défaut | Remède |
|---|---|---|
| Priorité | **7** : processeur sous la normale, disque et mémoire « bas » (S2) | `-Priority 4` |
| Durée maximale | 72 heures (S1) | `-ExecutionTimeLimit` |
| Démarrage sur batterie | refusé (S2) | `-AllowStartIfOnBatteries` |
| Passage sur batterie | la page se contredit (S2) | `-DontStopIfGoingOnBatteries` |
| Réveil du PC | non (de mémoire) | `-WakeToRun` |

- **4, et non 5 ou 6**, dont la priorité en mémoire est réduite (S2).
- Un programme lancé par un processus de priorité basse **en hérite** (S2) : compilation et mesures seraient touchées.
- `schtasks` ne règle pas la priorité, sauf par un fichier XML. `Register-ScheduledTask` le peut (S5).

**Droits.** Un compte ordinaire peut créer une tâche pour lui-même, sans mot de passe, si elle tourne en session ouverte ou en mode S4U (S2).

**« Même si l'utilisateur n'est pas connecté »** : Windows garde le mot de passe, ou bien la tâche est en S4U (`/np`), sans réseau ni fichiers chiffrés. Il faut alors le droit d'ouvrir une session « en tant que tâche », que les administrateurs ont d'office (S2). Inutile ici.

**Recommandation : à la main, le soir**, dans une fenêtre PowerShell laissée ouverte, session verrouillée si on veut (elle continue de tourner, de mémoire). La priorité est normale, et une erreur de départ se voit tout de suite. Une tâche planifiée pourra venir plus tard sans changer le script.

**Statut : vérifié** pour les valeurs ; **à vérifier** pour la création sans droits sur le PC d'Alexandre.

## RC7. Mesurer un temps réel
**Horloge : `time.perf_counter()`** (S6)

| | Windows | Linux |
|---|---|---|
| Source | `QueryPerformanceCounter` | `CLOCK_MONOTONIC` |
| Pas | 100 ns à la fréquence courante de 10 MHz | 1 ns (de mémoire) |
| Temps de veille | **compté** (S2) | non compté |

`time.get_clock_info("perf_counter")` donne la source et le pas réels.

**Temps processeur d'un programme lancé, sous Windows** : pas de fonction toute faite. `resource` n'existe que sous Unix, et `os.times()` rend 0 pour les programmes lancés (S6). **Possible par `ctypes`** : `GetProcessTimes` additionne tous les threads (S1), mais il lui faut `Popen._handle`, un attribut privé (S6). Facultatif : temps processeur ÷ temps réel donne le nombre moyen de cœurs occupés.

**Sources de bruit** : turbo et fréquence variable, passage d'un cœur à l'autre, SMT, caches partagés, autres programmes (S7). Defender analyse un programme non signé à son lancement (S9) : ne pas compter le premier. Exclure un dossier de Defender réduit la protection : déconseillé.

**Quelle valeur garder ?**
- **Minimum** : `timeit` (S6) et S8 le recommandent pour la même raison, les perturbations ne font qu'ajouter du temps. S8 observe aussi des mesures groupées autour de deux valeurs, entre lesquelles moyenne et médiane sautent.
- **Désaccord** : Chromium compare des médianes (S11). Garder les deux.
- **Répétitions** : au moins 9 pour le test statistique de Google Benchmark (S7).
- **Alterner les benchmarks** réduit la variation d'une exécution à l'autre d'environ 40 % en moyenne (S7).

**Méthode proposée** (choix du chercheur) : attendre deux minutes après la compilation, un lancement non compté, puis dix tours de tous les benchmarks. Garder les dix valeurs, le minimum et la médiane. Médiane supérieure de plus de 5 % au minimum : mesure « agitée ».

**Problème propre au projet**
- Les benchmarks ont un nombre fixe d'itérations, choisi pour compter des instructions. 100 000 tirages ne durent que quelques millisecondes (estimation) : le lancement du programme pèserait autant.
- Les bornes `CACHEGRIND_START…` et `STOP…` ne font rien sous Windows (`zone_mesuree.hpp`).
- Catch2 donne la durée de chaque cas (`--durations yes`, S21), mais préparation comprise.

**Statut : vérifié** (documentation, code), sauf estimations.

## RC8. Dire « ce benchmark a ralenti »

| Projet | Comparaison | Seuil |
|---|---|---|
| LNT (S10) | minimum du jour contre la plus proche des valeurs précédentes | ignore moins de 1 % ; Mann-Whitney dès 4 valeurs de chaque côté, puis 2,6 écarts-types |
| Chromium (S11) | médianes avant et après, 50 points, au moins 6 de chaque côté | 10 % **et** 2,5 écarts-types |
| rustc-perf (S12) | variation du jour contre les 30 précédentes | 3ᵉ quartile + 3 écarts interquartiles (le texte dit aussi 1,5 ; le code, 3) |
| MongoDB, avant (S13) | mesure précédente, semaine passée, **dernière version stable** | 10 % fixes : jusqu'à 99 % de fausses alertes |
| MongoDB, après (S13) | détection de rupture, 100 à 500 points | au moins 3 points ; alerte après 3 à 6 jours |

**Leçon** : une seule mesure contre un seuil fixe alerte trop souvent. Il faut plusieurs points après le changement, et un seuil qui suit le bruit de chaque benchmark.

**Règle proposée** (choix du chercheur, à régler par l'essai 2). Une valeur par nuit : le minimum. Une série par machine, compilateur et benchmark. **R** = médiane des 3 dernières nuits.
1. **Rupture** : **B** = médiane des 10 nuits d'avant, **E** = leur écart interquartile. « A ralenti » si R dépasse B de plus de 10 % **et** de plus de 3 × E.
2. **Dérive lente** : **F** = médiane des 10 premières nuits de la série. « A dérivé » si R dépasse F de plus de 10 %.
3. Moins de 13 nuits : « pas assez de nuits ».

- **Pourquoi deux références** : B avance avec les nuits. À + 1 % par nuit, R ne dépasse B que d'environ 7 %, et la rupture ne dit jamais rien (calcul). F ne bouge pas.
- F se refait **à la main**, quand une hausse est acceptée ou en fin de palier, avec date et raison dans l'historique.
- Compter les nuits **mesurées** : une campagne par semaine convient.
- Le verdict **informe**, il ne fait pas échouer la campagne.
- **Pour confirmer une alerte** : mesurer la même nuit l'ancien exécutable et le nouveau, comme [[ADR-0047 Coût des benchmarks comparé au commit de la porte]]. Une mise à jour de Windows toucherait les deux.

**Statut : vérifié** pour les pratiques ; **à vérifier** pour la règle.

## RC9. Gain du parallélisme
**Définitions** (S14) : accélération S(n) = T(1) ÷ T(n), en temps réel ; efficacité = S(n) ÷ nombre de **cœurs**. T(1) est ici le même programme avec un thread.

**Ryzen 5 2600** (S15) : 6 cœurs, 12 threads, 3,4 à 3,9 GHz, deux groupes de 3 cœurs (CCX) avec 8 Mio de cache L3 chacun (TechPowerUp écrit 16, le total).
- **Entre les groupes**, l'échange est lent : 110 à 140 ns sur le 1600X, de même disposition. Inévitable à partir de 4 threads.
- **Turbo** : au pire 3,4 ÷ 3,9 = 0,87. Un programme parfait donnerait **5,2 à 6** avec 6 threads (calcul).
- **SMT** : AMD annonce souvent 30 à 50 % sur ses serveurs récents, et peu pour certains calculs (S16). Espérer **7 à 8 au mieux** avec 12 threads (estimation).
- **Part séquentielle** : 20 % de temps non parallélisable limite le gain à 3,0 pour 6 threads et 3,75 pour 12 (loi d'Amdahl). Le monde de particules a une telle part (index, transferts) : un gain modeste n'est pas un défaut.

**Mesure proposée** : 1, 2, 3, 6 et 12 threads en tours alternés, la même nuit, **un seul niveau à la fois** (`--threads-par-graine`). En comparaison, `--threads` avec 12 graines montre ce que la machine peut donner. Afficher S(n) et S(n) ÷ 6, sans verdict.

**Python** (S6) : `os.cpu_count()` donne les processeurs **logiques** (12), ou `None`. `os.process_cpu_count()`, qui tient compte de l'affinité, n'existe que depuis **3.13**. Le module `os` ne donne pas les cœurs physiques : écrire 6 dans la configuration.

**Statut : vérifié** pour les définitions et Python ; **partiellement vérifié** pour le processeur.

## RC10. Même résultat d'une machine à l'autre
**Fonctions mathématiques : non garanti.** Détail dans [[Précision de sin et cos]], section 3. En complément :
- **Windows** : au démarrage, la bibliothèque C choisit ses fonctions selon que le processeur a FMA3 ; les résultats peuvent différer (S17). `_set_FMA3_enable(0)` impose la version sans FMA3.
- **Linux** : même choix, encore en 2.42. La **version** compte aussi : la 2.41 a apporté une vingtaine de nouvelles fonctions en `float` (`tanf`, `acosf`, `log10f`…) (S18).
- Les deux ordinateurs ont FMA3 et AVX2 (2600 : S15 ; 4650U : de mémoire).

**Un hash de référence est donc lié** au compilateur et à ses options, à la **version** de la bibliothèque C et à la présence de FMA. « Windows » ou « Linux » ne suffit pas.

**Monde de particules : résultat identique attendu.**
- IEEE 754 impose l'arrondi correct de + − × ÷ et de la racine (S19) : **un seul résultat possible**. Les conversions aussi (de mémoire).
- En x86-64, ces calculs se font en SSE2, sans la précision étendue de l'ancien x87 (S19).
- `cmake/AlifeOptions.cmake` garde la suite d'opérations écrite : `-ffp-contract=off` et `-fno-fast-math`, ou `/fp:precise`. La page `/fp` se contredit sur la contraction, mais le `/arch` par défaut est SSE2, sans FMA (S17). Le projet ne fixe ni `-march` ni `/arch`.
- `sqrt` : exacte par spécification dans la glibc (S18). Microsoft ne le promet pas ; S20 l'a trouvée correcte partout, sur tous les `float` et par échantillon en `double`.

**Ce qui pourrait encore différer**, à relire dans le code : deux tirages aléatoires dans un même appel (ordre non fixé par le C++) ; une conversion hors bornes ; un NaN dans le hash ; `std::sort` avec des éléments égaux ; un calcul en `float` fait en `double` par le compilateur, ce que la page `/fp` permet mais que son exemple x64 ne montre pas.

**Statut : partiellement vérifié** (déduction appuyée sur les sources, à constater par l'essai 1).

## Points incertains et essais pour trancher
1. **Hash entre machines** : les 20 graines en CI Linux, en CI Windows et sur le portable. **À faire en premier.**
2. **Bruit du PC fixe** : une dizaine de campagnes sur le même commit. Toute alerte y est fausse ; ajuster les 10 % et les 3 × E.
3. **Veille** : délai réglé à 2 minutes, script lancé 10 minutes sur secteur ; chercher un trou dans le journal.
4. **Durée réelle des benchmarks** : `--durations yes` sous Windows, une minute.

## Conséquences pour T0.13
Sans modifier la fiche de tranche ; à reprendre par l'architecte.
- **Décision à prendre avant la porte** : faire chronométrer la zone par `zone_mesuree.hpp` (`std::chrono::steady_clock`, assez de passages pour durer une demi-seconde), ou se contenter en T0.13 des temps de `biome-headless`. Ces fichiers sont ensuite gelés.
- **Départ** : bloquer la veille (un échec donne un avertissement, pas un arrêt), et avertir si le script tourne en priorité basse.
- **Écrire l'historique et le rapport après chaque étape** : un redémarrage à 3 h ne doit pas tout perdre. Un délai maximal par programme, et une heure après laquelle rien ne démarre.
- **Historique** : une ligne par mesure (date, machine, commit, compilateur, version du système, benchmark, threads, dix valeurs). Ne jamais comparer deux machines. Les comptes de `mesurer_instructions.py` restent à part.
- **Hash de référence** : écrire en tête du fichier le système et sa version, le compilateur, la version de la bibliothèque C et la présence de FMA. Si Linux et Windows s'accordent, le constater sans l'exiger : [[ADR-0025 Déterminisme sur une même plateforme]] ne change pas, et le premier monde qui appellera `sin` ou `exp` perdra cette égalité.
