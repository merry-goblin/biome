---
tags: [adr]
statut: acceptée
date: 2026-12-28
---
# ADR-0053 Synthèses techniques et repères dans le code

Modifie [[ADR-0026 Méthode révisée après audit]] : la phrase « Alexandre n'a jamais à lire de C++ » ne veut plus dire « ne rien lui montrer de technique ». Issue d'une remarque d'Alexandre à la fin du palier 0.

> [!note] Statut
> Acceptée par Alexandre le 2026-12-28 : « Ce niveau me convient pour la description technique de la branche, j'aimerais un petit peu plus d'informations sur le code », puis « Je suis tes recommandations ». L'exemple qu'il a jugé est repris dans [[world]], « Comment marche le monde de particules ».

## Contexte
Les synthèses disaient ce que fait une tranche, pas comment. Exemple d'Alexandre : le monde de particules. « Des particules errent au hasard ; deux particules proches s'échangent un peu d'énergie » ne dit ni comment elles bougent, ni ce qu'elles échangent, ni pourquoi on vérifie que l'énergie totale ne change pas. Il s'est demandé si les agents comblaient les vides.

Ils ne les comblent pas en codant : la section 1 de la fiche contient toutes les formules. Mais elle lui était annoncée « lecture facultative », et rien ne lui disait ce que l'architecte avait choisi seul : vitesses, distances, fréquences. Il validait donc sans le savoir des choix qu'on ne lui montrait pas.

Alexandre est développeur. Il veut une description courte mais suffisante, et savoir quoi aller voir, et où, dans le code.

Options : (A) une rubrique de plus dans la synthèse ; (B) lui demander de lire la section 1, trop longue (plus de 250 lignes pour T0.11) ; (C) ne rien changer.

## Décision
Option A. La synthèse contient une rubrique **« Comment ça marche »**, dès que la tranche ajoute ou change un comportement simulé ou un algorithme. Sinon : « sans objet ».

1. **Contenu**, dans cet ordre :
   - **Pourquoi** : à quoi cela sert dans le projet, et ce qui irait mal sans cela ;
   - **Données et départ** : ce qui existe, avec les quantités et les unités ;
   - **Règles** : formules, valeurs, fréquence, et un exemple chiffré qu'on peut refaire à la main ;
   - **Contrôle** : ce qu'on vérifie, et **ce que cela ne prouve pas** ;
   - **Choix faits sans te demander** : chaque règle ou valeur que la note du palier ne fixait pas, avec sa raison. Alexandre peut les contester avant la porte ;
   - **Dans le code** : la chaîne d'appels, les structures de données, ce qui tourne en parallèle, un tableau « quoi, fichier, fonction », et les tests correspondants.
2. **Longueur** : la synthèse garde une page ; cette rubrique s'y ajoute, une page au plus. Les cas limites et les contrats restent en section 1.
3. **Qui l'écrit** : l'architecte, avant la porte, avec les en-têtes publics et les fichiers prévus. L'implémenteur donne en section 3 les fichiers et fonctions réels (« Où regarder dans le code »). Le relecteur vérifie que les deux disent ce que fait le code. À la clôture, le greffier reporte la description à jour dans la note de la brique ou du modèle.
4. **Lire le code reste facultatif.** Une porte ne demande jamais de lire du C++ pour décider, et rien de ce qu'Alexandre doit valider ne se trouve seulement dans le code.
5. **Rattrapage** : le monde de particules est décrit dans [[world]]. Les autres briques le seront quand une tranche les rouvrira.

## Conséquences
- (+) Alexandre valide des formules et des valeurs, pas une image. Au palier 1, la croissance d'une plante sera faite de formules : ce sont elles, la décision.
- (+) Un choix fait par un agent se voit avant la porte.
- (+) Écrire l'exemple chiffré est un contrôle de plus de la spécification.
- (−) Une page de plus à lire par tranche, sur un temps compté.
- (−) La description peut vieillir : le relecteur la vérifie à chaque tranche, et la note de brique est la seule version tenue à jour.

## Liens
[[Méthode de développement]], [[Agents et orchestration]], [[ADR-0054 Noms en anglais dans le code]], `_gabarits/Gabarit tranche.md`.
