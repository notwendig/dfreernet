/**
 * @file Reassembly.cpp
 * @brief Ordered assembler for bounded, numbered ble metadata fragments.
 */
#include "Reassembly.h"
#include "../ble_protocol.h"
#include "../internal/ble_protocol/functions.h"

namespace attendant::ble {
void Reassembly::reset() {
    data_.clear();
    next_ = count_ = 0;
}
} // namespace attendant::ble

namespace attendant::ble {
std::optional<QByteArray> Reassembly::receive(const QByteArray &packet, qint64 now) {
    if (packet.size() < 5 || packet.size() > 20) {
        reset();
        return {};
    }
    const auto message = qFromLittleEndian<quint16>(packet.constData());
    const int index = quint8(packet[2]), count = quint8(packet[3]);
    if (!count || index >= count || (index < count - 1 && packet.size() != 20)) {
        reset();
        return {};
    }
    if (!index) {
        reset();
        message_ = message;
        count_ = count;
        deadline_ = now + 3000;
    }
    if (now > deadline_ || message != message_ || count != count_ || index != next_) {
        reset();
        return {};
    }
    data_ += packet.mid(4);
    ++next_;
    if (next_ != count_)
        return {};
    const auto result = data_;
    reset();
    return result;
}
} // namespace attendant::ble
