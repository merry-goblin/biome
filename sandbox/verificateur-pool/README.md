# Vérificateur exhaustif du pool de threads

Exécute le **vrai** `libs/sched/src/pool.cpp` avec des verrous, des conditions et des threads simulés, et essaie **tous les ordres possibles** entre les threads, en petit (2 ou 3 threads, une à trois boucles). Il signale : blocage, course sur une donnée partagée, accès à un objet détruit, lot manquant ou fait deux fois, mauvaise erreur rendue, thread oublié.

Écrit par le relecteur de T0.9 et gardé par décision d'Alexandre (2026-12-24). Outil d'exploration : ni testé par la CI, ni soumis au formatage. Contexte : `conception/07 Tranches/T0.9 - Horloges, phases, parallélisme.md`, section 4 (« Pool, exhaustivement »).

## Quand s'en servir
**Avant et après toute modification de `libs/sched/src/pool.cpp` ou `pool.hpp`**, en plus des tests de `sched` et du preset `tsan`. Les tests ne voient que les ordres que la machine produit ; ThreadSanitizer aussi.

## Mode d'emploi
Linux, processeur x86-64 (la bascule entre threads simulés est écrite en assembleur), `clang++` ou `CXX`. Depuis n'importe quel dossier :

| Commande | Effet |
|---|---|
| `sandbox/verificateur-pool/lancer.sh` | les 35 scénarios, environ 1 min 30 |
| `sandbox/verificateur-pool/lancer.sh "2 fils"` | les seuls scénarios dont le nom contient ce texte |
| `sandbox/verificateur-pool/lancer.sh --defaut` | un défaut est introduit dans la copie : doit finir par `ECHEC : INTERBLOCAGE`, code 1 |
| `TRACE=1 sandbox/verificateur-pool/lancer.sh …` | en cas d'échec, les 60 dernières étapes |

- **Réussite** : une ligne `EXHAUSTIF` par scénario, code 0. `INCOMPLET` : limite d'états atteinte, rien n'est prouvé.
- **Échec** : une ligne `ECHEC : <raison>`, code 1 ; un accès à un objet détruit peut aussi arrêter le programme (code 139).
- **`ERREUR : …`, code 2** : le pool a changé de forme (membre renommé, nouvelle primitive). Le script remplace les types par des expressions régulières et compte ses remplacements ; il faut l'adapter, et ajouter la primitive à `model.hpp` si besoin.

La copie transformée et le programme vont dans `build/verificateur-pool/` ; le dépôt n'est pas modifié.

## Fichiers
- `lancer.sh` : transforme le pool, contrôle la transformation, compile, lance.
- `model.hpp` : primitives simulées et parcours des ordres.
- `scenarios.cpp` : les scénarios et leurs vérifications.
- `abstract.cpp` : second modèle, indépendant du code, qui va jusqu'à 3 ouvriers et 3 boucles. Exemple, depuis ce dossier, pour 3 boucles de 4, 2 et 4 lots : `clang++ -std=c++20 -O2 -DWORKER_COUNT=3 -DLOOP_COUNT=3 -DSPURIOUS=1 abstract.cpp -o /tmp/abstract && /tmp/abstract 4 2 4`.

## Limites
- Mémoire supposée séquentielle : les effets d'un processeur à mémoire faiblement ordonnée ne sont pas vus. Aucune donnée du pool n'est partagée sans verrou ni atomique ordinaire.
- Un état déjà vu est reconnu à la valeur de ses variables surveillées. Une nouvelle variable partagée qui ne serait pas surveillée fausserait le parcours.
- Il ne remplace pas les tests : il ne dit rien de la vitesse, ni de plus de 3 threads.
