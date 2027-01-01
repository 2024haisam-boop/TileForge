#include "tileforge/metrics.hpp"

#include <stdexcept>
#include <string>

namespace tileforge {

MetricsCollector::MetricsCollector(const std::vector<Tile>& tiles) {
  for (const Tile& tile : tiles) is_high_[tile.id] = tile.priority == TilePriority::High;
}

MetricsCollector::Timing& MetricsCollector::advance(const Event& event, Stage from, Stage to) {
  if (!event.tile_id) throw std::invalid_argument("tile event has no tile id");
  const auto found = timings_.find(*event.tile_id);
  if (found == timings_.end()) {
    throw std::invalid_argument("tile " + std::to_string(*event.tile_id) + " was never queued");
  }
  if (found->second.stage != from) {
    throw std::invalid_argument("event out of order for tile " + std::to_string(*event.tile_id));
  }
  found->second.stage = to;
  return found->second;
}

void MetricsCollector::on_event(const Event& event) {
  switch (event.type) {
    case EventType::RunStarted:
      started_us_ = event.t_us;
      break;
    case EventType::TileQueued: {
      if (!event.tile_id) throw std::invalid_argument("tile event has no tile id");
      Timing timing;
      timing.high = is_high_.at(*event.tile_id);
      timing.queued_us = timing.ready_us = event.t_us;
      if (!timings_.emplace(*event.tile_id, timing).second) {
        throw std::invalid_argument("tile " + std::to_string(*event.tile_id) + " was queued twice");
      }
      break;
    }
    case EventType::TileDispatched: {
      Timing& timing = advance(event, Stage::Queued, Stage::Running);
      timing.wait_us += event.t_us - timing.ready_us;
      break;
    }
    case EventType::TileRequeued:
      advance(event, Stage::Running, Stage::Queued).ready_us = event.t_us;
      ++retries_;
      break;
    case EventType::TilePublished:
      advance(event, Stage::Running, Stage::Published).published_us = event.t_us;
      break;
    case EventType::TileFailed:  // result() reports it
      advance(event, Stage::Running, Stage::Failed);
      break;
    case EventType::RunFinished:
      finished_us_ = event.t_us;
      break;
    case EventType::TileRecovered:
    case EventType::WorkerSpawned:
    case EventType::WorkerExited:
    case EventType::RunStopped:
      break;
  }
}

RunMetrics MetricsCollector::result() const {
  if (!started_us_ || !finished_us_) throw std::runtime_error("the run did not finish");
  if (timings_.empty()) throw std::runtime_error("the run rendered no tiles");

  double wait_us = 0;
  double turnaround_us = 0;
  double high_wait_us = 0;
  std::uint32_t high_tiles = 0;
  for (const auto& [id, timing] : timings_) {
    if (timing.stage != Stage::Published) {
      throw std::runtime_error("tile " + std::to_string(id) + " was not published");
    }
    wait_us += static_cast<double>(timing.wait_us);
    turnaround_us += static_cast<double>(timing.published_us - timing.queued_us);
    if (timing.high) {
      high_wait_us += static_cast<double>(timing.wait_us);
      ++high_tiles;
    }
  }

  const double tiles = static_cast<double>(timings_.size());
  const double render_us = static_cast<double>(*finished_us_ - *started_us_);
  if (render_us <= 0) throw std::runtime_error("the run took no measurable time");

  RunMetrics metrics;
  metrics.tiles = static_cast<std::uint32_t>(timings_.size());
  metrics.retries = retries_;
  metrics.render_ms = render_us / 1000;
  metrics.tiles_per_sec = tiles * 1'000'000 / render_us;
  metrics.avg_wait_ms = wait_us / tiles / 1000;
  metrics.avg_turnaround_ms = turnaround_us / tiles / 1000;
  if (high_tiles > 0) metrics.avg_high_wait_ms = high_wait_us / high_tiles / 1000;
  return metrics;
}

}  // namespace tileforge
