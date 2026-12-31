---
tags: [adr]
statut: acceptée
date: 2026-12-31
---
# ADR-0059 Pouvoirs de décision, phases et conversation par défaut

Complète [[ADR-0044 Changements de documentation hors tranche]] et modifie le § 6 de [[ADR-0026 Méthode révisée après audit]]. Issue de [[Audit 2026-12-21 - clarté du vault]] (constats C9, C10 et C11).

> [!note] Décidée par Alexandre le 2026-12-31
> Quatre questions fermées, l'option recommandée choisie à chacune.

## Contexte
Aucune règle ne disait qui déclare un palier terminé, ni ce qu'on fait quand une spécification validée change sans toucher de test. Le passage à la phase C demandait des tranches « sans retouche significative », ce qui ne se vérifie pas, et aucun retour en arrière n'était prévu. ADR-0026 réservait la conversation à la conception et au rodage du palier 0 et confiait la production des tranches à Claude Code ; en pratique, toutes les tranches ont été produites en conversation.

## Décision
1. **Fin d'un palier.** À partir du palier 1, un palier est terminé quand Alexandre le déclare, après avoir reçu le rapport de campagne du palier et, s'il y en a une, rempli sa fiche d'observation. La déclaration est consignée au journal et dans la note du palier.
2. **Spécification validée qui change sans toucher de test.** Une **précision** ne change aucune règle, valeur ni critère validés : elle est notée dans la fiche, avec les écarts, et Alexandre la voit à la fusion. **Tout autre changement** arrête le travail jusqu'à sa réponse. En cas de doute, demander. Un changement qui touche un test suit la procédure existante ([[ADR-0041 Périmètre gelé et exceptions déclarées à la porte]], [[ADR-0042 Garde-fous et procédure après T0.3]]).
3. **Phases.** Le critère de passage à la phase C sera fixé par Alexandre quand deux briques indépendantes seront à produire en même temps. Le retour en phase A se fait à tout moment, sur sa seule demande.
4. **Mode d'exécution.** La conversation reliée au PC est le mode par défaut de production des tranches. Claude Code, sur le PC fixe, sert quand Alexandre le choisit, par exemple pour avoir des blocages réels. Le dépôt par Alexandre des fichiers de `.claude/` et `.github/` vaut dans les deux modes.

Options écartées : un palier terminé par la seule fusion de sa dernière PR ; un arrêt à toute modification d'une spécification, même de forme ; un critère de phase C fixé dès maintenant ; Claude Code comme mode normal dès que le PC fixe est équipé.

## Conséquences
- (+) La règle écrite correspond à la pratique, et les pouvoirs de décision sont nommés ([[Méthode de développement]], « Qui propose, qui décide »).
- (−) En conversation, les blocages et les listes d'outils des agents ne s'appliquent pas : il reste la consigne, la CI et la revue.
- (−) La limite entre précision et changement se juge ; le doute revient à Alexandre.

## Liens
[[ADR-0026 Méthode révisée après audit]] · [[ADR-0044 Changements de documentation hors tranche]] · [[Méthode de développement]] · [[Agents et orchestration]]
