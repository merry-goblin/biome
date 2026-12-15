// SPDX-License-Identifier: MIT
#include "alife/core/quantite.hpp"

// Unité de compilation de l'en-tête quantite.hpp, dont tout le code est en ligne (T0.4). Elle
// vérifie que l'en-tête se compile seul et le soumet à l'analyse statique de la CI
// (tools/verifier_style.py tidy n'analyse que les .cpp de src/). L'implémenteur peut y ajouter
// des instanciations explicites pour float et double, qui exposent les corps des fonctions aux
// avertissements et à l'analyse statique.
