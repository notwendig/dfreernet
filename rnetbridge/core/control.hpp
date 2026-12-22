#pragma once
#include "can_transport.hpp"
#include <vector>
namespace rnetbridge {
// Portable version of the established profile-8 / mode handshake.
class CanControl {
public:
  std::vector<CanFrame> request(bool attendant, int64_t now,
                                int initialMode = -1);
  std::vector<CanFrame> changeMode(int64_t now);
  std::vector<CanFrame> speed(int percent) const;
  std::vector<CanFrame> accessory(int function) const;
  bool receive(const CanFrame &, int64_t now);
  bool expired(int64_t now) const { return pending() && now >= deadline_; }
  std::vector<CanFrame> joystick(int x, int y) const;
  void reset();
  std::vector<CanFrame> takeOutgoing();
  bool owned() const { return owner_ == 0; }
  bool returning() const { return target_ == 1; }
  bool pending() const { return target_ >= 0; }
  int mode() const { return mode_; }

private:
  int owner_ = -1, target_ = -1, mode_ = 0, requestedMode_ = 0,
      passengerMode_ = 0;
  bool acknowledged_ = false, suspensionAcknowledged_ = false,
       waitForSuspend_ = false;
  bool profilePending_ = false, profileAcknowledged_ = false,
       profileEightConfirmed_ = false;
  std::vector<CanFrame> outgoing_;
  int64_t deadline_ = 0;
};
} // namespace rnetbridge
