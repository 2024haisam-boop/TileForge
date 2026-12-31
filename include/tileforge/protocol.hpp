#pragma once

#include <cstdint>
#include <type_traits>

#include "tileforge/types.hpp"

namespace tileforge {

inline constexpr std::uint32_t kProtocolMagic = 0x31504654;  // "TFP1"

enum class CommandType : std::uint32_t { Assign = 1, Shutdown = 2 };
enum class ResultType : std::uint32_t { Done = 1, Error = 2 };

// Supervisor to worker.
struct CommandMsg {
  std::uint32_t magic = kProtocolMagic;
  CommandType type = CommandType::Shutdown;
  std::uint32_t attempt = 0;  // starts at 1; meaningful for Assign only
  Tile tile{};
};

// Worker to supervisor. Done means the temporary file is complete on disk; the
// supervisor still validates it before publishing.
struct ResultMsg {
  std::uint32_t magic = kProtocolMagic;
  ResultType type = ResultType::Error;
  std::uint32_t tile_id = 0;
  std::uint32_t attempt = 0;
  std::int32_t pid = 0;
  std::int32_t error = 0;  // errno-style code for Error, 0 for Done
  std::uint64_t render_us = 0;
};

// Both structs are written as raw bytes. Supervisor and workers are the same
// binary, so layout matches as long as there is no padding, and a write this
// small to a pipe is atomic (POSIX PIPE_BUF is at least 512).
static_assert(std::has_unique_object_representations_v<CommandMsg>);
static_assert(std::has_unique_object_representations_v<ResultMsg>);
static_assert(std::is_trivially_copyable_v<CommandMsg> && sizeof(CommandMsg) <= 512);
static_assert(std::is_trivially_copyable_v<ResultMsg> && sizeof(ResultMsg) <= 512);

}  // namespace tileforge
