#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include "tileforge/types.hpp"

namespace tileforge {

using Rgb = std::vector<std::uint8_t>;  // row-major RGB8, size * size * 3 bytes
using RenderFn = std::function<Rgb(const RunConfig&, const Tile&)>;

// Every tile of the map in row-major order, with id, est_cost, priority and
// arrival_seq filled in. The result depends only on the config.
std::vector<Tile> plan_tiles(const RunConfig& config);

// Pure function of (run_key, tile position). Neighbouring tiles must join
// without a seam.
Rgb render_tile(const RunConfig& config, const Tile& tile);

}  // namespace tileforge
