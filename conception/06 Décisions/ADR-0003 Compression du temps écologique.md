---
tags: [adr]
statut: acceptée
date: 2026-12-08
---
# ADR-0003 Compression du temps écologique

## Contexte
Un cerveau neurophysiologique impose un pas d'environ 1 ms, qu'on ne peut pas accélérer. L'écologie, elle, se joue sur des jours et des saisons.

## Décision
Deux temps : neuronal (vécu par les animaux) et écologique (plantes, climat, physiologie lente). Ils sont liés par un facteur de compression K paramétrable pour le jour, et par un facteur annuel f_an pour l'année ([[ADR-0019 Calendrier compressé]], [[ADR-0029 Échelle du temps et des processus]]). Chaque système a sa propre horloge.

## Conséquences
- (+) Le projet devient faisable : une journée dure quelques minutes de temps neuronal.
- (−) Abstraction assumée : un animal vit une journée en quelques minutes. Il faut calibrer K pour que l'apprentissage ait le temps de se produire au cours d'une vie.
- L'accélération consiste à exécuter plus vite que l'horloge murale, pas à changer les modèles.

Voir [[Horloges et ordonnancement]]. Valeurs du calendrier : [[ADR-0019 Calendrier compressé]].
