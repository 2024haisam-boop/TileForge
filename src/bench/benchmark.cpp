#include "tileforge/bench.hpp"

#include <algorithm>
#include <locale>
#include <map>
#include <ostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace tileforge {

namespace {

namespace fs = std::filesystem;

// Creates the directory and removes it again, even when the run throws. It
// refuses an existing directory, so it only ever deletes what it made.
class ScopedRunDir {
 public:
  explicit ScopedRunDir(fs::path path) : path_(std::move(path)) {
    fs::create_directories(path_.parent_path());
    if (!fs::create_directory(path_)) {
      throw std::runtime_error("benchmark directory already exists: " + path_.string());
    }
  }
  ~ScopedRunDir() {
    std::error_code ignored;
    fs::remove_all(path_, ignored);
  }
  ScopedRunDir(const ScopedRunDir&) = delete;
  ScopedRunDir& operator=(const ScopedRunDir&) = delete;

 private:
  fs::path path_;
};

double median(std::vector<double> values) {
  std::sort(values.begin(), values.end());
  const std::size_t middle = values.size() / 2;
  return values.size() % 2 == 1 ? values[middle] : (values[middle - 1] + values[middle]) / 2;
}

template <typename Field>
double median_of(const std::vector<const RunMetrics*>& runs, Field field) {
  std::vector<double> values;
  for (const RunMetrics* run : runs) values.push_back(field(*run));
  return median(std::move(values));
}

// CSV text always uses '.' for decimals and no digit grouping, whatever locale
// the program or the output stream has.
std::ostringstream csv_buffer() {
  std::ostringstream text;
  text.imbue(std::locale::classic());
  return text;
}

std::string number(double value) {
  std::ostringstream text = csv_buffer();
  text.setf(std::ios::fixed);
  text.precision(3);
  text << value;
  return text.str();
}

std::string number(const std::optional<double>& value) { return value ? number(*value) : ""; }

void write_metrics(std::ostream& out, const RunMetrics& metrics) {
  out << metrics.tiles << ',' << metrics.retries << ',' << number(metrics.render_ms) << ','
      << number(metrics.tiles_per_sec) << ',' << number(metrics.avg_wait_ms) << ','
      << number(metrics.avg_turnaround_ms) << ',' << number(metrics.avg_high_wait_ms);
}

// Checks everything up front, so a bad value cannot waste the runs before it.
// A repeated policy or worker count is rejected because its runs would be
// counted together and no longer match `repeats`.
void validate_plan(const BenchPlan& plan) {
  if (plan.policies.empty() || plan.workers.empty() || plan.repeats == 0) {
    throw std::invalid_argument("a benchmark needs a policy, a worker count and a repeat");
  }
  if (plan.work_dir.empty()) throw std::invalid_argument("work_dir must not be empty");
  if (std::set<Policy>(plan.policies.begin(), plan.policies.end()).size() != plan.policies.size()) {
    throw std::invalid_argument("a policy is listed twice");
  }
  if (std::set<std::uint32_t>(plan.workers.begin(), plan.workers.end()).size() != plan.workers.size()) {
    throw std::invalid_argument("a worker count is listed twice");
  }

  RunConfig config = plan.base;
  config.run_dir = plan.work_dir;
  for (const Policy policy : plan.policies) {
    for (const std::uint32_t workers : plan.workers) {
      config.policy = policy;
      config.workers = workers;
      validate(config);
    }
  }
}

}  // namespace

