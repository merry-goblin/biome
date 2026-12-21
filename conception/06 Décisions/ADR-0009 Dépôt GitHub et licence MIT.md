---
tags: [adr]
statut: acceptée
date: 2026-12-09
---
# ADR-0009 Dépôt GitHub et licence MIT

> [!note] Complétée depuis
> Par [[ADR-0026 Méthode révisée après audit]] (une PR par tranche, protection de `main`) et par [[ADR-0044 Changements de documentation hors tranche]] (documentation hors tranche, départ de `main` récupéré sur GitHub).

## Contexte
Il faut un hébergement, une CI et une licence.

## Décision
- Dépôt sur **GitHub**, CI avec **GitHub Actions** (Linux/Clang avec sanitizers, Windows/MSVC).
- Projet **open source sous licence MIT**.
- Dépôt : `merry-goblin/biome` ; copie locale dans `artificial-life/biome`. La conception (ce vault) est dans `biome/conception/`.
- Commits faits au nom d'Alexandre avec son adresse `noreply` de GitHub (merry-goblin@users.noreply.github.com), et une mention de co-auteur Claude.
- Répartition : **Alexandre fait les `push`** et fusionne les PR dans GitHub. Claude crée les branches et committe en local ([[ADR-0026 Méthode révisée après audit]]).

## Conséquences
- (+) CI gratuite pour un dépôt public, visibilité, contributions possibles.
- (+) Garde-fou humain : rien ne part sur GitHub sans Alexandre.
- (−) Tout ce qui est versionné est public : aucun secret dans le dépôt, et le vault de conception devient public lui aussi.
- Les commits produits par les agents portent une mention de co-auteur.
