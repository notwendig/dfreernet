#pragma once
#include "can_transport.hpp"
#include <cstring>
#include <limits>

namespace rnetbridge {
// DTLS supplies authentication, encryption and replay protection. This layer
// rejects lost/reordered application records and expires the CAN session.
class DatagramWire {
public:
  using Packet = std::array<uint8_t, 32>;
  enum Kind : uint8_t { Frame = 1, Heartbeat = 2, Error = 3 };
  Packet encode(Kind kind, const CanFrame &frame, int64_t now) {
    Packet p{};
    if (tx_ == std::numeric_limits<uint32_t>::max() || now < 0)
      return p; // Caller treats invalid magic as a terminal session error.
    std::memcpy(p.data(), "RBC3", 4);
    p[4] = kind;
    p[5] = (frame.extended ? 1 : 0) | (frame.remote ? 2 : 0);
    put(p.data() + 6, frame.length, 2);
    put(p.data() + 8, frame.id, 4);
    put(p.data() + 12, uint64_t(now), 8);
    put(p.data() + 20, ++tx_, 4);
    std::memcpy(p.data() + 24, frame.data.data(), 8);
    return p;
  }
  bool accept(const uint8_t *p, size_t size, int64_t now, Kind &kind,
              CanFrame &frame) {
    if (size != 32 || std::memcmp(p, "RBC3", 4) || p[4] < 1 || p[4] > 3 ||
        p[5] > 3 || get(p + 6, 2) > 8 || rx_ == UINT32_MAX ||
        get(p + 20, 4) != uint64_t(rx_) + 1)
      return false;
    const auto stamp = get(p + 12, 8);
    if (stamp > uint64_t(INT64_MAX) || now < 0)
      return false;
    kind = Kind(p[4]);
    const uint32_t id = uint32_t(get(p + 8, 4));
    if (kind == Error ||
        (kind == Frame && id > ((p[5] & 1) ? 0x1fffffffu : 0x7ffu)))
      return false;
    if (kind == Heartbeat && (p[5] || get(p + 6, 6) || get(p + 24, 8)))
      return false;
    if (!ready_) {
      if (kind != Heartbeat)
        return false;
      offset_ = now - int64_t(stamp);
    }
    // Avoid signed overflow for malformed authenticated timestamps.
    const long double age = static_cast<long double>(now) - stamp - offset_;
    if (stamp < last_stamp_ || age > 250 || age < -50)
      return false;
    ready_ = true;
    ++rx_;
    last_stamp_ = stamp;
    last_received_ = now;
    frame.id = id;
    frame.length = uint8_t(get(p + 6, 2));
    frame.extended = p[5] & 1;
    frame.remote = p[5] & 2;
    std::memcpy(frame.data.data(), p + 24, 8);
    return true;
  }
  bool ready() const { return ready_; }
  bool expired(int64_t now) const {
    return ready_ && now - last_received_ > 250;
  }

private:
  uint32_t tx_ = 0, rx_ = 0;
  uint64_t last_stamp_ = 0;
  int64_t offset_ = 0, last_received_ = 0;
  bool ready_ = false;
  static uint64_t get(const uint8_t *p, size_t n) {
    uint64_t result = 0;
    for (size_t i = 0; i < n; ++i)
      result = (result << 8) | p[i];
    return result;
  }
  static void put(uint8_t *p, uint64_t value, size_t n) {
    for (size_t i = 0; i < n; ++i)
      p[n - 1 - i] = uint8_t(value >> (8 * i));
  }
};
} // namespace rnetbridge
