#include "tileforge/types.hpp"

#include <initializer_list>
#include <stdexcept>
#include <string>

namespace tileforge {

namespace {

// Keeps the assembled image at or below 16384 pixels per side.
constexpr std::uint32_t kMaxGridSide = 64;
constexpr std::uint32_t kMaxTileSize = 256;

void check_range(const char* name, std::uint32_t value, std::uint32_t low, std::uint32_t high) {
  if (value < low || value > high) {
    throw std::invalid_argument(std::string(name) + " must be between " + std::to_string(low) +
                                " and " + std::to_string(high) + ", got " + std::to_string(value));
  }
}

}  // namespace

std::string_view to_string(Policy policy) {
  switch (policy) {
    case Policy::Fcfs: return "fcfs";
    case Policy::Sjf: return "sjf";
    case Policy::Priority: return "priority";
  }
  throw std::invalid_argument("unknown policy");
}

std::optional<Policy> parse_policy(std::string_view name) {
  for (const Policy policy : {Policy::Fcfs, Policy::Sjf, Policy::Priority}) {
    if (name == to_string(policy)) return policy;
  }
  return std::nullopt;
}

void validate(const RunConfig& config) {
  to_string(config.policy);  // throws for a value outside the enum
  check_range("tiles_x", config.tiles_x, 1, kMaxGridSide);
  check_range("tiles_y", config.tiles_y, 1, kMaxGridSide);
  check_range("tile_size", config.tile_size, 1, kMaxTileSize);
  check_range("workers", config.workers, 1, kMaxWorkers);
  check_range("max_attempts", config.max_attempts, 1, 100);
  if (config.run_dir.empty()) throw std::invalid_argument("run_dir must not be empty");
}

std::uint64_t run_key(const RunConfig& config) {
  std::uint64_t hash = 14695981039346656037ULL;  // FNV-1a 64
  const std::initializer_list<std::uint64_t> fields = {config.seed, config.tiles_x, config.tiles_y,
                                                       config.tile_size};
  for (const std::uint64_t field : fields) {
    for (int shift = 0; shift < 64; shift += 8) {
      hash = (hash ^ ((field >> shift) & 0xff)) * 1099511628211ULL;
    }
  }
  return hash;
}

}  // namespace tileforge
