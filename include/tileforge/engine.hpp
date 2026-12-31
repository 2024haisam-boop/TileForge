#pragma once

#include <memory>
#include <vector>

#include "tileforge/events.hpp"
#include "tileforge/scheduler.hpp"
#include "tileforge/terrain.hpp"
#include "tileforge/tile_store.hpp"
#include "tileforge/types.hpp"

namespace tileforge {

// Passed in so each module can be tested with fakes before the others land.
struct EngineDeps {
  std::unique_ptr<Scheduler> scheduler;
  std::unique_ptr<TileStore> store;
  RenderFn render;
  EventSink on_event;
};

// The supervisor. It is single-threaded and driven by step(), so the dashboard
// and the headless commands share it, and forking stays safe.
class Engine {
 public:
  virtual ~Engine() = default;  // shuts down and reaps every worker

  // Waits up to timeout_ms for worker activity, handles it, and dispatches to
  // idle workers. The first call recovers saved tiles and starts the workers.
  // Returns false once the run has finished or stopped.
  virtual bool step(int timeout_ms) = 0;

  // Dispatches nothing more; the run stops after in-flight tiles end.
  virtual void request_stop() = 0;
};

// Throws std::invalid_argument for a bad config. on_event is called only from
// inside step().
std::unique_ptr<Engine> make_engine(const RunConfig& config, std::vector<Tile> tiles, EngineDeps deps);

}  // namespace tileforge