std::vector<BenchRow> run_benchmark(const BenchPlan& plan, const std::vector<Tile>& tiles,
                                    const BenchRunFn& run) {
  validate_plan(plan);

  std::vector<BenchRow> rows;
  // Repeats are the outer loop, so a slow spell on the machine is spread over
  // every configuration instead of hitting all runs of one.
  for (std::uint32_t repeat = 1; repeat <= plan.repeats; ++repeat) {
    for (const Policy policy : plan.policies) {
      for (const std::uint32_t workers : plan.workers) {
        RunConfig config = plan.base;
        config.policy = policy;
        config.workers = workers;
        config.run_dir = plan.work_dir / (std::string(to_string(policy)) + "-w" +
                                          std::to_string(workers) + "-r" + std::to_string(repeat));

        const ScopedRunDir run_dir(config.run_dir);
        MetricsCollector metrics(tiles);
        run(config, tiles, [&metrics](const Event& event) { metrics.on_event(event); });
        rows.push_back({policy, workers, repeat, metrics.result()});
      }
    }
  }
  return rows;
}

std::vector<BenchSummary> summarize(const std::vector<BenchRow>& rows) {
  std::map<std::pair<Policy, std::uint32_t>, std::vector<const RunMetrics*>> groups;
  for (const BenchRow& row : rows) groups[{row.policy, row.workers}].push_back(&row.metrics);

  std::vector<BenchSummary> summaries;
  for (const auto& [key, runs] : groups) {
    BenchSummary summary;
    summary.policy = key.first;
    summary.workers = key.second;
    summary.runs = static_cast<std::uint32_t>(runs.size());

    RunMetrics& mid = summary.median;
    mid.tiles = runs.front()->tiles;
    for (const RunMetrics* run : runs) mid.retries += run->retries;
    mid.render_ms = median_of(runs, [](const RunMetrics& m) { return m.render_ms; });
    mid.tiles_per_sec = median_of(runs, [](const RunMetrics& m) { return m.tiles_per_sec; });
    mid.avg_wait_ms = median_of(runs, [](const RunMetrics& m) { return m.avg_wait_ms; });
    mid.avg_turnaround_ms = median_of(runs, [](const RunMetrics& m) { return m.avg_turnaround_ms; });
    if (std::all_of(runs.begin(), runs.end(),
                    [](const RunMetrics* m) { return m->avg_high_wait_ms.has_value(); })) {
      mid.avg_high_wait_ms = median_of(runs, [](const RunMetrics& m) { return *m.avg_high_wait_ms; });
    }

    // The map is ordered by worker count within a policy, so a one-worker
    // baseline has already been summarized by the time it is needed.
    const auto baseline =
        std::find_if(summaries.begin(), summaries.end(), [&](const BenchSummary& other) {
          return other.policy == summary.policy && other.workers == 1;
        });
    if (summary.workers == 1) {
      summary.speedup = 1.0;
    } else if (baseline != summaries.end()) {
      summary.speedup = baseline->median.render_ms / mid.render_ms;
    }
    summaries.push_back(summary);
  }
  return summaries;
}

void write_runs_csv(std::ostream& out, const RunConfig& base, const std::vector<BenchRow>& rows) {
  std::ostringstream csv = csv_buffer();
  csv << "seed,tiles_x,tiles_y,tile_size,policy,workers,repeat,tiles,retries,render_ms,"
         "tiles_per_sec,avg_wait_ms,avg_turnaround_ms,avg_high_wait_ms\n";
  for (const BenchRow& row : rows) {
    csv << base.seed << ',' << base.tiles_x << ',' << base.tiles_y << ',' << base.tile_size << ','
        << to_string(row.policy) << ',' << row.workers << ',' << row.repeat << ',';
    write_metrics(csv, row.metrics);
    csv << '\n';
  }
  out << csv.str();
}

void write_summary_csv(std::ostream& out, const std::vector<BenchSummary>& summaries) {
  std::ostringstream csv = csv_buffer();
  csv << "policy,workers,runs,tiles,total_retries,median_render_ms,median_tiles_per_sec,"
         "median_avg_wait_ms,median_avg_turnaround_ms,median_avg_high_wait_ms,speedup\n";
  for (const BenchSummary& summary : summaries) {
    csv << to_string(summary.policy) << ',' << summary.workers << ',' << summary.runs << ',';
    write_metrics(csv, summary.median);
    csv << ',' << number(summary.speedup) << '\n';
  }
  out << csv.str();
}

}  // namespace tileforge
