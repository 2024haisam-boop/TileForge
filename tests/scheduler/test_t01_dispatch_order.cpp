// T01 from docs/requirements.md: one worker on a virtual clock, with A, B and C
// queued together at time 0. The estimates are used as the real run times.

#include "check.hpp"
#include "tileforge/scheduler.hpp"

#include <iostream>
#include <string>
#include <vector>

using namespace tileforge;

namespace {

struct Arrival {
  std::uint32_t time;
  Tile tile;
};

struct Slice {
  char name;
  std::uint32_t start;
  std::uint32_t end;
};

const Tile kA{0, 0, 0, 16, 6, 0, TilePriority::Normal};
const Tile kB{1, 1, 0, 16, 2, 1, TilePriority::Normal};
const Tile kC{2, 2, 0, 16, 4, 2, TilePriority::High};

// Arrivals must be sorted by time.
std::vector<Slice> run_one_worker(Policy policy, const std::vector<Arrival>& arrivals) {
  const auto scheduler = make_scheduler(policy);
  std::vector<Slice> timeline;
  std::uint32_t now = 0;
  std::size_t next = 0;
  while (true) {
    while (next < arrivals.size() && arrivals[next].time <= now) scheduler->push(arrivals[next++].tile);
    if (const auto tile = scheduler->pop()) {
      timeline.push_back({static_cast<char>('A' + tile->id), now, now + tile->est_cost});
      now += tile->est_cost;
    } else if (next < arrivals.size()) {
      now = arrivals[next].time;
    } else {
      return timeline;
    }
  }
}

void check_order(Policy policy, const std::vector<Arrival>& arrivals, const std::string& expected) {
  const auto timeline = run_one_worker(policy, arrivals);
  std::string order;
  std::cout << to_string(policy) << ':';
  for (std::size_t i = 0; i < timeline.size(); ++i) {
    order += timeline[i].name;
    std::cout << ' ' << timeline[i].name << '[' << timeline[i].start << ',' << timeline[i].end << ')';
    if (i > 0) CHECK(timeline[i].start >= timeline[i - 1].end);
  }
  std::cout << '\n';
  CHECK(order == expected);
}

}  // namespace

int main() {
  const std::vector<Arrival> together = {{0, kA}, {0, kB}, {0, kC}};
  check_order(Policy::Fcfs, together, "ABC");
  check_order(Policy::Sjf, together, "BCA");
  check_order(Policy::Priority, together, "CAB");

  // C is high priority and arrives while A is running. It must wait for A to
  // finish, and then go ahead of B.
  const std::vector<Arrival> late_c = {{0, kA}, {1, kB}, {3, kC}};
  check_order(Policy::Priority, late_c, "ACB");
}
