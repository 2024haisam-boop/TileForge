#pragma once

#include <cstddef>
#include <memory>
#include <optional>

#include "tileforge/types.hpp"

namespace tileforge {

// The ready queue. The supervisor calls pop() only when a worker is idle and
// never takes a tile back, which is what makes every policy non-preemptive.
class Scheduler {
 public:
  virtual ~Scheduler() = default;

  // Throws std::logic_error if the tile is already queued.
  virtual void push(const Tile& tile) = 0;
  // Removes and returns the next tile, or nullopt when the queue is empty.
  virtual std::optional<Tile> pop() = 0;
  virtual std::size_t size() const = 0;
};

std::unique_ptr<Scheduler> make_scheduler(Policy policy);

}  // namespace tileforge
