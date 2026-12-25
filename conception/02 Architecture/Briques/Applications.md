---
tags: [brique, application]
couche: 4
statut: à spécifier
---
# Applications

## app-headless (palier 0)
Spécification détaillée : tranche T0.12 de [[Palier 0 - Fondations]].
- Exécutable en ligne de commande, sans interface graphique.
- Lance un scénario sur une liste de graines aléatoires, en parallèle.
- Produit les métriques et un **verdict** pour chaque critère d'acceptation.
- C'est l'outil des tests de scénario et des expériences.

## app-viewer (palier 1)
- SDL3 avec son **API GPU** (capable de rendu 3D au palier 10) + Dear ImGui + ImPlot.
- Rendu 2D du monde, contrôle du temps (pause, pas à pas, accéléré, vitesse maximale).
- Inspecteurs : plante (budget, allocation), animal (métabolisme, sens, **cerveau en direct**).
- Courbes de populations et de bilans ; couleur par espèce détectée ([[ADR-0032 Espèces fondatrices et pollinisation]]).
- Rendu du vent : végétation qui ondule, particules de pollen et de graines, fumée ; purement visuel ([[ADR-0039 Vent]]).
- Outils « démiurge » (modifier l'environnement, ajouter ou retirer des organismes, bifurquer). Ils passent **uniquement** par [[command]] (`Simulation`), qui ne donne le monde qu'en lecture.
- Journal des commandes écrit dans un fichier ([[ADR-0050 Commandes datées, journal et rejeu]], point 4) ; un refus s'affiche à l'utilisateur.

## app-neurolab (palier 5)
- Bac à sable pour [[neuro]] seul : un neurone ou un petit circuit.
- Protocoles de stimulation (créneaux de courant, appariements pré/post, trains à haute fréquence).
- Tracés : potentiel de membrane, calcium, vésicules, poids, neuromodulateurs.
- Sert à mettre au point les modèles **avant** de les brancher sur un animal.
