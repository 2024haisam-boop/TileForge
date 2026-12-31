#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>

namespace tileforge {

enum class EventType {
  RunStarted,
  TileRecovered,   // reused from an earlier run, never queued
  TileQueued,      // first time in the queue
  WorkerSpawned,
  TileDispatched,
  TilePublished,
  TileRequeued,    // attempt lost or invalid, back in the queue
  TileFailed,      // max_attempts used up
  WorkerExited,    // detail holds the reason, e.g. "signal 9"
  RunFinished,     // every tile is published, recovered or failed
  RunStopped,      // request_stop() ended the run early
};

// The only channel from the engine to the dashboard and the benchmarks.
struct Event {
  EventType type = EventType::RunStarted;
  std::uint64_t t_us = 0;                 // steady clock, microseconds since the engine was built
  std::optional<std::uint32_t> worker{};  // slot 0..workers-1; a replacement reuses the slot
  std::optional<std::int32_t> pid{};
  std::optional<std::uint32_t> tile_id{};
  std::uint32_t attempt = 0;              // 0 when the event is not about an attempt
  std::uint64_t render_us = 0;            // TilePublished only, measured by the worker
  std::string detail{};
};

using EventSink = std::function<void(const Event&)>;

}  // namespace tileforge
