#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string_view>

namespace tileforge {

enum class Policy : std::uint32_t { Fcfs, Sjf, Priority };
enum class TilePriority : std::uint32_t { High, Normal };

inline constexpr std::uint32_t kMaxWorkers = 4;

struct RunConfig {
  std::uint64_t seed = 1;
  std::uint32_t tiles_x = 8;
  std::uint32_t tiles_y = 8;
  std::uint32_t tile_size = 128;  // pixels per side
  std::uint32_t workers = kMaxWorkers;
  std::uint32_t max_attempts = 5;  // dispatches per tile before it is Failed
  Policy policy = Policy::Fcfs;
  std::filesystem::path run_dir = "runs/default";
};

// One unit of work. It is sent over a pipe as raw bytes, so it holds only
// 32-bit fields and has no padding.
struct Tile {
  std::uint32_t id;           // y * tiles_x + x
  std::uint32_t x;            // column in the grid, not pixels
  std::uint32_t y;            // row in the grid, not pixels
  std::uint32_t size;         // pixels per side
  std::uint32_t est_cost;     // relative render cost, used by SJF
  std::uint32_t arrival_seq;  // queue order; a retried tile keeps its number
  TilePriority priority;
};

std::string_view to_string(Policy policy);                   // "fcfs", "sjf", "priority"
std::optional<Policy> parse_policy(std::string_view name);   // inverse of to_string

// Throws std::invalid_argument when a field is out of range.
void validate(const RunConfig& config);

// Identifies the image a run produces: seed, grid and tile size. Saved tiles
// carry it, so a run never reuses tiles from a different map. Worker count and
// policy are left out because they must not change the pixels.
std::uint64_t run_key(const RunConfig& config);

}  // namespace tileforge
