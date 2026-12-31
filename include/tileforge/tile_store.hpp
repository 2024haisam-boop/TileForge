#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <type_traits>
#include <vector>

#include "tileforge/terrain.hpp"
#include "tileforge/types.hpp"

namespace tileforge {

inline constexpr std::uint32_t kTileFileMagic = 0x31544654;  // "TFT1"

// A .tile file is this header followed by payload_bytes of RGB8.
struct TileFileHeader {
  std::uint32_t magic = kTileFileMagic;
  std::uint32_t tile_id = 0;
  std::uint32_t size = 0;
  std::uint32_t payload_bytes = 0;
  std::uint64_t run_key = 0;
  std::uint64_t checksum = 0;  // FNV-1a 64 of the payload
};
static_assert(std::has_unique_object_representations_v<TileFileHeader>);

enum class PublishResult {
  Published,
  Duplicate,  // a valid tile was already published; the temporary file is dropped
  Invalid,    // missing, truncated or corrupt; the temporary file is dropped
};

// Files under run_dir:
//   tmp/<tile id>.<attempt>.part   written by a worker
//   tiles/<tile id>.tile           published by the supervisor
class TileStore {
 public:
  virtual ~TileStore() = default;

  // Worker side. Returns once the data is flushed to disk. Throws
  // std::system_error on failure.
  virtual void write_temp(const Tile& tile, std::uint32_t attempt, const Rgb& rgb) = 0;

  // Supervisor side. Validates the temporary file, then renames it into place.
  virtual PublishResult publish(const Tile& tile, std::uint32_t attempt) = 0;

  // Supervisor side, once, before any worker starts. Returns the ids of valid
  // published tiles, and deletes invalid tiles and leftover temporary files.
  virtual std::vector<std::uint32_t> recover(const std::vector<Tile>& tiles) = 0;

  // Joins all published tiles into one binary PPM (P6). Throws
  // std::runtime_error if any tile is missing or invalid.
  virtual void assemble(const std::vector<Tile>& tiles, const std::filesystem::path& ppm) = 0;
};

// Creates run_dir, tmp/ and tiles/ if they do not exist.
std::unique_ptr<TileStore> make_tile_store(const RunConfig& config);

}  // namespace tileforge
