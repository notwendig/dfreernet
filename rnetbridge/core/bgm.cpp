#include "bgm.hpp"
#include <algorithm>
#include <cmath>
namespace rnetbridge {
namespace {
uint32_t word(const CanFrame &f, int start) {
  uint32_t v = 0;
  for (int i = 0; i < 4; ++i)
    v |= uint32_t(f.data[start + i]) << (i * 8);
  return v;
}
} // namespace
bool Bgm::emit(const std::vector<CanFrame> &frames) {
  for (const auto &f : frames)
    if (!transport_.send(f)) {
      invalidate();
      detail_ = "CAN transmit failed";
      return false;
    }
  return true;
}
void Bgm::neutral() {
  x_ = y_ = 0;
  held_ = false;
}
void Bgm::invalidate() {
  neutral();
  control_.reset();
  seat_.reset();
  lease_ = return_ = registered_ = powered_ = false;
  controller_at_ = -1;
  battery_at_ = speed_at_ = distance_at_ = restriction_at_ = -1;
  restriction_ = false;
  ++revision_;
}
bool Bgm::available(int64_t now) const {
  return registered_ && powered_ && transport_.connected() &&
         controller_at_ >= 0 && now - controller_at_ <= 500 && !suspended_;
}
void Bgm::returnControl(int64_t now) {
  neutral();
  lease_ = false;
  return_ = true;
  ++revision_;
  if (control_.owned())
    emit(control_.request(false, now));
  // A pending takeover must finish its handshake before requesting return.
  if (!control_.pending())
    return_ = false;
}
void Bgm::session(bool authenticated, uint32_t epoch, int64_t now) {
  if (epoch != epoch_ || (!authenticated && authenticated_))
    returnControl(now);
  epoch_ = epoch;
  authenticated_ = authenticated;
}
void Bgm::button(int f, int64_t now) {
  if (!config_.functions[control_.mode()].count(f))
    return;
  neutral();
  if (f >= 11 && f <= 14) {
    if (f <= 12 || control_.mode() != f - 13)
      emit(control_.changeMode(now));
  } else if (f == 21 || f == 22) {
    speed_ =
        std::clamp(speed_ + (f == 21 ? 1 : -1) * config_.speed_step, 0, 100);
    emit(control_.speed(speed_));
  } else
    emit(control_.accessory(f));
}
void Bgm::command(const rnetbridge_bgm_command &cmd, int64_t now) {
  if (!authenticated_ || cmd.epoch != epoch_ || now < cmd.received_ms ||
      now - cmd.received_ms > 200)
    return;
  if (cmd.operation == 2 || cmd.operation == 6) {
    if (cmd.operation == 6)
      suspended_ = true;
    returnControl(now);
    return;
  }
  if (cmd.operation == 7) {
    if (!control_.owned() && !control_.pending()) {
      suspended_ = false;
      ++revision_;
    }
    return;
  }
  if (cmd.operation == 9)
    return;
  if (!available(now))
    return;
  if (cmd.operation == 1) {
    if (!control_.owned() && !control_.pending() && !return_) {
      neutral();
      lease_ = true;
      axes_at_ = now;
      ++revision_;
      emit(control_.request(true, now));
    }
    return;
  }
  if (cmd.operation == 8 && lease_ && !return_) {
    if (cmd.x < -100 || cmd.x > 100 || cmd.y < -100 || cmd.y > 100 ||
        int(cmd.x) * cmd.x + int(cmd.y) * cmd.y > 10201) {
      returnControl(now);
      return;
    }
    axes_at_ = now;
    if (!control_.owned() || control_.pending())
      return;
    if (!held_) {
      if (cmd.x == 0 && cmd.y == 0) {
        held_ = true;
        ++revision_;
      }
      return;
    }
    int x = cmd.x, y = cmd.y;
    if (control_.mode() == 1) {
      if (std::abs(x) > 50 && std::abs(x_) <= 50)
        seat_.reset();
      const unsigned code = seatAxisCode(seat_.axis());
      const bool mapped = code >= 32 && code < 48 && config_.axes[code - 32];
      if (std::abs(x) > 50 || !mapped || !seat_.pictureMask())
        y = 0;
      if (y < 0 && !seat_.legrestDownVisible())
        y = 0;
      if (std::none_of(config_.axes.begin(), config_.axes.end(),
                       [](bool v) { return v; }))
        x = 0;
    }
    x_ = x;
    y_ = y;
    return;
  }
  if (!lease_ || return_ || !control_.owned() || control_.pending())
    return;
  neutral();
  switch (cmd.operation) {
  case 3:
    emit(control_.changeMode(now));
    break;
  case 4:
    speed_ = speed_ >= 100 ? 0 : std::min(100, speed_ + config_.speed_step);
    emit(control_.speed(speed_));
    break;
  case 5:
    if (cmd.value <= 100) {
      speed_ = cmd.value;
      emit(control_.speed(speed_));
    }
    break;
  case 10:
    button(cmd.value, now);
    break;
  default:
    break;
  }
  ++revision_;
}
void Bgm::receive(const CanFrame &f, int64_t now) {
  if (f.remote)
    return;
  if ((f.id == 0 || f.id == 0x00c) && !f.length) {
    invalidate();
    battery_at_ = speed_at_ = distance_at_ = restriction_at_ = -1;
    restriction_ = false;
    return;
  }
  if (f.id == 0x063 || f.id == 0x00e || f.id == 0x03c30f0f) {
    controller_at_ = now;
    powered_ = true;
  }
  const auto revision = seat_.revision();
  seat_.receive(f, now);
  if (revision != seat_.revision() && control_.mode() == 1) {
    neutral();
    ++revision_;
  }
  if (f.id == 0x1c0c0300 && f.length == 1 && f.data[0] <= 100) {
    battery_ = f.data[0];
    battery_at_ = now;
  }
  if (f.id == 0x140c0301) {
    speed_at_ = f.length == 2 ? now : -1;
    raw_speed_ = int16_t(uint16_t(f.data[0]) | (uint16_t(f.data[1]) << 8));
  }
  if ((f.id == 0x1c300204 || f.id == 0x1c300304) && f.length == 8) {
    total_ = word(f, 0);
    trip_ = word(f, 4);
    distance_at_ = total_ != 0xffffffffu && trip_ != 0xffffffffu ? now : -1;
  }
  if (f.id == 0x0c140400) {
    if (f.length == 1 && f.data[0] == 0x82) {
      restriction_ = restricted(now);
      restriction_at_ = now;
    } else {
      restriction_ = false;
      restriction_at_ = -1;
    }
  }
  if (f.id == 0x14300301 && f.length == 1) {
    if (f.data[0] == 0x29 && restriction_at_ >= 0 &&
        now - restriction_at_ <= 100)
      restriction_ = true;
    else if (f.data[0] == 0x64)
      restriction_ = false;
  }
  if (!registered_)
    return;
  const bool was = control_.owned();
  const bool changed = control_.receive(f, now);
  if (!emit(control_.takeOutgoing()))
    return;
  if (changed) {
    neutral();
    ++revision_;
    if (control_.owned()) {
      if (return_ || !authenticated_ || !lease_ || suspended_)
        emit(control_.request(false, now));
      else {
        axes_at_ = now;
        emit(control_.speed(speed_));
      }
    } else if (!control_.pending()) {
      lease_ = return_ = false;
    }
  } else if (was && !control_.owned())
    neutral();
}
void Bgm::tick(bool registered, int64_t now) {
  if (!transport_.connected() || !registered) {
    if (registered_ || control_.owned() || control_.pending())
      invalidate();
    registered_ = false;
    detail_ = "Registration or CAN link unavailable";
    return;
  }
  registered_ = true;
  if ((lease_ || control_.owned()) && (!authenticated_ || axes_at_ < 0 ||
                                       now - axes_at_ > 250 || !available(now)))
    returnControl(now);
  if (control_.expired(now)) {
    neutral();
    control_.reset();
    lease_ = return_ = false;
    ++revision_;
    detail_ = "CAN control confirmation timed out";
    return;
  }
  if (control_.owned() && now - last_output_ >= 10) {
    last_output_ = now;
    emit(control_.joystick(held_ ? x_ : 0, held_ ? y_ : 0));
  }
  if (control_.pending())
    detail_ = "Waiting for CAN control confirmation";
  else if (control_.owned())
    detail_ = held_ ? "BLE control active" : "Center input to enable";
  else
    detail_ = suspended_ ? "BGM paused" : "Ready for BLE takeover";
}
std::array<uint8_t, 8> Bgm::status(int64_t now) const {
  const bool active = lease_ && authenticated_ && available(now) &&
                      control_.owned() && !control_.pending() && !return_;
  const uint8_t flags = (powered_ ? 1 : 0) | (available(now) ? 2 : 0) |
                        (control_.owned() ? 4 : 0) | (active && held_ ? 8 : 0) |
                        (suspended_ ? 16 : 0) | (lease_ ? 32 : 0) |
                        (!control_.owned() && !control_.pending() ? 128 : 0);
  return {1,
          flags,
          uint8_t(control_.mode() + 1),
          uint8_t(speed_),
          uint8_t(seatAxisCode(seat_.axis())),
          uint8_t(seat_.revision()),
          uint8_t(active && held_ ? x_ : 0),
          uint8_t(active && held_ ? y_ : 0)};
}
double Bgm::speedKmh(int64_t now) const {
  return speed_at_ >= 0 && now - speed_at_ < 1000
             ? std::abs(raw_speed_) / double(config_.speed_counts_per_kmh)
             : -1;
}
} // namespace rnetbridge
