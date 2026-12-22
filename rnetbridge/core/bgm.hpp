#pragma once
#include "bgm_wire.h"
#include "control.hpp"
#include "seating.hpp"
#include <set>
namespace rnetbridge {
struct BgmConfig {
  std::array<bool, 16> axes{};
  std::array<std::set<int>, 2> functions;
  int speed_step = 20;
  int speed_counts_per_kmh = 100;
};
class Bgm {
public:
  explicit Bgm(CanTransport &transport, const BgmConfig &config)
      : transport_(transport), config_(config) {}
  void session(bool authenticated, uint32_t epoch, int64_t now);
  void command(const rnetbridge_bgm_command &, int64_t now);
  void receive(const CanFrame &, int64_t now);
  void tick(bool registered, int64_t now);
  std::array<uint8_t, 8> status(int64_t now) const;
  const SeatingSelection &seat() const { return seat_; }
  bool available(int64_t now) const;
  bool owned() const { return control_.owned(); }
  int mode() const { return control_.mode(); }
  int speed() const { return speed_; }
  const char *detail() const { return detail_; }
  int battery(int64_t now) const {
    return battery_at_ >= 0 && now - battery_at_ < 5000 ? battery_ : -1;
  }
  double speedKmh(int64_t now) const;
  bool distanceValid(int64_t now) const {
    return distance_at_ >= 0 && now - distance_at_ < 3000;
  }
  uint32_t trip() const { return trip_; }
  uint32_t total() const { return total_; }
  bool restricted(int64_t now) const {
    return restriction_ && restriction_at_ >= 0 && now - restriction_at_ < 3000;
  }
  uint32_t revision() const { return revision_; }

private:
  CanTransport &transport_;
  BgmConfig config_;
  CanControl control_;
  SeatingSelection seat_;
  bool authenticated_ = false, registered_ = false, lease_ = false,
       held_ = false, suspended_ = false, return_ = false, powered_ = false;
  uint32_t epoch_ = 0, revision_ = 0;
  int x_ = 0, y_ = 0, speed_ = 20;
  int64_t axes_at_ = -1, controller_at_ = -1, last_output_ = -1;
  int battery_ = -1, raw_speed_ = 0;
  int64_t battery_at_ = -1, speed_at_ = -1, distance_at_ = -1,
          restriction_at_ = -1;
  bool restriction_ = false;
  uint32_t trip_ = 0, total_ = 0;
  const char *detail_ = "Waiting for registration";
  bool emit(const std::vector<CanFrame> &);
  void neutral();
  void returnControl(int64_t now);
  void invalidate();
  void button(int function, int64_t now);
};
} // namespace rnetbridge
