#pragma once

#include "../src/qt/rnet_distance.hpp"
#include <QtEndian>
#include <cmath>
#include <optional>

namespace attendant {
class DrivingTelemetry {
public:
    static constexpr quint32 alternateBroadcastId = 0x1c300304U;
    static constexpr quint32 speedBroadcastId = 0x140c0301U;

    bool receive(quint32 id, const QByteArray &payload, qint64 now) {
        if (id == 0x0c140400U) {
            const bool wasRestricted = speedRestricted(now);
            if (payload.size() == 1 && quint8(payload[0]) == 0x82) {
                speedRestrictionSeen_ = wasRestricted;
                restrictedStatusAt_ = now;
            } else {
                speedRestrictionSeen_ = false;
                restrictedStatusAt_.reset();
            }
            return wasRestricted != speedRestricted(now);
        }
        if (id == 0x14300301U && payload.size() == 1) {
            const bool wasRestricted = speedRestricted(now);
            // In the legrest captures, 29 follows the 82 status in the same
            // burst. The periodic 82 keeps it fresh; C2/64 ends the event.
            if (quint8(payload[0]) == 0x29 && restrictedStatusAt_ && now - *restrictedStatusAt_ <= 100)
                speedRestrictionSeen_ = true;
            else if (quint8(payload[0]) == 0x64)
                speedRestrictionSeen_ = false;
            return wasRestricted != speedRestricted(now);
        }
        if (id == speedBroadcastId) {
            if (payload.size() == 2) {
                rawSpeed_ = qFromLittleEndian<qint16>(payload.constData());
            } else {
                rawSpeed_.reset();
            }
            speedReceivedAt_ = now;
            return true;
        }
        if (id != rnet::qt::rnetDistanceBroadcastId && id != alternateBroadcastId) return false;
        auto &sample = id == rnet::qt::rnetDistanceBroadcastId ? primary_ : alternate_;
        sample = {rnet::qt::decodeRnetDistancePayload(payload), now};
        return true;
    }

    rnet::qt::RnetDistanceValue current(qint64 now) const {
        if (primary_.fresh(now)) return primary_.distance;
        if (alternate_.fresh(now)) return alternate_.distance;
        return {};
    }

    std::optional<double> speedKmh(qint64 now, double kmhPerCount) const {
        if (!rawSpeed_ || now - speedReceivedAt_ >= 1000 ||
            !std::isfinite(kmhPerCount) || kmhPerCount <= 0) return {};
        return std::abs(int(*rawSpeed_)) * kmhPerCount;
    }

    bool speedRestricted(qint64 now) const {
        return speedRestrictionSeen_ && restrictedStatusAt_ && now - *restrictedStatusAt_ < 3000;
    }

    void reset() {
        primary_ = {};
        alternate_ = {};
        rawSpeed_.reset();
        speedRestrictionSeen_ = false;
        restrictedStatusAt_.reset();
    }

private:
    struct Sample {
        rnet::qt::RnetDistanceValue distance;
        qint64 receivedAt = 0;
        bool fresh(qint64 now) const { return distance.valid && now - receivedAt < 3000; }
    };
    Sample primary_;
    Sample alternate_;
    std::optional<qint16> rawSpeed_;
    qint64 speedReceivedAt_ = 0;
    bool speedRestrictionSeen_ = false;
    std::optional<qint64> restrictedStatusAt_;
};
}
