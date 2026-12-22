#include "control.hpp"
#include <algorithm>

namespace rnetbridge {
namespace {
CanFrame frame(uint32_t id, std::initializer_list<uint8_t> bytes) {
  CanFrame f;
  f.id = id;
  f.extended = id > 0x7ff;
  f.length = bytes.size();
  std::copy(bytes.begin(), bytes.end(), f.data.begin());
  return f;
}
} // namespace

std::vector<CanFrame> CanControl::request(bool attendant, int64_t now,
                                          int initialMode) {
  if (initialMode < -1 || initialMode > 1)
    return {};
  std::vector<CanFrame> frames;
  const bool wasOwned = owned();
  if (owner_ == 0)
    frames.push_back(frame(0x02000000, {0, 0}));
  if (owner_ == 0) {
    frames.push_back(frame(0x060, {0x40, uint8_t(0x70 | mode_), 0, 0}));
  }
  requestedMode_ = attendant && initialMode >= 0 ? initialMode : mode_;
  target_ = attendant ? 0 : 1;
  owner_ = -1;
  acknowledged_ = false;
  suspensionAcknowledged_ = false;
  deadline_ = now + 1000;
  waitForSuspend_ = wasOwned;
  profilePending_ = !waitForSuspend_;
  profileAcknowledged_ = false;
  profileEightConfirmed_ = false;
  outgoing_.clear();
  if (!waitForSuspend_)
    frames.push_back(frame(0x050, {0, uint8_t(attendant ? 7 : 0), 0, 0}));
  return frames;
}
std::vector<CanFrame> CanControl::changeMode(int64_t now) {
  if (!owned() || pending() || !profileEightConfirmed_)
    return {};
  // Suspend using the old mode before selecting the new one.
  auto frames =
      std::vector<CanFrame>{frame(0x02000000, {0, 0}),
                            frame(0x060, {0x40, uint8_t(0x70 | mode_), 0, 0})};
  requestedMode_ = mode_ ^ 1;
  owner_ = -1;
  target_ = 0;
  acknowledged_ = false;
  suspensionAcknowledged_ = false;
  profilePending_ = false;
  waitForSuspend_ = true;
  outgoing_.clear();
  deadline_ = now + 1000;
  return frames;
}
std::vector<CanFrame> CanControl::speed(int percent) const {
  if (!owned() || pending() || !profileEightConfirmed_)
    return {};
  return {frame(0x0a040000, {uint8_t(std::clamp(percent, 0, 100))})};
}
std::vector<CanFrame> CanControl::accessory(int function) const {
  if (!owned() || pending() || !profileEightConfirmed_)
    return {};
  // Lighting toggles used by can2RNET (JoyLocal_V2.py); hazards are also
  // used by dfreernet. These are requests, not acknowledged lamp status.
  switch (function) {
  case 59:
    return {frame(0x0c000404, {})};
  case 60:
    return {frame(0x0c000401, {})};
  case 61:
    return {frame(0x0c000402, {})};
  case 62:
    return {frame(0x0c000403, {})};
  default:
    return {};
  }
}
bool CanControl::receive(const CanFrame &input, int64_t now) {
  if (input.remote || input.length != 4)
    return false;
  const auto id = input.id;
  const auto *bytes = input.data.data();
  if (id == 0x061 && bytes[0] == 0)
    passengerMode_ = bytes[1] & 15;
  if ((owned() || target_ == 0) &&
      (((id == 0x050 || id == 0x051) && bytes[0] == 0 && bytes[1] != 7) ||
       (id == 0x061 && bytes[0] == 0) ||
       (owned() && id == 0x053 && bytes[0] == 0x10 && bytes[1] != 7))) {
    reset();
    return true;
  }
  // Both return and mode changes wait for the old mode's suspend completion.
  // A new selection before this barrier produces "Mode not available".
  if (waitForSuspend_) {
    if (now >= deadline_ || id != 0x063 || bytes[1] != mode_ || bytes[2] != 0)
      return false;
    if (bytes[0] == 0x50 && bytes[3] == 2)
      suspensionAcknowledged_ = true;
    if (suspensionAcknowledged_ && bytes[0] == 0x80 && bytes[3] == 0x10) {
      waitForSuspend_ = false;
      deadline_ = now + 1000;
      if (target_ == 0 && profileEightConfirmed_) {
        outgoing_.push_back(
            frame(0x060, {0, uint8_t(0x70 | requestedMode_), 0, 0}));
      } else {
        profilePending_ = true;
        outgoing_.push_back(
            frame(0x050, {0, uint8_t(target_ == 0 ? 7 : 0), 0, 0}));
      }
    }
    return false;
  }
  if (profilePending_) {
    if (now >= deadline_ || id != 0x053 || bytes[1] != (target_ == 0 ? 7 : 0) ||
        bytes[2] != 0)
      return false;
    if (bytes[0] == 0x10 && bytes[3] == 2)
      profileAcknowledged_ = true;
    if (profileAcknowledged_ && bytes[0] == 0x80 + target_ && bytes[3] == 1) {
      profilePending_ = false;
      profileEightConfirmed_ = target_ == 0;
      deadline_ = now + 1000;
      if (target_ == 0)
        outgoing_.push_back(
            frame(0x060, {0, uint8_t(0x70 | requestedMode_), 0, 0}));
      // On return, the physical passenger module selects its own mode.
    }
    return false;
  }
  if (id != 0x063)
    return false;
  if (owned() && bytes[0] == 0x11 && bytes[2] == 0 && bytes[3] == 2) {
    reset();
    return true;
  }
  if (!pending() || now >= deadline_)
    return false;
  if (bytes[1] != (target_ == 0 ? requestedMode_ : passengerMode_) ||
      bytes[2] != 0)
    return false;
  if (bytes[0] == 0x10 + target_ && bytes[3] == 2)
    acknowledged_ = true;
  if (acknowledged_ && bytes[0] == 0x80 && bytes[3] == 0x80) {
    owner_ = target_;
    if (owner_ == 0)
      mode_ = requestedMode_;
    target_ = -1;
    return true;
  }
  return false;
}
std::vector<CanFrame> CanControl::joystick(int x, int y) const {
  if (!owned() || pending() || !profileEightConfirmed_)
    return {};
  return {frame(0x02000000, {uint8_t(std::clamp(x, -100, 100)),
                             uint8_t(std::clamp(y, -100, 100))})};
}
void CanControl::reset() {
  owner_ = target_ = -1;
  requestedMode_ = mode_;
  acknowledged_ = false;
  suspensionAcknowledged_ = waitForSuspend_ = false;
  profilePending_ = profileAcknowledged_ = profileEightConfirmed_ = false;
  outgoing_.clear();
}
std::vector<CanFrame> CanControl::takeOutgoing() {
  std::vector<CanFrame> frames;
  frames.swap(outgoing_);
  return frames;
}
} // namespace rnetbridge
