#include "check.hpp"
#include "tileforge/scheduler.hpp"

#include <stdexcept>
#include <vector>

using namespace tileforge;

namespace {

Tile make_tile(std::uint32_t id, std::uint32_t cost, TilePriority priority = TilePriority::Normal) {
  return Tile{id, id, 0, 16, cost, id, priority};
}

std::vector<std::uint32_t> drain(Scheduler& scheduler) {
  std::vector<std::uint32_t> ids;
  while (const auto tile = scheduler.pop()) ids.push_back(tile->id);
  return ids;
}

using Ids = std::vector<std::uint32_t>;

void empty_queue_returns_nothing() {
  const auto scheduler = make_scheduler(Policy::Fcfs);
  CHECK(scheduler->size() == 0);
  CHECK(!scheduler->pop());
}

void ties_fall_back_to_arrival_order() {
  for (const Policy policy : {Policy::Fcfs, Policy::Sjf, Policy::Priority}) {
    const auto scheduler = make_scheduler(policy);
    for (const std::uint32_t id : {2, 0, 3, 1}) scheduler->push(make_tile(id, 5));
    CHECK((drain(*scheduler) == Ids{0, 1, 2, 3}));
  }
}

void priority_ignores_cost() {
  const auto scheduler = make_scheduler(Policy::Priority);
  scheduler->push(make_tile(0, 1));
  scheduler->push(make_tile(1, 90, TilePriority::High));
  scheduler->push(make_tile(2, 10, TilePriority::High));
  CHECK((drain(*scheduler) == Ids{1, 2, 0}));
}

void retried_tile_keeps_its_place() {
  const auto scheduler = make_scheduler(Policy::Fcfs);
  for (const std::uint32_t id : {0, 1, 2}) scheduler->push(make_tile(id, 5));
  const auto lost = scheduler->pop();
  scheduler->push(*lost);
  CHECK((drain(*scheduler) == Ids{0, 1, 2}));
}

void double_push_is_rejected() {
  const auto scheduler = make_scheduler(Policy::Sjf);
  scheduler->push(make_tile(7, 5));
  CHECK_THROWS(scheduler->push(make_tile(7, 3)), std::logic_error);
  CHECK(scheduler->size() == 1);
}

void pop_returns_the_whole_tile() {
  const auto scheduler = make_scheduler(Policy::Sjf);
  scheduler->push(Tile{9, 1, 2, 64, 33, 4, TilePriority::High});
  const auto tile = scheduler->pop();
  CHECK(tile && tile->x == 1 && tile->y == 2 && tile->size == 64);
  CHECK(tile->est_cost == 33 && tile->arrival_seq == 4 && tile->priority == TilePriority::High);
}

}  // namespace

int main() {
  empty_queue_returns_nothing();
  ties_fall_back_to_arrival_order();
  priority_ignores_cost();
  retried_tile_keeps_its_place();
  double_push_is_rejected();
  pop_returns_the_whole_tile();
}
