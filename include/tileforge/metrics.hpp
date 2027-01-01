#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <vector>

#include "tileforge/events.hpp"
#include "tileforge/types.hpp"

namespace tileforge {

struct RunMetrics {
  std::uint32_t tiles = 0;  // published in this run; recovered tiles are not counted
  std::uint32_t retries = 0;
  double render_ms = 0;
  double tiles_per_sec = 0;
  double avg_wait_ms = 0;
  double avg_turnaround_ms = 0;
  std::optional<double> avg_high_wait_ms;  // empty when no high-priority tile was rendered
};

// Turns the engine's events into metrics, using the definitions in
// docs/architecture.md. Feed it every event of exactly one run.
class MetricsCollector {
 public:
  explicit MetricsCollector(const std::vector<Tile>& tiles);

  // Throws std::invalid_argument for an event that cannot follow the tile's
  // earlier ones, such as a second publish. Timings from such a run are wrong.
  void on_event(const Event& event);

  // Throws std::runtime_error unless the run finished with every queued tile
  // published, so an incomplete run can never end up in the results.
  RunMetrics result() const;

 private:
  enum class Stage { Queued, Running, Published, Failed };

  struct Timing {
    Stage stage = Stage::Queued;
    bool high = false;
    std::uint64_t queued_us = 0;
    std::uint64_t ready_us = 0;
    std::uint64_t wait_us = 0;
    std::uint64_t published_us = 0;
  };

  // Moves the event's tile from one stage to the next.
  Timing& advance(const Event& event, Stage from, Stage to);

  std::map<std::uint32_t, bool> is_high_;
  std::map<std::uint32_t, Timing> timings_;  // tiles queued in this run
  std::optional<std::uint64_t> started_us_;
  std::optional<std::uint64_t> finished_us_;
  std::uint32_t retries_ = 0;
};

}  // namespace tileforge
