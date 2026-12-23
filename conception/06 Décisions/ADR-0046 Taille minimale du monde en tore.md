---
tags: [adr]
statut: proposée
date: 2026-12-23
---
# ADR-0046 Taille minimale du monde en tore

Modifie la contrainte de taille d'[[ADR-0012 Topologie du monde]], reprise par [[ADR-0011 Taille du monde paramétrable et profils]]. Issue de la spécification de [[T0.8 - Index spatial et topologie]] (question Q3).

> [!note] Statut
> Proposée le 2026-12-23 avec la spécification de T0.8 ; à accepter ou à changer à la porte de la tranche.

## Contexte
ADR-0012 demande que le côté d'un monde en tore vaille au moins deux fois la plus grande portée de vision, pour qu'un animal ne puisse pas se voir lui-même ou voir deux fois la même chose. Deux défauts sont apparus en spécifiant l'index spatial :
1. **La contrainte est trop faible.** Un regard s'arrête au **bord** d'un disque, dont le centre peut donc être plus loin que la portée, d'un rayon de disque. Avec un côté de 20 m, une portée de 10 m et des disques de 1 m, 2,3 % des regards qui touchent un disque sont faux : l'index vise la mauvaise image du disque ([[Recherche de voisins dans le plan et tore]], section 5, essai B11).
2. **Rien ne dit quand elle est vérifiée.** Le plus grand rayon n'est connu qu'une fois le monde peuplé, et il change quand une plante pousse.

Options envisagées pour le second point : (A) annoncer la plus grande portée et le plus grand rayon avant la simulation, et tout vérifier au démarrage ; (B) mesurer le plus grand rayon à chaque reconstruction de l'index, sans rien annoncer. Avec B, une simulation peut s'arrêter au bout de plusieurs heures parce qu'un arbre a dépassé une taille.

## Décision
Option A.
1. En tore, le plus petit côté du monde dépasse **strictement 2 × (plus grande portée + plus grand rayon)**. Portée : celle des regards et des cônes. Rayon : celui de tout disque présent dans l'index. Avec des murs, aucune contrainte.
2. Ces deux limites sont **annoncées à la création de l'index**. Un monde trop petit est refusé à ce moment, avec un message qui donne le côté, le minimum et les deux limites.
3. Ensuite, un disque ou un regard qui dépasse la limite annoncée est une erreur, qui arrête le calcul. La brique qui fait varier un rayon ou une portée (croissance, génétique) les plafonne donc.
4. Les recherches de voisins autour d'un point (disque, k plus proches) restent justes sans cette contrainte : elles ne regardent que la distance.
5. L'odorat passe par les champs, pas par l'index : la contrainte d'ADR-0012 sur sa portée reste telle quelle.

## Conséquences
- (+) Aucun regard faux ; une erreur de réglage se voit au démarrage.
- (+) Profil `mini` (30 m) : portée et rayon cumulés restent sous 15 m, ce qui laisse la place aux portées envisagées.
- (−) Chaque scénario doit annoncer deux nombres de plus, ou les tirer des plafonds de ses espèces (T0.12 et palier 1).
- (−) Un plafond de croissance trop généreux oblige à agrandir le monde, même si aucun arbre ne l'atteint.

## Liens
[[ADR-0012 Topologie du monde]] · [[ADR-0011 Taille du monde paramétrable et profils]] · [[Recherche de voisins dans le plan et tore]] · [[T0.8 - Index spatial et topologie]]
