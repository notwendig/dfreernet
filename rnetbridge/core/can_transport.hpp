#pragma once
#include <array>
#include <cstdint>

namespace rnetbridge {
struct CanFrame {
  uint32_t id = 0;
  uint8_t length = 0;
  bool extended = false;
  bool remote = false;
  std::array<uint8_t, 8> data{};
};
// Registration only knows CAN frames and monotonic milliseconds.
class CanTransport {
public:
  virtual ~CanTransport() = default;
  virtual void poll(int64_t now) = 0;
  virtual bool connected() const = 0;
  virtual bool receive(CanFrame &frame) = 0;
  virtual bool send(const CanFrame &frame) = 0;
};
} // namespace rnetbridge
