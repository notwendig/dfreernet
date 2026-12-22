/**
 * @file SeatingSelection.cpp
 * @brief Assembler for confirmed seating selectors and drawing fragments.
 */
#include "SeatingSelection.h"
#include "seating_selection.h"

namespace attendant {
namespace {
// Decode received drawing primitives, independently of the function selector.
// The selector does not grant a function or determine its yellow body parts.
/**
 * @brief Returns the picture value.
 * @param draw Draw supplied by the caller.
 * @return The picture result.
 */
unsigned picture(const QSet<unsigned> &draw) {
    for (unsigned command : draw)
        if (!(command <= 3 || (command >= 0x30 && command <= 0x35) ||
              (command >= 0x37 && command <= 0x3c) || (command >= 0x40 && command <= 0x42) ||
              command == 0x81 || command == 0x82))
            return 0;
    unsigned mask = 0;
    if (draw.contains(0x37) && draw.contains(0x38))
        mask |= 4 | 32;
    if (draw.contains(0x31) && draw.contains(0x32))
        mask |= 1;
    if (draw.contains(0x33) && draw.contains(0x34))
        mask |= 1 | 2 | 4;
    if (draw.contains(0x3b) && draw.contains(0x3c))
        mask |= 8 | 16;
    // Individual feet can omit 39: left uses 02/3A/34, right 03/3A/34.
    // Require the side marker, foot primitive and completion of the block.
    const bool singleFoot =
        !draw.contains(0x30) && (draw.contains(2) || draw.contains(3)) && draw.contains(0x34);
    if (draw.contains(0x3a) && (draw.contains(0x39) || singleFoot)) {
        if (!draw.contains(0x30) && draw.contains(2) && draw.contains(3))
            return 0;
        // Sitter's left/right, confirmed against physical footplate movement.
        if (!draw.contains(0x30) && draw.contains(2))
            mask |= 16;
        else if (!draw.contains(0x30) && draw.contains(3))
            mask |= 8;
        else
            mask |= 8 | 16;
    }
    if ((draw.contains(0x35) && (draw.contains(0x81) || draw.contains(0x82))) ||
        draw.contains(0x40) || draw.contains(0x41) || draw.contains(0x42))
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
        return code >= 0x24 && code <= 0x2c ? SeatAxis(int(SeatAxis::Function5) + int(code - 0x24))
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

bool SeatingSelection::receive(quint32 id, const QByteArray &data, qint64 now) {
    const auto before = axis_;
    if (collecting_ && now > deadline_)
        reset();
    if (id == 0x0c180400 && data == QByteArray::fromHex("0202")) {
        reset();
        collecting_ = true;
        deadline_ = now + 1000;
    } else if (id == 0x0c180401 && collecting_ && data.size() == 3 && data[1] == 1 &&
               (data[2] == 0 || data[2] == 1)) {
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
        } else if (data[2] == 1)
            drawing_.insert(code);
        else
            drawing_.remove(code);
    } else if (id == 0x0c180400 && data == QByteArray::fromHex("0201") && collecting_) {
        axis_ = haveSelector_ ? pending_ : SeatAxis::Unknown;
        collecting_ = false;
        if (axis_ != SeatAxis::Unknown) {
            pictureMask_ = picture(drawing_);
            ++revision_;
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
        return seatAxisCode(axis) ? "Seat function %1" : "Waiting for seat selection";
    }
}
} // namespace attendant

namespace attendant {
SeatAxis SeatingSelection::axis() const {
    return axis_;
}

quint64 SeatingSelection::revision() const {
    return revision_;
}

unsigned SeatingSelection::pictureMask() const {
    return pictureMask_;
}

void SeatingSelection::reset() {
    axis_ = pending_ = SeatAxis::Unknown;
    pictureMask_ = 0;
    drawing_.clear();
    collecting_ = haveSelector_ = false;
    deadline_ = 0;
}
} // namespace attendant
