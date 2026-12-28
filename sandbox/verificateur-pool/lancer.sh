#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
#
# Vérifie le vrai libs/sched/src/pool.cpp dans tous ses entrelacements. Mode d'emploi : README.md.
#
#   sandbox/verificateur-pool/lancer.sh              les 35 scénarios (environ 1 min 30)
#   sandbox/verificateur-pool/lancer.sh "2 fils"     ceux dont le nom contient ce texte
#   sandbox/verificateur-pool/lancer.sh --defaut     avec un défaut introduit : doit échouer
set -euo pipefail
ici="$(cd "$(dirname "$0")" && pwd)"
depot="$(cd "$ici/../.." && pwd)"
src="$depot/libs/sched/src"
sortie="$depot/build/verificateur-pool"
defaut=0
if [ "${1:-}" = "--defaut" ]; then defaut=1; shift; fi

rm -rf "$sortie"
mkdir -p "$sortie"

# Les primitives de la bibliothèque standard deviennent celles, simulées, de model.hpp ; les données
# partagées deviennent des « données surveillées », où toute course est signalée.
primitives='s/std::mutex/modele::mutex/g; s/std::condition_variable/modele::condition_variable/g; s/std::jthread/modele::jthread/g; s/std::atomic</modele::atomic</g'
sed -E "$primitives
  s/^  Boucle\* boucle_\{\};/  modele::donnee<Boucle*> boucle_{};/
  s/^  std::size_t (places_|presents_)\{\};/  modele::donnee<std::size_t> \1{};/
  s/^  bool (arret_|boucle_en_cours_)\{\};/  modele::donnee<bool> \1{};/
  s/#include <mutex>/#include <mutex>\n#include \"model.hpp\"/" "$src/pool.hpp" > "$sortie/pool.hpp"
sed -E "$primitives
  s/ErreurDeLot& erreur_des_ouvriers\(\) \{/ErreurDeLot\& erreur_des_ouvriers() { ++temoin_; miroir_.lire();/
  s/^  ErreurDeLot erreur_des_ouvriers_\{\};/  ErreurDeLot erreur_des_ouvriers_{};\n  modele::donnee<int> temoin_{};\n  modele::Miroir miroir_{\&erreur_des_ouvriers_.numero};/
  s/^  while \(true\) \{/  while (true) { modele::oublier(9);/" "$src/pool.cpp" > "$sortie/pool.cpp"
cp "$src/chunks.cpp" "$sortie/chunks.cpp"

# Une substitution qui ne trouve plus son texte laisserait une donnée sans surveillance, sans rien
# dire : on compte ce qui a été remplacé.
attendre() {  # fichier, nombre, expression, description
  local vus
  vus="$(grep -Eo "$3" "$sortie/$1" | wc -l)"
  if [ "$vus" -ne "$2" ]; then
    echo "ERREUR : $1 : $4 : $vus au lieu de $2. pool.hpp ou pool.cpp a changé de forme : adapter lancer.sh." >&2
    exit 2
  fi
}
attendre pool.hpp 5 'modele::donnee<' 'membres surveillés'
attendre pool.hpp 1 '#include "model.hpp"' 'inclusion du modèle'
attendre pool.cpp 1 'modele::donnee<int> temoin_' "erreur des ouvriers surveillée"
attendre pool.cpp 1 'miroir_\.lire' "accès à l'erreur des ouvriers"
attendre pool.cpp 1 'modele::oublier' 'boucle de l'"'"'ouvrier'
if grep -En 'std::(mutex|condition_variable|jthread|thread|atomic|counting_semaphore|binary_semaphore|latch|barrier)\b' \
     "$sortie/pool.hpp" "$sortie/pool.cpp" | grep -Ev ':[0-9]+: *//'; then
  echo "ERREUR : une primitive de la bibliothèque standard n'est pas simulée." >&2
  exit 2
fi

if [ "$defaut" -eq 1 ]; then
  # Ouvrir une boucle sans réveiller personne : l'appelant fait tout seul des lots qui s'attendent.
  attendre pool.cpp 1 '^    reveils_\[rang\]\.notify_one\(\);$' 'ligne du défaut'
  sed -i -E 's/^    reveils_\[rang\]\.notify_one\(\);$//' "$sortie/pool.cpp"
fi

# VALEURS : deux états sont confondus quand leurs valeurs sont égales. Sans lui, ce sont leurs
# histoires qui comptent : cent fois plus d'états, et des scénarios qui ne finissent pas.
"${CXX:-clang++}" -std=c++20 -O2 -g -w -DVALEURS -I"$sortie" -I"$ici" \
  -I"$depot/libs/sched/include" -I"$depot/libs/core/include" \
  "$ici/scenarios.cpp" "$sortie/pool.cpp" "$sortie/chunks.cpp" -o "$sortie/verificateur"
"$sortie/verificateur" "$@"
