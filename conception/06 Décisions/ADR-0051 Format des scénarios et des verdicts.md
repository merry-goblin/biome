---
tags: [adr]
statut: acceptée
date: 2026-12-25
---
# ADR-0051 Format des scénarios et des verdicts

Précise [[ADR-0010 Outillage de tests et format des scénarios]] (qui choisit TOML) et prolonge [[ADR-0049 Format des mesures et des sorties]] et [[ADR-0050 Commandes datées, journal et rejeu]]. Issue de la spécification de [[T0.12 - Scénarios et app-headless]] (questions Q1 à Q4).

> [!note] Statut
> Acceptée par Alexandre le 2026-12-25, à la porte de T0.12 (questions Q1 à Q4 de la fiche).

> [!note] Précisée par ADR-0054
> [[ADR-0054 Noms en anglais dans le code]] (2026-12-28) : les clés des scénarios et de `verdict.toml`, et les options de `biome-headless`, passent en anglais avec T0.18. La forme des fichiers ne change pas.

## Contexte
Un scénario dit d'où part un monde, ce qui lui arrive, et ce qu'on exige de lui. Ces fichiers et les verdicts qui en sortent dureront autant que le projet : ils sont les critères d'acceptation des paliers. Le format doit donc servir un monde de billes qui vit cinq secondes, puis des forêts qui vivent un siècle, sans que les anciens fichiers cessent d'être lus.

Le danger principal est le faux succès : une clé mal écrite et ignorée, un critère qui ne juge rien, un événement qui n'a pas eu lieu.

## Décision
1. **Rien n'est ignoré.** Une clé inconnue, un type ou une valeur hors bornes, `nan`, `inf` : le scénario est refusé avant tout calcul, avec toutes ses fautes et leurs lignes. Le format, clé par clé, est écrit dans `scenarios/README.md`.
2. **L'unité est dans le nom de la clé** (`duree_s`, `taille_m`). Une nouvelle unité est une nouvelle clé : `duree_jours`, `jour` et `au_jour` s'ajouteront quand un monde lira le calendrier, sans changer `duree_s`, `date_s` et `au_s`. Les secondes sont celles du monde (temps neuronal), à la microseconde.
3. **`monde.type` dit quel monde.** Il décide des clés de `monde`, `population_initiale` et `evenements` ; `scenario`, `criteres` et les dates sont communs à tous.
4. **Un critère** porte sur une série de [[metrics]] : une condition (`au_moins`, `au_plus`, `constant_a`, bornes comprises), à une date ou à tout instant, et une proportion de graines. Une grandeur composée se calcule dans la brique qui la produit, jamais dans le scénario. Un NaN, une absence de mesure ou un événement refusé par le monde font échouer.
5. **L'état final est mesuré**, et le hash rendu est celui de cet état.
6. **Graines** : entiers de 0 à 2⁶³ − 1, en liste ou dans un jeu nommé, `graines/<nom>.toml`. Un hash s'écrit en texte hexadécimal : il occupe 64 bits, un entier TOML n'en offre que 63.
7. **Un résultat est un dossier par scénario**, `<sortie>/<nom>/` : `verdict.toml` pour les programmes, `rapport.md` pour les humains, un dossier de CSV par graine. Il apparaît d'un coup, complet ; il n'est remplacé que sur demande, et seulement s'il ne contient rien d'étranger. Seul le rapport porte une date réelle : tout le reste est identique, octet pour octet, d'une exécution à l'autre.
8. **Codes de sortie** : 0 réussi, 1 échoué, 2 demande refusée, 4 erreur en cours de route.
9. **Une brique `scenario`** (couche 3) lit, simule et juge ; l'application ne fait que lancer les graines et écrire les fichiers. toml++ y reste enfermée.

## Conséquences
- (+) Un scénario accepté est exécutable, et son échec veut dire quelque chose.
- (+) Un scénario devient un test de CI par son seul code de sortie.
- (+) Un nouveau monde ajoute ses clés sans toucher aux scénarios existants.
- (−) Un programme ancien refuse un scénario plus récent. Accepté : les deux sont dans le même dépôt.
- (−) Après un arrêt brutal, un dossier provisoire est à supprimer à la main.
- (−) Les conditions sont peu nombreuses : `equilibre_avant` et les autres viendront avec leur premier besoin, et leur définition.
- (−) La moitié des graines possibles (2⁶³ et au-delà) ne peut pas s'écrire. Sans conséquence.

## Liens
[[T0.12 - Scénarios et app-headless]] · [[Stratégie de tests]] · [[Applications]] · [[command]] · [[metrics]] · [[TOML - lire un fichier avec tomlplusplus]] · [[Programme en ligne de commande sous Linux et Windows]] · [[ADR-0007 Déterminisme et reproductibilité]] · [[ADR-0011 Taille du monde paramétrable et profils]] · [[ADR-0019 Calendrier compressé]] · [[ADR-0025 Déterminisme sur une même plateforme]] · [[ADR-0026 Méthode révisée après audit]]
