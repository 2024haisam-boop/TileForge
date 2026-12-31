#include "check.hpp"
#include "tileforge/engine.hpp"
#include "tileforge/protocol.hpp"

#include <stdexcept>

using namespace tileforge;

namespace {

void policy_names_round_trip() {
  for (const Policy policy : {Policy::Fcfs, Policy::Sjf, Policy::Priority}) {
    CHECK(parse_policy(to_string(policy)) == policy);
  }
  CHECK(!parse_policy("round-robin"));
  CHECK(!parse_policy(""));
}

void config_limits_are_enforced() {
  validate(RunConfig{});

  RunConfig config;
  config.workers = 0;
  CHECK_THROWS(validate(config), std::invalid_argument);
  config.workers = kMaxWorkers + 1;
  CHECK_THROWS(validate(config), std::invalid_argument);

  config = RunConfig{};
  config.tiles_x = 0;
  CHECK_THROWS(validate(config), std::invalid_argument);

  config = RunConfig{};
  config.run_dir.clear();
  CHECK_THROWS(validate(config), std::invalid_argument);
}

void run_key_tracks_only_what_changes_the_image() {
  const RunConfig base;

  RunConfig same_image = base;
  same_image.workers = 1;
  same_image.policy = Policy::Sjf;
  same_image.run_dir = "elsewhere";
  CHECK(run_key(same_image) == run_key(base));

  RunConfig other = base;
  other.seed = base.seed + 1;
  CHECK(run_key(other) != run_key(base));

  RunConfig wide = base;
  wide.tiles_x = 4;
  wide.tiles_y = 16;
  RunConfig tall = base;
  tall.tiles_x = 16;
  tall.tiles_y = 4;
  CHECK(run_key(wide) != run_key(tall));
}

}  // namespace

int main() {
  policy_names_round_trip();
  config_limits_are_enforced();
  run_key_tracks_only_what_changes_the_image();
}
