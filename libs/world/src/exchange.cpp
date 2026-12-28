// SPDX-License-Identifier: MIT
#include "exchange.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

#include "alife/core/quantity.hpp"
#include "alife/core/vector.hpp"
#include "alife/sched/chunks.hpp"
#include "alife/sched/system.hpp"
#include "alife/spatial/space.hpp"
#include "alife/spatial/spatial_index.hpp"
#include "alife/world/particles.hpp"
#include "state.hpp"

// Contrat : alife/world/particles.hpp (ParticleWorld::advance_to), et fiche T0.11, section 1
// (table Q). Les formules sont fixées, ordre des opérations compris.

namespace alife::world {

namespace {

/// Sans effet sur le résultat : les paires s'appliquent dans l'ordre des particules, quel que soit
/// le découpage. Plus petit que celui du mouvement, car une particule coûte ici une requête.
constexpr std::size_t particles_per_chunk = 64;

/// L'index emploie des cellules de la taille de la portée ; il borne lui-même leur nombre. Une
/// portée nulle est permise, une cellule nulle non.
spatial::SpatialIndex make_spatial_index(const spatial::Space& space, float range) {
  return {space, {.cell_size = std::max(range, std::numeric_limits<float>::min())}};
}

}  // namespace

ExchangeSystem::ExchangeSystem(State& state)
    : state_{state},
      indexed_range_{static_cast<float>(state.parameters.exchange_range)},
      spatial_index_{make_spatial_index(state.setup.space, indexed_range_)} {}

/// Met dans l'index les positions du moment.
void ExchangeSystem::rebuild_index(float range) {
  if (range != indexed_range_) {  // une commande a changé la portée
    spatial_index_ = make_spatial_index(state_.setup.space, range);
    indexed_range_ = range;
  }
  elements_.clear();
  for (const Particle& particle : state_.particles) {
    elements_.push_back(
        {.id = particle.id, .position = core::horizontal(particle.position), .categories = 1U});
  }
  spatial_index_.rebuild(elements_);
}

void ExchangeSystem::prepare(const sched::Context& context) {
  const std::vector<Particle>& particles = state_.particles;
  const auto range = static_cast<float>(state_.parameters.exchange_range);
  const double exchange_fraction = state_.parameters.exchange_fraction;
  const sched::Partition chunks{particles.size(), particles_per_chunk};
  rebuild_index(range);
  neighbor_counts_.resize(particles.size());
  slots_.resize(chunks.chunk_count());

  // D'abord les paires : une quantité dépend du nombre de voisines des deux particules, donc de
  // particules d'autres lots. Une paire appartient à celle de plus petit identifiant ; l'index rend
  // les voisines dans l'ordre du contrat, distance puis identifiant.
  context.for_each_chunk(chunks, [&](const sched::Chunk& chunk) {
    // Le lot sort sa case du tableau, puis l'y remet : remplies sur place, des cases voisines en
    // mémoire font que les threads se gênent (mesuré à deux threads : 15 % du temps).
    Slot chunk_slot = std::move(slots_[chunk.number]);
    chunk_slot.transfers.clear();
    for (std::size_t index = chunk.start; index < chunk.end; ++index) {
      const Particle& particle = particles[index];
      spatial_index_.disk(core::horizontal(particle.position), range, {.excluded = particle.id},
                          chunk_slot.neighbors);
      neighbor_counts_[index] = chunk_slot.neighbors.size();
      for (const spatial::Result& neighbor : chunk_slot.neighbors) {
        if (neighbor.id > particle.id) {
          chunk_slot.transfers.push_back({.index_i = index, .index_j = neighbor.index});
        }
      }
    }
    slots_[chunk.number] = std::move(chunk_slot);
  });

  // Puis les quantités. Diviser par 1 + le plus grand des deux nombres de voisines empêche une
  // particule entourée de donner plus qu'elle n'a.
  context.for_each_chunk(chunks, [&](const sched::Chunk& chunk) {
    for (Transfer& transfer : slots_[chunk.number].transfers) {
      const std::size_t neighbor_count =
          std::max(neighbor_counts_[transfer.index_i], neighbor_counts_[transfer.index_j]);
      transfer.amount = exchange_fraction *
                        (particles[transfer.index_i].energy - particles[transfer.index_j].energy) /
                        (1.0 + static_cast<double>(neighbor_count));
    }
  });
}

void ExchangeSystem::resolve(const sched::Context& /*context*/) {
  for (const Slot& chunk_slot : slots_) {
    for (const Transfer& transfer : chunk_slot.transfers) {
      state_.particles[transfer.index_i].energy -= transfer.amount;
      state_.particles[transfer.index_j].energy += transfer.amount;
    }
  }
}

}  // namespace alife::world
