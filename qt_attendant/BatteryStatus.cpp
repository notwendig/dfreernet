/**
 * @file BatteryStatus.cpp
 * @brief Can battery decoder with startup reset and telemetry expiry.
 */

#include "BatteryStatus.h"

namespace attendant {
void BatteryStatus::reset() {
    percent_ = -1;
    received_ = -1;
    sleeping_ = false;
}

void BatteryStatus::powerOff() {
    reset();
    sleeping_ = true;
}

void BatteryStatus::receive(quint32 id, const QByteArray &data, qint64 now) {
    if (id == 0x00c && data.isEmpty()) {
        reset();
        return;
    }
    if (id == 0 && data.isEmpty()) {
        powerOff();
        return;
    }
    if (sleeping_ || id != frameId || data.size() != 1 || now < 0)
        return;
    const int value = quint8(data[0]);
    if (value > 100)
        return;
    percent_ = value;
    received_ = now;
}

int BatteryStatus::percent(qint64 now) const {
    return received_ < 0 || now < received_ || now - received_ >= staleAfterMs ? -1 : percent_;
}
} // namespace attendant
