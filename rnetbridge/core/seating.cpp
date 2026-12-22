#include "seating.hpp"

namespace rnetbridge {
namespace {
// Decode received drawing primitives, independently of the function selector.
// The selector does not grant a function or determine its yellow body parts.
unsigned picture(const std::set<unsigned> &draw) {
  for (unsigned command : draw)
    if (!(command <= 3 || (command >= 0x30 && command <= 0x35) ||
          (command >= 0x37 && command <= 0x3c) ||
          (command >= 0x40 && command <= 0x42) || command == 0x81 ||
          command == 0x82))
      return 0;
  unsigned mask = 0;
  if (draw.count(0x37) && draw.count(0x38))
    mask |= 4 | 32;
  if (draw.count(0x31) && draw.count(0x32))
    mask |= 1;
  if (draw.count(0x33) && draw.count(0x34))
    mask |= 1 | 2 | 4;
  if (draw.count(0x3b) && draw.count(0x3c))
    mask |= 8 | 16;
  // Individual feet can omit 39: left uses 02/3A/34, right 03/3A/34.
  // Require the side marker, foot primitive and completion of the block.
  const bool singleFoot =
      !draw.count(0x30) && (draw.count(2) || draw.count(3)) && draw.count(0x34);
  if (draw.count(0x3a) && (draw.count(0x39) || singleFoot)) {
    if (!draw.count(0x30) && draw.count(2) && draw.count(3))
      return 0;
    // Sitter's left/right, confirmed against physical footplate movement.
    if (!draw.count(0x30) && draw.count(2))
      mask |= 16;
    else if (!draw.count(0x30) && draw.count(3))
      mask |= 8;
    else
      mask |= 8 | 16;
  }
  if ((draw.count(0x35) && (draw.count(0x81) || draw.count(0x82))) ||
      draw.count(0x40) || draw.count(0x41) || draw.count(0x42))
    mask |= 1 | 4 | 8 | 16;
  return mask;
}
} // namespace
SeatAxis seatAxisFromCode(unsigned code) {
  switch (code) {
  case 0x20:
    return SeatAxis::Lift;
  case 0x21:
    return SeatAxis::Backrest;
  case 0x22:
    return SeatAxis::Tilt;
  case 0x23:
    return SeatAxis::Legrest;
  case 0x2d:
    return SeatAxis::LegLength;
  case 0x2e:
    return SeatAxis::LeftFootplate;
  case 0x2f:
    return SeatAxis::RightFootplate;
  default:
    return code >= 0x24 && code <= 0x2c
               ? SeatAxis(int(SeatAxis::Function5) + int(code - 0x24))
               : SeatAxis::Unknown;
  }
}
unsigned seatAxisCode(SeatAxis axis) {
  switch (axis) {
  case SeatAxis::Lift:
    return 0x20;
  case SeatAxis::Backrest:
    return 0x21;
  case SeatAxis::Tilt:
    return 0x22;
  case SeatAxis::Legrest:
    return 0x23;
  case SeatAxis::LegLength:
    return 0x2d;
  case SeatAxis::RightFootplate:
    return 0x2f;
  case SeatAxis::LeftFootplate:
    return 0x2e;
  default:
    return axis >= SeatAxis::Function5 && axis <= SeatAxis::Function13
               ? 0x24 + unsigned(int(axis) - int(SeatAxis::Function5))
               : 0;
  }
}
bool SeatingSelection::receive(const CanFrame &frame, int64_t now) {
  if (frame.remote)
    return false;
  const auto id = frame.id;
  const auto &data = frame.data;
  const auto before = axis_;
  if (collecting_ && now > deadline_)
    reset();
  if (pendingLegrestDown_ && now > legrestUpdateDeadline_)
    pendingLegrestDown_.reset();
  if (id == 0x0c180400 && (frame.length == 2 && data[0] == 2 && data[1] == 2)) {
    reset();
    collecting_ = true;
    deadline_ = now + 1000;
  } else if (id == 0x0c180401 && collecting_ && frame.length == 3 &&
             data[1] == 1 && (data[2] == 0 || data[2] == 1)) {
    const auto code = static_cast<unsigned char>(data[0]);
    if (code >= 0x20 && code <= 0x2f) {
      if (data[2] == 0)
        return before != axis_;
      // Multiple conflicting selectors invalidate the entire block.
      const auto next = seatAxisFromCode(code);
      if (haveSelector_ && next != pending_) {
        reset();
        return before != axis_;
      }
      pending_ = next;
      haveSelector_ = true;
    } else {
      if (code == 0x39)
        legrestDownVisible_ = data[2] == 1;
      if (data[2] == 1)
        drawing_.insert(code);
      else
        drawing_.erase(code);
    }
  } else if (id == 0x0c180400 &&
             (frame.length == 2 && data[0] == 2 && data[1] == 1) &&
             collecting_) {
    axis_ = haveSelector_ ? pending_ : SeatAxis::Unknown;
    collecting_ = false;
    if (axis_ != SeatAxis::Unknown) {
      pictureMask_ = picture(drawing_);
      ++revision_;
    }
  } else if (!collecting_ && axis_ == SeatAxis::Legrest) {
    // The legrest Y− icon can change in a standalone drawing update.
    if (id == 0x0c180401 && frame.length == 3 && data[0] == 0x39 &&
        data[1] == 1 && (data[2] == 0 || data[2] == 1)) {
      pendingLegrestDown_ = data[2] == 1;
      legrestUpdateDeadline_ = now + 1000;
    } else if (id == 0x0c180400 &&
               (frame.length == 2 && data[0] == 2 && data[1] == 1) &&
               pendingLegrestDown_) {
      legrestDownVisible_ = *pendingLegrestDown_;
      pendingLegrestDown_.reset();
    }
  }
  return before != axis_;
}
const char *seatAxisName(SeatAxis axis) {
  switch (axis) {
  case SeatAxis::Lift:
    return "Seat lift";
  case SeatAxis::Backrest:
    return "Backrest";
  case SeatAxis::Tilt:
    return "Tilt";
  case SeatAxis::Legrest:
    return "Legrest";
  case SeatAxis::LegLength:
    return "Leg length";
  case SeatAxis::RightFootplate:
    return "Right footplate";
  case SeatAxis::LeftFootplate:
    return "Left footplate";
  default:
    return seatAxisCode(axis) ? "Seat function %1"
                              : "Waiting for seat selection";
  }
}
} // namespace rnetbridge
