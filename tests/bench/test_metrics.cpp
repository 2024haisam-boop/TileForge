#include "check.hpp"
#include "tileforge/metrics.hpp"

#include <cmath>
#include <stdexcept>

using namespace tileforge;

namespace {

const std::vector<Tile> kTiles = {
    {0, 0, 0, 16, 6, 0, TilePriority::Normal},
    {1, 1, 0, 16, 2, 1, TilePriority::Normal},
    {2, 2, 0, 16, 4, 2, TilePriority::High},
};

bool near(double a, double b) { return std::abs(a - b) < 1e-9; }

Event at(std::uint64_t ms, EventType type) {
  Event event;
  event.type = type;
  event.t_us = ms * 1000;
  return event;
}

Event at(std::uint64_t ms, EventType type, std::uint32_t tile) {
  Event event = at(ms, type);
  event.tile_id = tile;
  return event;
}

void feed(MetricsCollector& metrics, std::initializer_list<Event> events) {
  for (const Event& event : events) metrics.on_event(event);
}

// The T01 workload under FCFS: waits are 0, 6 and 8 ms.
void averages_match_a_hand_calculation() {
  MetricsCollector metrics(kTiles);
  feed(metrics, {at(0, EventType::RunStarted),
                 at(0, EventType::TileQueued, 0), at(0, EventType::TileQueued, 1), at(0, EventType::TileQueued, 2),
                 at(0, EventType::TileDispatched, 0), at(6, EventType::TilePublished, 0),
                 at(6, EventType::TileDispatched, 1), at(8, EventType::TilePublished, 1),
                 at(8, EventType::TileDispatched, 2), at(12, EventType::TilePublished, 2),
                 at(12, EventType::RunFinished)});
  const RunMetrics result = metrics.result();
  CHECK(result.tiles == 3 && result.retries == 0);
  CHECK(near(result.render_ms, 12));
  CHECK(near(result.tiles_per_sec, 250));
  CHECK(near(result.avg_wait_ms, 14.0 / 3));
  CHECK(near(result.avg_turnaround_ms, 26.0 / 3));
  CHECK(result.avg_high_wait_ms && near(*result.avg_high_wait_ms, 8));
}

void time_on_a_dead_worker_is_not_wait() {
  MetricsCollector metrics(kTiles);
  feed(metrics, {at(0, EventType::RunStarted), at(0, EventType::TileQueued, 0),
                 at(2, EventType::TileDispatched, 0),   // waited 2
                 at(7, EventType::TileRequeued, 0),
                 at(10, EventType::TileDispatched, 0),  // waited 3 more
                 at(16, EventType::TilePublished, 0), at(16, EventType::RunFinished)});
  const RunMetrics result = metrics.result();
  CHECK(result.retries == 1);
  CHECK(near(result.avg_wait_ms, 5));
  CHECK(near(result.avg_turnaround_ms, 16));
  CHECK(!result.avg_high_wait_ms);
}

void recovered_tiles_are_not_counted() {
  MetricsCollector metrics(kTiles);
  feed(metrics, {at(0, EventType::RunStarted), at(0, EventType::TileRecovered, 0),
                 at(0, EventType::TileRecovered, 2), at(0, EventType::TileQueued, 1),
                 at(1, EventType::TileDispatched, 1), at(4, EventType::TilePublished, 1),
                 at(4, EventType::RunFinished)});
  CHECK(metrics.result().tiles == 1);
}

void incomplete_runs_are_rejected() {
  MetricsCollector stopped(kTiles);
  feed(stopped, {at(0, EventType::RunStarted), at(0, EventType::TileQueued, 0), at(1, EventType::RunStopped)});
  CHECK_THROWS(stopped.result(), std::runtime_error);

  MetricsCollector failed(kTiles);
  feed(failed, {at(0, EventType::RunStarted), at(0, EventType::TileQueued, 0),
                at(1, EventType::TileDispatched, 0), at(2, EventType::TileFailed, 0),
                at(2, EventType::RunFinished)});
  CHECK_THROWS(failed.result(), std::runtime_error);

  MetricsCollector unknown(kTiles);
  CHECK_THROWS(unknown.on_event(at(1, EventType::TileDispatched, 0)), std::invalid_argument);
}

// Each of these would otherwise give believable but wrong averages.
void impossible_event_orders_are_rejected() {
  const auto rejects = [](std::initializer_list<Event> before, const Event& bad) {
    MetricsCollector metrics(kTiles);
    feed(metrics, before);
    CHECK_THROWS(metrics.on_event(bad), std::invalid_argument);
  };
  const Event queued = at(0, EventType::TileQueued, 0);
  const Event dispatched = at(1, EventType::TileDispatched, 0);
  const Event published = at(5, EventType::TilePublished, 0);

  rejects({queued}, queued);
  rejects({queued}, published);
  rejects({queued, dispatched}, at(2, EventType::TileDispatched, 0));
  rejects({queued, dispatched, published}, at(50, EventType::TilePublished, 0));
  rejects({queued, dispatched, published}, at(50, EventType::TileRequeued, 0));
}

}  // namespace

int main() {
  averages_match_a_hand_calculation();
  time_on_a_dead_worker_is_not_wait();
  recovered_tiles_are_not_counted();
  incomplete_runs_are_rejected();
  impossible_event_orders_are_rejected();
}
