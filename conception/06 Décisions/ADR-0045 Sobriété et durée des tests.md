---
tags: [adr]
statut: proposée
date: 2026-12-23
---
# ADR-0045 Sobriété et durée des tests

Complète [[ADR-0010 Outillage de tests et format des scénarios]] et [[ADR-0026 Méthode révisée après audit]] (trois étages de tests). Issue de [[T0.17 - Durée des tests]].

> [!note] Statut
> Proposée le 2026-12-23 avec la spécification de T0.17 ; correspond aux questions Q1, Q2 et Q4 de la fiche.

## Contexte
Après T0.7, le projet compte 208 tests pour une seule brique, et Alexandre s'en est étonné. Mesure faite, le nombre n'est pas le problème : les 164 tests ordinaires de `core` prennent environ une seconde sous Linux. Les 33 tests des garde-fous prennent environ 90 % du temps, et la CI les rejoue dans cinq passages, alors que leur résultat ne dépend presque pas de la configuration. De plus, 164 tests n'ont aucune limite de temps : une boucle sans fin n'est arrêtée que par la limite du job, une heure.

Dix-sept autres briques suivront. Sans règle, la durée des tests et leur nombre croîtront avec elles.

Options envisagées : ne rien fixer et corriger au coup par coup ; faire échouer la CI quand une brique dépasse une durée mesurée ; fixer un repère de durée lu par un humain et une limite large vérifiée par la machine.

## Décision
La troisième option.
1. **Exigence selon l'enjeu.** Les fondations (`core`, `spatial`, `sched`) gardent des tests serrés : tout le reste repose sur elles.
2. **Sobriété ailleurs.** Une propriété générale passe avant une liste de cas ; les cas gardés sont les limites, les erreurs annoncées et les valeurs de référence. Un test qui ne détecte rien de plus qu'un autre n'est pas écrit.
3. **Budget de temps par brique : 10 secondes**, pour ses tests lancés un par un en Debug, hors essais de compilation. Le rédacteur de tests écrit la durée mesurée dans la section 2 de la fiche. Un dépassement est permis s'il est annoncé et accepté à la porte. **La CI ne juge jamais une durée mesurée** : une machine chargée la double, et le verdict changerait d'un passage à l'autre.
4. **Limite de temps par test : 60 secondes** pour les tests d'une brique. Elle arrête un test bloqué ; elle ne mesure pas la vitesse. Une brique qui a un test long légitime en demande une plus grande dans sa déclaration, 10 minutes au plus ; au-delà, le test relève de l'étage nocturne. La CI vérifie que chaque test a une limite.
5. **Un contrôle qui ne dépend pas de la configuration ne tourne qu'une fois par plateforme.** C'est le cas des garde-fous.

Les trois étages des tests de simulation ([[Stratégie de tests]]) ne changent pas.

## Conséquences
- (+) La durée des tests reste visible et discutée à la porte, brique par brique.
- (+) Un test bloqué échoue en une minute au lieu d'une heure.
- (+) Aucun test instable : la limite vaut environ 50 fois la durée du test le plus lent de `core`.
- (−) Le budget repose sur la lecture de la fiche, pas sur un contrôle automatique.
- (−) Un garde-fou qui n'échouerait que dans une configuration où il ne tourne plus ne serait pas vu ; l'examen module par module de la fiche T0.17 n'en trouve pas.
- Le chiffre de 10 secondes est un repère tiré de `core` (3,5 s pour 164 tests, sur 2 processeurs) ; à revoir à la première brique de modèle.

## Liens
[[T0.17 - Durée des tests]] · [[Stratégie de tests]] · [[ADR-0010 Outillage de tests et format des scénarios]] · [[ADR-0026 Méthode révisée après audit]] · [[ADR-0043 Fonctions mathématiques de Windows en Debug et en Release]] · [[CTest - parallélisme, délais et filtres]]
