#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
#
# Vérifie le vrai libs/sched/src/pool.cpp dans tous ses entrelacements. Mode d'emploi : README.md.
#
#   sandbox/verificateur-pool/lancer.sh              les 35 scénarios (environ 1 min 30)
#   sandbox/verificateur-pool/lancer.sh "2 fils"     ceux dont le nom contient ce texte
#   sandbox/verificateur-pool/lancer.sh --defaut     avec un défaut introduit : doit échouer
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repository="$(cd "$here/../.." && pwd)"
src="$repository/libs/sched/src"
output="$repository/build/verificateur-pool"
with_defect=0
if [ "${1:-}" = "--defaut" ]; then with_defect=1; shift; fi

rm -rf "$output"
mkdir -p "$output"

# Les primitives de la bibliothèque standard deviennent celles, simulées, de model.hpp ; les données
# partagées deviennent des « données surveillées », où toute course est signalée.
primitives='s/std::mutex/model::mutex/g; s/std::condition_variable/model::condition_variable/g; s/std::jthread/model::jthread/g; s/std::atomic</model::atomic</g'
sed -E "$primitives
  s/^  Loop\* loop_\{\};/  model::watched<Loop*> loop_{};/
  s/^  std::size_t (open_places_|active_workers_)\{\};/  model::watched<std::size_t> \1{};/
  s/^  bool (stopping_|loop_running_)\{\};/  model::watched<bool> \1{};/
  s/#include <mutex>/#include <mutex>\n#include \"model.hpp\"/" "$src/pool.hpp" > "$output/pool.hpp"
sed -E "$primitives
  s/ChunkError& worker_error\(\) \{/ChunkError\& worker_error() { ++probe_; mirror_.read();/
  s/^  ChunkError worker_error_\{\};/  ChunkError worker_error_{};\n  model::watched<int> probe_{};\n  model::Mirror mirror_{\&worker_error_.number};/
  s/^  while \(true\) \{/  while (true) { model::forget(9);/" "$src/pool.cpp" > "$output/pool.cpp"
cp "$src/chunks.cpp" "$output/chunks.cpp"

# Une substitution qui ne trouve plus son texte laisserait une donnée sans surveillance, sans rien
# dire : on compte ce qui a été remplacé.
expect() {  # fichier, nombre, expression, description
  local found
  found="$(grep -Eo "$3" "$output/$1" | wc -l)"
  if [ "$found" -ne "$2" ]; then
    echo "ERREUR : $1 : $4 : $found au lieu de $2. pool.hpp ou pool.cpp a changé de forme : adapter lancer.sh." >&2
    exit 2
  fi
}
expect pool.hpp 5 'model::watched<' 'membres surveillés'
expect pool.hpp 1 '#include "model.hpp"' 'inclusion du modèle'
expect pool.cpp 1 'model::watched<int> probe_' "erreur des ouvriers surveillée"
expect pool.cpp 1 'mirror_\.read' "accès à l'erreur des ouvriers"
expect pool.cpp 1 'model::forget' 'boucle de l'"'"'ouvrier'
if grep -En 'std::(mutex|condition_variable|jthread|thread|atomic|counting_semaphore|binary_semaphore|latch|barrier)\b' \
     "$output/pool.hpp" "$output/pool.cpp" | grep -Ev ':[0-9]+: *//'; then
  echo "ERREUR : une primitive de la bibliothèque standard n'est pas simulée." >&2
  exit 2
fi

if [ "$with_defect" -eq 1 ]; then
  # Ouvrir une boucle sans réveiller personne : l'appelant fait tout seul des lots qui s'attendent.
  expect pool.cpp 1 '^    wakeups_\[index\]\.notify_one\(\);$' 'ligne du défaut'
  sed -i -E 's/^    wakeups_\[index\]\.notify_one\(\);$//' "$output/pool.cpp"
fi

# BY_VALUE : deux états sont confondus quand leurs valeurs sont égales. Sans lui, ce sont leurs
# histoires qui comptent : cent fois plus d'états, et des scénarios qui ne finissent pas.
"${CXX:-clang++}" -std=c++20 -O2 -g -w -DBY_VALUE -I"$output" -I"$here" \
  -I"$repository/libs/sched/include" -I"$repository/libs/core/include" \
  "$here/scenarios.cpp" "$output/pool.cpp" "$output/chunks.cpp" -o "$output/verificateur"
"$output/verificateur" "$@"
