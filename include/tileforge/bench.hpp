#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <iosfwd>
#include <optional>
#include <vector>

#include "tileforge/events.hpp"
#include "tileforge/metrics.hpp"
#include "tileforge/types.hpp"

namespace tileforge {

struct BenchPlan {
  RunConfig base;  // policy, workers and run_dir are replaced for each run
  std::vector<Policy> policies;
  std::vector<std::uint32_t> workers;
  std::uint32_t repeats = 5;
  std::filesystem::path work_dir = "runs/bench";
};

struct BenchRow {
  Policy policy = Policy::Fcfs;
  std::uint32_t workers = 0;
  std::uint32_t repeat = 0;  // from 1
  RunMetrics metrics;
};

struct BenchSummary {
  Policy policy = Policy::Fcfs;
  std::uint32_t workers = 0;
  std::uint32_t runs = 0;
  RunMetrics median;               // median of each field on its own; retries is the total
  std::optional<double> speedup;   // against one worker with the same policy
};

// Runs one configuration to the end, passing every engine event to the sink.
using BenchRunFn = std::function<void(const RunConfig&, const std::vector<Tile>&, const EventSink&)>;

// Runs every policy and worker count `repeats` times. Each run gets a new, empty
// directory under work_dir, removed afterwards, so no run reuses saved tiles.
// Throws std::invalid_argument for a bad plan before starting any run, and
// std::runtime_error if a run directory already exists.
std::vector<BenchRow> run_benchmark(const BenchPlan& plan, const std::vector<Tile>& tiles,
                                    const BenchRunFn& run);

std::vector<BenchSummary> summarize(const std::vector<BenchRow>& rows);

void write_runs_csv(std::ostream& out, const RunConfig& base, const std::vector<BenchRow>& rows);
void write_summary_csv(std::ostream& out, const std::vector<BenchSummary>& summaries);

}  // namespace tileforge
