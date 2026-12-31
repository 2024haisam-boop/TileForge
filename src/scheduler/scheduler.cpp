#include "tileforge/scheduler.hpp"

#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_set>

namespace tileforge {

namespace {

// Smaller keys run first. The policy fills the leading field; arrival order and
// then id break ties, so the dispatch order is always deterministic.
using Key = std::tuple<std::uint32_t, std::uint32_t, std::uint32_t>;

Key key_for(Policy policy, const Tile& tile) {
  std::uint32_t rank = 0;
  switch (policy) {
    case Policy::Fcfs: break;
    case Policy::Sjf: rank = tile.est_cost; break;
    case Policy::Priority: rank = tile.priority == TilePriority::High ? 0 : 1; break;
  }
  return {rank, tile.arrival_seq, tile.id};
}

class OrderedScheduler final : public Scheduler {
 public:
  explicit OrderedScheduler(Policy policy) : queue_(Before{policy}) {}

  void push(const Tile& tile) override {
    if (!queued_ids_.insert(tile.id).second) {
      throw std::logic_error("tile " + std::to_string(tile.id) + " is already queued");
    }
    queue_.insert(tile);
  }

  std::optional<Tile> pop() override {
    if (queue_.empty()) return std::nullopt;
    const Tile next = *queue_.begin();
    queue_.erase(queue_.begin());
    queued_ids_.erase(next.id);
    return next;
  }

  std::size_t size() const override { return queue_.size(); }

 private:
  struct Before {
    Policy policy;
    bool operator()(const Tile& a, const Tile& b) const {
      return key_for(policy, a) < key_for(policy, b);
    }
  };

  std::set<Tile, Before> queue_;
  std::unordered_set<std::uint32_t> queued_ids_;
};

}  // namespace

std::unique_ptr<Scheduler> make_scheduler(Policy policy) {
  to_string(policy);  // throws for a value outside the enum
  return std::make_unique<OrderedScheduler>(policy);
}

}  // namespace tileforge
