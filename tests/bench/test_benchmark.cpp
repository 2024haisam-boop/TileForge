#include "check.hpp"
#include "tileforge/bench.hpp"

#include <cmath>
#include <fstream>
#include <locale>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>

#include <unistd.h>

using namespace tileforge;
namespace fs = std::filesystem;

namespace {

const std::vector<Tile> kTiles = {{0, 0, 0, 16, 1, 0, TilePriority::Normal}};

bool near(double a, double b) { return std::abs(a - b) < 1e-9; }

// Stands in for the engine: one tile that takes `ms` to render.
void fake_run(const EventSink& sink, std::uint64_t ms) {
  Event event;
  for (const EventType type : {EventType::RunStarted, EventType::TileQueued, EventType::TileDispatched,
                               EventType::TilePublished, EventType::RunFinished}) {
    event.type = type;
    event.tile_id = 0;
    event.t_us = type == EventType::TilePublished || type == EventType::RunFinished ? ms * 1000 : 0;
    sink(event);
  }
}

BenchPlan make_plan(const fs::path& work_dir) {
  BenchPlan plan;
  plan.policies = {Policy::Fcfs, Policy::Sjf};
  plan.workers = {1, 2, 4};
  plan.repeats = 5;
  plan.work_dir = work_dir;
  return plan;
}

void every_run_starts_clean_and_is_removed(const fs::path& work_dir) {
  std::set<fs::path> seen;
  const auto rows = run_benchmark(make_plan(work_dir), kTiles,
                                  [&](const RunConfig& config, const std::vector<Tile>&, const EventSink& sink) {
                                    CHECK(fs::is_empty(config.run_dir));
                                    CHECK(seen.insert(config.run_dir).second);
                                    std::ofstream(config.run_dir / "left-over") << "x";
                                    fake_run(sink, 10);
                                  });
  CHECK(rows.size() == 2 * 3 * 5);
  CHECK(fs::is_empty(work_dir));
}

void existing_data_is_never_deleted(const fs::path& work_dir) {
  const fs::path existing = work_dir / "fcfs-w1-r1";
  fs::create_directories(existing);
  std::ofstream(existing / "keep") << "x";
  const auto run = [](const RunConfig&, const std::vector<Tile>&, const EventSink& sink) { fake_run(sink, 1); };
  CHECK_THROWS(run_benchmark(make_plan(work_dir), kTiles, run), std::runtime_error);
  CHECK(fs::exists(existing / "keep"));
}

void bad_plans_fail_before_any_run(const fs::path& work_dir) {
  const auto rejects = [&](auto change) {
    BenchPlan plan = make_plan(work_dir);
    change(plan);
    int runs = 0;
    const auto run = [&runs](const RunConfig&, const std::vector<Tile>&, const EventSink& sink) {
      ++runs;
      fake_run(sink, 1);
    };
    CHECK_THROWS(run_benchmark(plan, kTiles, run), std::invalid_argument);
    CHECK(runs == 0);
  };
  rejects([](BenchPlan& plan) { plan.workers = {1, 2, kMaxWorkers + 1}; });
  rejects([](BenchPlan& plan) { plan.workers = {1, 2, 1}; });
  rejects([](BenchPlan& plan) { plan.policies = {Policy::Sjf, Policy::Sjf}; });
  rejects([](BenchPlan& plan) { plan.policies.clear(); });
  rejects([](BenchPlan& plan) { plan.repeats = 0; });
  rejects([](BenchPlan& plan) { plan.work_dir.clear(); });
  CHECK(!fs::exists(work_dir));
}

void medians_and_speedup() {
  std::vector<BenchRow> rows;
  const auto add = [&rows](std::uint32_t workers, std::initializer_list<double> times) {
    std::uint32_t repeat = 0;
    for (const double ms : times) {
      BenchRow row;
      row.workers = workers;
      row.repeat = ++repeat;
      row.metrics.render_ms = ms;
      rows.push_back(row);
    }
  };
  add(4, {30, 25, 900, 20, 25});  // one outlier; listed before the baseline on purpose
  add(1, {100, 90, 110, 100, 105});
  add(2, {40, 60});

  const auto summaries = summarize(rows);
  CHECK(summaries.size() == 3);
  CHECK(summaries[0].workers == 1 && near(summaries[0].median.render_ms, 100) && near(*summaries[0].speedup, 1));
  CHECK(summaries[1].workers == 2 && near(summaries[1].median.render_ms, 50) && near(*summaries[1].speedup, 2));
  CHECK(summaries[2].workers == 4 && near(summaries[2].median.render_ms, 25) && near(*summaries[2].speedup, 4));

  rows.erase(rows.begin() + 5, rows.end());
  CHECK(!summarize(rows)[0].speedup);  // no one-worker baseline
}

void csv_layout() {
  BenchRow row;
  row.policy = Policy::Sjf;
  row.workers = 2;
  row.repeat = 3;
  row.metrics = {64, 0, 12.5, 5120, 4, 6.25, std::nullopt};

  std::ostringstream runs;
  write_runs_csv(runs, RunConfig{}, {row});
  CHECK(runs.str() ==
        "seed,tiles_x,tiles_y,tile_size,policy,workers,repeat,tiles,retries,render_ms,"
        "tiles_per_sec,avg_wait_ms,avg_turnaround_ms,avg_high_wait_ms\n"
        "1,8,8,128,sjf,2,3,64,0,12.500,5120.000,4.000,6.250,\n");

  std::ostringstream summary;
  write_summary_csv(summary, summarize({row}));
  CHECK(summary.str() ==
        "policy,workers,runs,tiles,total_retries,median_render_ms,median_tiles_per_sec,"
        "median_avg_wait_ms,median_avg_turnaround_ms,median_avg_high_wait_ms,speedup\n"
        "sjf,2,1,64,0,12.500,5120.000,4.000,6.250,,\n");
}

// Some locales write 12.5 as "12,5" and 4096 as "4.096", which breaks a CSV.
void csv_ignores_the_locale() {
  struct CommaDecimal : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
    char do_thousands_sep() const override { return '.'; }
    std::string do_grouping() const override { return "\3"; }
  };
  BenchRow row;
  row.workers = 1;
  row.repeat = 1;
  row.metrics.tiles = 4096;
  row.metrics.render_ms = 12.5;
  const auto both_files = [&row] {
    std::ostringstream out;
    write_runs_csv(out, RunConfig{}, {row});
    write_summary_csv(out, summarize({row}));
    return out.str();
  };

  const std::string expected = both_files();
  const std::locale before = std::locale::global(std::locale(std::locale::classic(), new CommaDecimal));
  const std::string actual = both_files();
  std::locale::global(before);
  CHECK(actual == expected);
}

}  // namespace

int main() {
  const fs::path root = fs::temp_directory_path() / ("tileforge-bench-" + std::to_string(::getpid()));
  every_run_starts_clean_and_is_removed(root / "clean");
  existing_data_is_never_deleted(root / "existing");
  bad_plans_fail_before_any_run(root / "bad");
  medians_and_speedup();
  csv_layout();
  csv_ignores_the_locale();
  fs::remove_all(root);
}
