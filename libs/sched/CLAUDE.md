# sched — instructions pour Claude

**Couche 0.** Ordonnanceur : horloges de périodes différentes, ordre fixe à instant égal, boucles parallèles par lots de taille fixe.

## Contrat
- Note de conception : `conception/02 Architecture/Briques/sched.md`
- Spécification détaillée : `conception/05 Paliers/Palier 0 - Fondations.md`, tranche T0.9 ; fiche `conception/07 Tranches/T0.9 - Horloges, phases, parallélisme.md` ; `conception/06 Décisions/ADR-0048 Ordre des systèmes et lots de taille fixe.md`
- Interface publique : `include/alife/sched/` : `lots.hpp` (`Lot`, `Decoupage`), `systeme.hpp` (`Contexte`, `Systeme`), `ordonnanceur.hpp` (`Inscription`, `Ordonnanceur`)

## Dépendances autorisées
`core`. Aucune hors bibliothèque standard (threads compris).

## Invariants
- Résultat identique au bit près avec 1, 2, 8 et 16 threads : mêmes lots, mêmes erreurs, même état après une erreur. Aucun raccourci quand il n'y a qu'un thread.
- Chaque système est appelé une fois à chaque multiple de sa période, dans l'ordre : priorité, puis inscription.
- Le temps ne recule jamais. Tout l'état de l'ordonnanceur est un instant, `maintenant()`.
- Un résultat partiel appartient à un lot, jamais à un thread ; il est rangé au numéro du lot.

## Commandes de la brique
- Tests : `ctest --preset debug -R "^sched:"`
- **Toujours aussi** sous ThreadSanitizer : preset `tsan` (avec 8 et 16 threads : certaines courses ne se voient pas à 2)
- Benchmarks (à un seul thread ; Linux) : `cmake --preset bench && cmake --build --preset bench`, puis `build/bench/libs/sched/alife_sched_bench` ; en nombre d'instructions : `python tools/mesurer_instructions.py mesurer --build build/bench --sortie <fichier>`

## Pièges connus
- Interdits : `std::counting_semaphore` et `std::binary_semaphore` (blocage définitif avec libstdc++), `std::atomic_thread_fence` (non vue par ThreadSanitizer), l'attente active, `thread_local`, un pool statique. Détail : `conception/08 Références/Threads standard et ThreadSanitizer.md`.
- Une condition par thread qui dort, jamais une condition commune à plusieurs ouvriers : `notify_one` peut alors perdre un réveil (défaut de la glibc, rapport 25847 ; pas corrigé dans Ubuntu 24.04 en décembre 2026). Un dormeur lent croit avoir pris un signal, le « rend », et fausse les comptes. Le rapport n'a pas été lu : la date d'origine (2.27) vient du suivi de Red Hat ; qu'un seul dormeur suffise est une déduction du mécanisme. Détail : la fiche « Threads standard et ThreadSanitizer », section 1.
- Les tests ne voient pas tout (fiche T0.9, section 4, R8) : un ouvrier qui ne ferait qu'un lot par boucle passe. Les trous R4 à R7 et R11 sont comblés depuis T0.10 (C12 à C15). Avant et après toute retouche de `src/pool.cpp`, lancer aussi `sandbox/verificateur-pool/lancer.sh` (Linux), qui essaie tous les ordres entre 2 ou 3 threads ; mode d'emploi dans son `README.md`.
- Les lots lisent sans verrou l'état du pool, du contexte et de l'ordonnanceur : ne l'écrire que dans le thread de l'appelant, hors de toute boucle (raisonnement en tête de `src/pool.hpp`).
- Exception dans un lot : la ranger, **quitter le `catch`**, puis prendre le verrou ; sinon ThreadSanitizer signale une fausse course.
- ThreadSanitizer ne prouve pas le déterminisme : une somme faite sous verrou, dans l'ordre d'arrivée, est fausse et ne donne aucun signalement. Seul le hash la voit.
- `std::invalid_argument` et `std::out_of_range` dérivent de `std::logic_error` : un test compare le type exact.
- Pas d'assertion Catch2 ou RapidCheck dans un lot : ranger un résultat, vérifier après la boucle.
- MSVC : `alignas` qui ajoute du remplissage est une erreur (C4324) ; pas de paramètre du même nom qu'une fonction membre (C4458).
