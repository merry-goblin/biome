---
tags: [adr]
statut: acceptée
date: 2026-12-24
---
# ADR-0049 Format des mesures et des sorties

Précise [[metrics]]. Issue de la spécification de [[T0.10 - Séries, événements, export]] (questions Q1 à Q4).

> [!note] Statut
> Acceptée par Alexandre le 2026-12-24, à la porte de T0.10 (questions Q1 à Q4 de la fiche).

> [!note] Précisée par ADR-0054
> [[ADR-0054 Noms en anglais dans le code]] (2026-12-28) : les noms des colonnes, des séries et des événements passent en anglais avec T0.18. La forme des fichiers ne change pas.

## Contexte
Chaque exécution laisse des fichiers dans `runs/<scénario>/<graine>/`. Des scripts d'analyse, le visualiseur et les rapports de campagne vont s'appuyer sur leur forme : la changer plus tard casserait tout cela. Elle doit donc être fixée une fois.

Deux contraintes. Le même scénario, lancé deux fois, donne les mêmes octets (T0.12). Une simulation peut durer un siècle sans que la mémoire déborde.

Options pour le texte : CSV à virgules et points décimaux, lu par tous les outils d'analyse ; CSV à points-virgules et virgules décimales, qu'un Excel français ouvre par double-clic ; format binaire. Options pour la durée : fenêtres fixes, dont le nombre croît avec la durée ; fenêtres qui fusionnent deux à deux, en nombre borné ; archives tournantes à la RRDtool, qui perdent le début.

## Décision
1. **Texte.** CSV à virgules et points décimaux, ASCII, fins de ligne LF sur tous les systèmes, noms de colonnes en première ligne, ni guillemets ni commentaires.
2. **Un fichier par série et par type d'événement**, `serie_<nom>.csv` et `evenements_<nom>.csv`. Un nom s'écrit en minuscules sans accent, chiffres et `_`, 64 caractères au plus. Le préfixe écarte les noms que Windows réserve (`con`, `nul`).
3. **Schéma à côté**, dans `schema.csv` : une ligne par colonne des autres fichiers, avec son type, son unité et sa description. Il apparaît en dernier : sa présence dit que l'export est complet.
4. **Nombres.** Le texte le plus court qui se relit au bit près ; `nan`, `inf`, `-inf`. Le temps est un entier de microsecondes. Une valeur absente n'est pas écrite.
5. **Séries bornées.** Une série tient en C fenêtres au plus (4 096 par défaut), de durée période × 2ᵏ, k le plus petit possible, alignées sur les multiples de leur durée. Une fenêtre garde le nombre de mesures, la somme, le minimum et le maximum ; la moyenne se calcule à l'écriture.
6. **Événements non bornés.** Aucun n'est jeté : un compte de morts ou une généalogie n'admet pas de trou.
7. **Jamais d'écrasement.** L'export refuse un dossier qui contient déjà quelque chose.

## Conséquences
- (+) Lisible par les outils d'analyse et par LibreOffice sans réglage, et par Excel avec son menu *Données*.
- (+) « À tout instant » se juge exactement sur les fenêtres, puisque leurs minimums et maximums sont exacts.
- (+) Deux courbes de durées différentes se ramènent à la même grille : une fenêtre large est la réunion de fenêtres étroites.
- (−) Un double-clic dans un Excel français met tout dans une colonne.
- (−) Un CSV séparé de son dossier perd ses unités.
- (−) La finesse d'une courbe dépend de la durée : au-delà de C mesures, une valeur isolée ne se retrouve plus que comme minimum ou maximum de sa fenêtre.
- (−) La mémoire des événements croît : 48 Mo pour un million d'événements à quatre champs. À revoir au palier 1, avec de vrais comptes ; la suite probable est une écriture au fil de l'eau, pas une limite.
- Un format binaire pourra s'ajouter ; il ne remplacera pas celui-ci.

> [!note] Précision du 2026-12-25 (revue de T0.10, R10)
> La décision ne change pas. Point 4 : « le texte le plus court » veut dire le moins de **chiffres** ; 1234567 s'écrit `1.234567e+06`. « Conséquences » : 48 Mo par million d'événements est le **contenu**. La mémoire réservée va jusqu'au double, et 2,3 fois au pic d'un agrandissement (1,1 million d'événements : 53 Mo annoncés, 100 réservés, 117 au pic). À retenir pour la borne du palier 1.

## Liens
[[T0.10 - Séries, événements, export]] · [[metrics]] · [[CSV et nombres en texte]] · [[Écrire des fichiers avec la bibliothèque standard]] · [[ADR-0015 Précision numérique mixte]] · [[ADR-0025 Déterminisme sur une même plateforme]] · [[ADR-0048 Ordre des systèmes et lots de taille fixe]]
